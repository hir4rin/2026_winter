#include "KingmechArmorAoe.h"
#include "Character/Enemy/Kingmech/BossEnemyKingmech.h"
#include "Collision/CollisionManager.h"
#include "Collision/FixedAttackCol.h"
#include "Collision/SphereShape.h"
#include "Render/EffectManager.h"
#include "Main/System.h"
#include "EffekseerForDXLib.h"
#include <algorithm>
#include <format>

namespace
{
	//予告の円//ミサイルの物を大きくして使う
	constexpr float kWarningBaseScale = 20.0f;//この大きさで
	constexpr float kWarningBaseRadius = 190.0f;//半径がこれになる
	constexpr float kWarningBaseTime = 45.0f;//中の円が外周に届くまで

	constexpr float kPunchEffectScale = 50.0f;//普通の地面パンチは20
	constexpr float kShakePower = 14.0f;
	constexpr float kShakeTime = 16.0f;
	constexpr int kRoarFadeFrame = 10;//途中で終わったら咆哮を消す長さ
	const char* kPunchHandFrameName = "hand_l";//地面を殴る手
}

KingmechArmorAoe::KingmechArmorAoe(std::weak_ptr<EnemyBase> owner) :
	EnemyStateBase(owner)
{
}

KingmechArmorAoe::~KingmechArmorAoe()
{
}

void KingmechArmorAoe::Enter()
{
	auto owner = std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
	if (!owner)return;
	owner->SetPreventFall(true);
	owner->m_rb.m_vel = Vector3(0, 0, 0);
	ChangePhase(Phase::Charge);
}

void KingmechArmorAoe::Update()
{
	auto owner = std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
	if (!owner)return;
	const auto& node = owner->GetArmorAoeNode();
	m_frame += System::GetInstance().GetTimeScale() * owner->m_ownTimeScale;

	switch (m_phase)
	{
	case Phase::Charge:
		if (m_frame < node.preLookTime)owner->ToPlayerLook();
		if (m_frame >= node.preTime)ChangePhase(Phase::Slam);
		break;
	case Phase::Slam:
		UpdateSlam();
		break;
	case Phase::Recover:
		if (m_frame >= node.attackEndTimeFrame)
		{
			owner->m_attackCoolTime = node.coolTime;
			owner->ChangeState(owner->NextAfterRecover());
		}
		break;
	}
}

void KingmechArmorAoe::Exit()
{
	ReleaseCol();
	StopWarning();
	auto owner = std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
	if (!owner)return;
	owner->SetPreventFall(false);
	//割られたら咆哮も止める
	if (m_phase == Phase::Charge)
	{
		System::GetInstance().GetSoundManager().FadeOutSE("BossRoar", kRoarFadeFrame);
	}
}

bool KingmechArmorAoe::IsArmor() const
{
	return m_phase != Phase::Recover;
}

EnemyStateBase::DebugCategory KingmechArmorAoe::GetDebugCategory() const
{
	switch (m_phase)
	{
	case Phase::Charge:
		return DebugCategory::AttackPre;
	case Phase::Slam:
		return DebugCategory::Attack;
	default:
		return DebugCategory::Recovery;
	}
}

std::string KingmechArmorAoe::GetDebugInfo() const
{
	auto owner = std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
	if (!owner)return {};
	const auto& node = owner->GetArmorAoeNode();
	switch (m_phase)
	{
	case Phase::Charge:
		return std::format("Charge {:.0f}/{:.0f}", m_frame, node.preTime);
	case Phase::Slam:
		return std::format("Slam {:.1f}/{:.1f}", owner->m_anim.GetNowAnimFrame(), node.attackColEndFrame);
	default:
		return std::format("Recover {:.0f}/{:.0f}", m_frame, node.attackEndTimeFrame);
	}
}

void KingmechArmorAoe::ChangePhase(Phase next)
{
	auto owner = std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
	if (!owner)return;
	const auto& node = owner->GetArmorAoeNode();
	m_phase = next;
	m_frame = 0.0f;

	switch (m_phase)
	{
	case Phase::Charge:
	{
		//拳を上げた所で止まる
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName(node.preAnimName), false, node.preAnimTimeScale, node.preAnimEndFrame, 0.0f, node.preBlendFrame);
		System::GetInstance().GetSoundManager().PlaySE("BossRoar");

		//中の円が、叩きつける瞬間に外周へ届くようにする
		const float slamTime = (node.attackColStartFrame - node.preAnimEndFrame) / node.animTimeScale;
		const float hitTime = (std::max)(node.preTime + slamTime, 1.0f);
		const float scale = kWarningBaseScale * node.colRadius / kWarningBaseRadius;
		m_warningEffect = EffectManager::GetInstance().Play(AsyncData::KingmechMissileWarningEffect, owner->m_rb.m_pos, 0.0f, scale);
		SetSpeedPlayingEffekseer3DEffect(m_warningEffect, kWarningBaseTime / hitTime);
		break;
	}
	case Phase::Slam:
		//止めた姿勢から続ける
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName(node.animName), false, node.animTimeScale, node.animEndFrame, node.preAnimEndFrame, node.blendFrame);
		break;
	case Phase::Recover:
		ReleaseCol();
		break;
	}
}

void KingmechArmorAoe::UpdateSlam()
{
	auto owner = std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
	if (!owner)return;
	const auto& node = owner->GetArmorAoeNode();
	const float frame = owner->m_anim.GetNowAnimFrame();

	//地面に当たった
	if (!m_isImpacted && frame >= node.attackColStartFrame)
	{
		m_isImpacted = true;
		StopWarning();
		CreateCol();
		PlayImpact();
	}
	if (frame >= node.attackColEndFrame)ChangePhase(Phase::Recover);
}

void KingmechArmorAoe::PlayImpact()
{
	auto owner = std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
	if (!owner)return;
	const auto& node = owner->GetArmorAoeNode();

	if (!node.seName.empty())System::GetInstance().GetSoundManager().PlaySE(node.seName);
	const Vector3 hand(MV1GetFramePosition(owner->m_modelHandle, MV1SearchFrame(owner->m_modelHandle, kPunchHandFrameName)));
	const Vector3 pos(hand.x, owner->m_rb.m_pos.y, hand.z);
	EffectManager::GetInstance().Play(AsyncData::KingmechGroundPunchEffect, pos, owner->GetModelFacingRotY(), kPunchEffectScale);
	owner->ShakeCamera(kShakePower, kShakeTime);
}

void KingmechArmorAoe::CreateCol()
{
	auto owner = std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
	if (!owner)return;
	const auto& node = owner->GetArmorAoeNode();

	CharacterBase::AttackData data = {
		.attackPower = node.attackPower,
		.brokenRate = node.brokenRate,
		.knockBackPower = Vector3(node.knockBackXZ, node.knockBackY, 0.0f),
		.knockBackFrame = 0.0f,
		.hitStopTime = node.hitStopTime,
		.hitStopFrame = node.hitStopFrame,
		.ownHitStop = node.ownHitStop,
		.ownHitStopFrame = node.ownHitStopFrame,
		.allTimeScaleFlag = node.allTimeScaleFlag,
		.kAttackColOffset = 0.0f,
		.isKirimomi = node.isKirimomi
	};
	//ボスを中心に、まわり全体
	const Vector3 pos = owner->m_rb.m_pos + Vector3(0.0f, node.colOffsetY, 0.0f);
	m_attackCol = std::make_shared<FixedAttackCol>(m_owner, data, pos);
	m_attackCol->ColInit({
		.pos = pos,
		.offset = Vector3(0.0f, 0.0f, 0.0f),
		.shape = std::make_unique<SphereShape>(node.colRadius),
		.tag = {Collider::Faction::Enemy, Collider::ColRole::Attack},
		.isActive = true,
		.isTrigger = true
		});
}

void KingmechArmorAoe::ReleaseCol()
{
	if (!m_attackCol)return;
	CollisionManager::GetInstance().ReleaseCollider(m_attackCol);
	m_attackCol->SetIsActive(false);
	m_attackCol->SetLifeTimeLimited();
	m_attackCol.reset();
}

void KingmechArmorAoe::StopWarning()
{
	if (m_warningEffect == -1)return;
	StopEffekseer3DEffect(m_warningEffect);
	m_warningEffect = -1;
}
