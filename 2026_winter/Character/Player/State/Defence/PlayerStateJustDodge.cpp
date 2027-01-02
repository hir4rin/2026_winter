#include "PlayerStateJustDodge.h"
#include "Character/Player/Player.h"
#include "Main/Input.h"
#include "Main/Game.h"
#include "Main/System.h"

namespace
{
	constexpr float kAnimSpeed = 0.8f;//アニメーションのブレンド率
	constexpr float kAnimEndFrame = 41.0f;
	
	constexpr float kJustDodgeMoveSpeed = 10.0f;
	constexpr float kCounterStartFrame = 10.0f;//ここから反撃を出せる//早く押した分は覚えておく
	constexpr float kAfterImageInterval = 4.0f;//残像を置く間隔(自分の時間)
}

PlayerStateJustDodge::PlayerStateJustDodge(std::weak_ptr<Player> player, PlayerStateDodge::AvoidState avoidState, std::weak_ptr<EnemyBase> dodgedEnemy)
	:PlayerState(player), m_avoidState(avoidState), m_dodgedEnemy(dodgedEnemy)
{
	//playerが既に破棄されていたら早期リターンする
	if (m_owner.expired())return;
}

PlayerStateJustDodge::~PlayerStateJustDodge()
{
}

void PlayerStateJustDodge::Enter()
{
	auto player = m_owner.lock();
	if (!player) return;
	//落下禁止を有効化
	player->SetPreventFall(true);
	//最初の残像
	player->m_afterImage.RequestSpawn();
	m_afterImageTimer = kAfterImageInterval;
	//ジャスト回避用のアニメーションにする//前回避か後ろ回避かで変える
	if (m_avoidState == PlayerStateDodge::AvoidState::Backward)
	{
		player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, player->GetAnimName("JustDodgeBackward"), false, kAnimSpeed, kAnimEndFrame);
	}
	else
	{
		player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, player->GetAnimName("JustDodgeForward"), false, kAnimSpeed, kAnimEndFrame);
	}
}

void PlayerStateJustDodge::Update()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto& input = Input::GetInstance();

	float timeScale = System::GetInstance().GetTimeScale();

	//PlayerStateDodgeと同じ移動量で、前回避なら前、後ろ回避なら後ろに動かす
	if (m_avoidState == PlayerStateDodge::AvoidState::Backward)
	{
		player->m_rb.m_vel = player->m_targetVec.Normalize() * kJustDodgeMoveSpeed * -1;
	}
	else
	{
		player->m_rb.m_vel = player->m_targetVec.Normalize() * kJustDodgeMoveSpeed;
	}

	//一定の間隔で残像を置く
	m_afterImageTimer -= timeScale * player->m_ownTimeScale;
	if (m_afterImageTimer <= 0.0f)
	{
		player->m_afterImage.RequestSpawn();
		m_afterImageTimer += kAfterImageInterval;
	}

	//X・Yで反撃//回避した相手へ飛んでいく
	if (!input.IsPressed("LB") && (input.IsTriggered("X") || input.IsTriggered("Y")))
	{
		m_isCounterReserved = true;
	}
	m_frame += timeScale * player->m_ownTimeScale;
	if (m_isCounterReserved && m_frame >= kCounterStartFrame)
	{
		player->ChangeState(std::make_shared<PlayerStateDashAttack>(m_owner, true, m_dodgedEnemy));
		return;
	}

	//モーションが終わったら、入力の有無でMoveかIdleに遷移する
	if (player->m_anim.GetAnimEndFlag())
	{
		if (input.IsLeftStickInput())
		{
			player->ChangeState(std::make_shared<PlayerStateMove>(m_owner));
			return;
		}
		else
		{
			player->ChangeState(std::make_shared<PlayerStateIdle>(m_owner));
			return;
		}
	}

	//自分のタイムスケールを渡して、世界がスローでもプレイヤーのアニメーションは通常速度で再生する
	player->m_anim.Update(player->m_ownTimeScale);
}

void PlayerStateJustDodge::Exit()
{
	auto player = m_owner.lock();
	if (!player) return;
	//落下禁止を無効化
	player->SetPreventFall(false);

	//プレイヤーのタイムスケールを調整する
	player->SetOwnTimeScale(1.0f);
	System::GetInstance().SetTimeScale(1.0f);
}

void PlayerStateJustDodge::DebugDraw()
{
#ifdef _DEBUG
	DrawFormatString(0, 16, GetColor(255, 0, 255), "PlayerState:JustDodge");
#endif
}
