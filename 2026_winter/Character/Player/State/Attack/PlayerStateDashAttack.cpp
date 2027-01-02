#include "PlayerStateDashAttack.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/EnemyBase.h"
#include "Collision/AttackCol.h"
#include "Battle/BattleManager.h"
#include "Render/EffectManager.h"
#include "Stage/Stage.h"
#include "Main/Input.h"
#include "Main/System.h"
#include <algorithm>

namespace
{
	constexpr float kDashRange = 900.0f;//ダッシュ版で飛びつける距離
	constexpr float kCounterRange = 1500.0f;//反撃で飛びつける距離
	constexpr float kStopDistance = 120.0f;//敵の手前で止まる距離
	constexpr float kChestHeight = 100.0f;//壁を調べる線の高さ

	constexpr float kCounterTimeScale = 0.2f;//反撃で飛んでいる間の世界の速さ
	constexpr float kAfterImageInterval = 4.0f;//残像を置く間隔(自分の時間)
	constexpr float kDashEffectScale = 20.0f;//エフェクトは1/20で作っている

	constexpr float kDefaultMoveEndRate = 0.2f;//CSVが空欄のときの進行率
	constexpr float kDefaultCancelRate = 0.6f;
}

PlayerStateDashAttack::PlayerStateDashAttack(std::weak_ptr<Player> player, bool isCounter, std::weak_ptr<EnemyBase> counterTarget) :
	PlayerStateAttackBase(player), m_target(counterTarget), m_isCounter(isCounter)
{
}

PlayerStateDashAttack::~PlayerStateDashAttack()
{
}

void PlayerStateDashAttack::Enter()
{
	auto player = m_owner.lock();
	if (!player) return;
	m_isInvincible = true;
	//落下禁止を有効化
	player->SetPreventFall(true);

	int comboIndex = ComboIndex::DashAttack;
	if (m_isCounter)
	{
		comboIndex = ComboIndex::CounterDashAttack;
		StartSlow();
	}
	player->m_comboInfo.currentComboIndex = comboIndex;

	DecideTarget();

	const ComboNode& node = player->m_comboChain[comboIndex];
	player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, node.animName, false, node.animTimeScale, node.endFrame, 0.0f, node.blendFrame);
	CreateAttackCol(node);
	m_nextSwingSe = 0;

	//飛び出しの風
	const Vector3& dir = player->m_targetVec;
	EffectManager::GetInstance().Play(AsyncData::DashStartEffect, player->m_rb.m_pos, atan2f(dir.x, dir.z), kDashEffectScale);
}

void PlayerStateDashAttack::Update()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto& input = Input::GetInstance();
	const ComboNode& node = player->m_comboChain[player->m_comboInfo.currentComboIndex];

	AttackMoveMent();
	UpdateSwingSe(node);
	UpdateSlashEffect();
	UpdateAfterImage();

	if (CheckCancel()) return;

	//攻撃が終了したら、Idle状態に遷移する
	if (player->m_anim.GetAnimEndFlag())
	{
		if (input.IsLeftStickInput())
		{
			//入力があればMove状態に遷移する
			player->ChangeState(std::make_shared<PlayerStateMove>(m_owner));
			return;
		}
		else
		{
			player->ChangeState(std::make_shared<PlayerStateIdle>(m_owner));
			return;
		}
	}

	//スロー中も自分は通常の速さで動く
	player->m_anim.Update(player->m_ownTimeScale);
}

void PlayerStateDashAttack::Exit()
{
	m_isInvincible = false;
	//当たる前に抜けたときも必ず戻す
	EndSlow();
	ReleaseAttackCol();

	auto player = m_owner.lock();
	if (!player) return;
	//落下禁止を無効化
	player->SetPreventFall(false);
	player->m_comboInfo.isHit = false;
	player->m_comboInfo.currentComboIndex = ComboIndex::None;
}

void PlayerStateDashAttack::DebugDraw()
{
	DrawFormatString(10, 10, GetColor(255, 255, 255), "PlayerState:DashAttack Counter:%d Target:%d", m_isCounter, !m_target.expired());
}

void PlayerStateDashAttack::AttackMoveMent()
{
	auto player = m_owner.lock();
	if (!player) return;
	const ComboNode& node = player->m_comboChain[player->m_comboInfo.currentComboIndex];
	player->m_rb.m_vel = Vector3(0, 0, 0);

	const bool isInWindow = UpdateAttackWindow(*m_attackCol, node);
	if (isInWindow)
	{
		//スロー中はヒットストップが入らないので、当たる前に戻す
		EndSlow();
	}
	//ラストヒットの演出中は当てない・動かない
	if (System::GetInstance().GetBattleMgr()->GetIsLastHitEventPlaying())
	{
		m_attackCol->SetIsActive(false);
		return;
	}
	m_attackCol->SetIsActive(isInWindow);

	auto target = m_target.lock();
	//敵がいないときは、CSVの速さで正面へ//途中で当たったら止まる
	if (!target)
	{
		if (player->m_comboInfo.isHit)return;
		const float moveEndFrame = ResolveTransitionFrame(node.moveEndFrame, kDefaultMoveEndRate);
		if (IsFrameBetween(node.moveStartFrame, moveEndFrame))
		{
			player->m_rb.m_vel = player->m_targetVec * node.moveSpeedX;
		}
		return;
	}

	//斬り始めたら止まる
	const float hitFrame = node.attackColStartFrames[0];
	if (GetNowFrame() >= hitFrame) return;

	Vector3 toEnemy = target->GetRigidBody().GetPos() - player->m_rb.m_pos;
	toEnemy.y = 0.0f;
	const float distance = toEnemy.Magnitude();
	if (distance <= 0.0f) return;
	player->m_targetVec = toEnemy.Normalize();
	if (distance <= kStopDistance) return;

	//斬り始めるフレームにちょうど着く速さ
	const float remainFrame = (std::max)((hitFrame - GetNowFrame()) / node.animTimeScale, 1.0f);
	player->m_rb.m_vel = player->m_targetVec * ((distance - kStopDistance) / remainFrame);
}

void PlayerStateDashAttack::DecideTarget()
{
	auto player = m_owner.lock();
	if (!player) return;

	//反撃は、ロックオンより回避した相手を優先する
	if (m_isCounter)
	{
		auto enemy = m_target.lock();
		if (CanReach(enemy, kCounterRange))
		{
			Vector3 toEnemy = enemy->GetRigidBody().GetPos() - player->m_rb.m_pos;
			toEnemy.y = 0.0f;
			if (toEnemy.Magnitude() > 0.0f)player->m_targetVec = toEnemy.Normalize();
			if (!player->IsLockOn())player->SetSoftTarget(enemy);
			return;
		}
	}

	//入力→ロックオン→内部ターゲット
	m_target.reset();
	DecideAttackDirection();
	auto enemy = player->GetAttackTarget();
	if (CanReach(enemy, kDashRange))
	{
		m_target = enemy;
	}
}

bool PlayerStateDashAttack::CanReach(const std::shared_ptr<EnemyBase>& enemy, float range) const
{
	auto player = m_owner.lock();
	if (!player) return false;
	if (!enemy || enemy->GetIsLifeZero() || !enemy->IsTargetable())return false;

	const Vector3 height = Vector3(0.0f, kChestHeight, 0.0f);
	const Vector3 start = player->m_rb.m_pos + height;
	const Vector3 end = enemy->GetRigidBody().GetPos() + height;
	if ((end - start).Magnitude() > range)return false;

	//速く動くので、壁越しには飛ばない
	auto stage = player->m_stage.lock();
	if (stage && stage->CollCheckCameraLine(start, end).HitFlag != 0)return false;
	return true;
}

void PlayerStateDashAttack::StartSlow()
{
	auto player = m_owner.lock();
	if (!player) return;
	m_isSlow = true;
	System::GetInstance().SetTimeScale(kCounterTimeScale);
	player->SetOwnTimeScale(1.0f / kCounterTimeScale);
}

void PlayerStateDashAttack::EndSlow()
{
	if (!m_isSlow) return;
	m_isSlow = false;
	System::GetInstance().SetTimeScale(1.0f);
	auto player = m_owner.lock();
	if (!player) return;
	player->SetOwnTimeScale(1.0f);
}

void PlayerStateDashAttack::UpdateSlashEffect()
{
	auto player = m_owner.lock();
	if (!player) return;
	const ComboNode& node = player->m_comboChain[player->m_comboInfo.currentComboIndex];
	const float nowFrame = GetNowFrame();
	for (const auto& window : node.slashWindows)
	{
		if (nowFrame >= window.first && nowFrame <= window.second)
		{
			player->m_swordTrail.SetEmitting(true);
			return;
		}
	}
}

void PlayerStateDashAttack::UpdateAfterImage()
{
	if (!m_isSlow) return;
	auto player = m_owner.lock();
	if (!player) return;
	m_afterImageTimer -= System::GetInstance().GetTimeScale() * player->m_ownTimeScale;
	if (m_afterImageTimer > 0.0f) return;
	player->m_afterImage.RequestSpawn();
	m_afterImageTimer += kAfterImageInterval;
}

bool PlayerStateDashAttack::CheckCancel()
{
	auto player = m_owner.lock();
	if (!player) return false;
	auto& input = Input::GetInstance();
	const ComboNode& node = player->m_comboChain[player->m_comboInfo.currentComboIndex];
	const float nowFrame = GetNowFrame();

	//回避・ジャンプ
	if (nowFrame >= ResolveTransitionFrame(node.actionCancelFrame, kDefaultCancelRate) && player->IsFloor())
	{
		if (input.IsTriggered("B"))
		{
			player->ChangeState(std::make_shared<PlayerStateDodge>(m_owner));
			return true;
		}
		if (input.IsTriggered("A"))
		{
			player->ChangeState(std::make_shared<PlayerStateJump>(m_owner));
			return true;
		}
	}
	//弱攻撃の1段目へ
	if (nowFrame >= ResolveTransitionFrame(node.cancelFrame, kDefaultCancelRate) && !input.IsPressed("LB") && input.IsTriggered("X"))
	{
		player->ChangeState(std::make_shared<PlayerStateAttack>(m_owner, AttackType::lightAttack));
		return true;
	}
	return false;
}
