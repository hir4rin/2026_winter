#include "PlayerStateAirStay.h"
#include "Character/Player/Player.h"
#include "Main/Input.h"
#include "Main/System.h"
#include "Main/Game.h"

namespace
{
	constexpr float kAirStayTime = 10.0f;//浮いている時間(敵の60Fより短く)
	constexpr float kAirStayMoveSpeedMultiplier = 0.3f;//浮いている間の移動速度倍率(落下中と同じ)
}

PlayerStateAirStay::PlayerStateAirStay(std::weak_ptr<Player> player) : PlayerState(player)
{
	if (m_owner.expired())return;
}

PlayerStateAirStay::~PlayerStateAirStay()
{
}

void PlayerStateAirStay::Enter()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto& input = Input::GetInstance();

	//アニメはそのまま(切り上げの最後のポーズで止める)
	player->m_rb.m_vel = Vector3(0, 0, 0);
	m_stayTime = 0.0f;
	//一応
	Move(input);
}

void PlayerStateAirStay::Update()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto& input = Input::GetInstance();

	//重力をかけない
	player->m_rb.m_vel = Vector3(0, 0, 0);

	//スキル攻撃
	if (input.IsPressed("LB") && (input.IsTriggered("X") || input.IsTriggered("Y")))
	{
		if (!player->m_comboInfo.isAirSkillAttack && player->CanSkillAttack())
		{
			player->ChangeState(std::make_shared<PlayerStateSkillAttack>(m_owner, input.IsTriggered("X") ? AttackType::SkillLightAttack : AttackType::SkillHeavyAttack));
			return;
		}
	}
	//空中攻撃
	if (input.IsTriggered("X") && !player->m_comboInfo.isAirAttack)
	{
		player->ChangeState(std::make_shared<PlayerStateAttack>(m_owner, AttackType::lightAttack));
		return;
	}
	if (input.IsTriggered("Y") && !player->m_comboInfo.isAirAttack)
	{
		player->ChangeState(std::make_shared<PlayerStateAttack>(m_owner, AttackType::heavyAttack));
		return;
	}

	//時間が来たら落下
	m_stayTime += System::GetInstance().GetTimeScale() * player->m_ownTimeScale;
	if (m_stayTime > kAirStayTime)
	{
		player->ChangeState(std::make_shared<PlayerStateFall>(m_owner));
		return;
	}

	Move(input);
}

void PlayerStateAirStay::Move(Input& input)
{
	auto player = m_owner.lock();
	if (!player) return;
	//Playerの移動方向を決める
	HandlerInput();
	//移動入力をとる
	Vector3 dimention = Vector3(0, 0, 0);
	if (input.IsPressed("Up"))
	{
		dimention += player->forward;
	}
	if (input.IsPressed("Down"))
	{
		dimention += player->down;
	}
	if (input.IsPressed("Right"))
	{
		dimention += player->right;
	}
	if (input.IsPressed("Left"))
	{
		dimention += player->left;
	}
	dimention = dimention.Normalize() * Game::kMoveSpeed * kAirStayMoveSpeedMultiplier;
	//縦は動かさない
	player->m_rb.m_vel = dimention;
	//速度制限
	ClampSpeed();
	//移動している間は目標のベクトルを更新する//2次元方向のみ
	Vector3 targetVec = Vector3(player->m_rb.m_vel.x, 0.0f, player->m_rb.m_vel.z);
	if (targetVec.Magnitude() > 0.0f)player->m_targetVec = targetVec.Normalize();
}

void PlayerStateAirStay::Exit()
{
}

void PlayerStateAirStay::DebugDraw()
{
}
