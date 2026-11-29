//[GBSteal] 試作: 雑魚の武器を奪って投げる・撃つ間のカメラ
#include "GuardBreakStealCamera.h"
#include "../CameraManager.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/EnemyBase.h"
#include "Battle/GuardBreakSteal.h"
#include <cmath>

namespace
{
	const Vector3 kPlayerChest = Vector3(0.0f, 130.0f, 0.0f);//プレイヤーの胸の高さ
	const Vector3 kEnemyChest = Vector3(0.0f, 100.0f, 0.0f);//注視点(敵の胸の高さ)
	constexpr float kUp = 260.0f;//胸から上へ
	constexpr float kBack = 220.0f;//敵と反対の向きへ
	constexpr float kSide = 90.0f;//左(武器を持つ側)へ
	constexpr float kTargetToPlayer = 0.3f;//注視点を敵からプレイヤーへ寄せる割合(プレイヤーが画面の上で切れないように)

	constexpr float kBlendDuration = 20.0f;//ブレンドのフレーム数
	constexpr float kBlendEasingPower = 2.0f;//ブレンドのイージング指数
}

GuardBreakStealCamera::GuardBreakStealCamera(std::weak_ptr<CameraManager> owner) :CameraStateBase(owner)
{
}

GuardBreakStealCamera::~GuardBreakStealCamera()
{
}

void GuardBreakStealCamera::Enter(CameraData data)
{
	m_angleH = data.angleH;
	m_angleV = data.angleV;
	UpdateEnemyPos();
	ResetBlend(data.pos, data.target);
}

void GuardBreakStealCamera::Update()
{
	UpdateEnemyPos();
	FixCameraPos();
	if (IsBlending())
	{
		UpdateBlend(m_goalPos, m_goalTarget);
	}
	else
	{
		m_pos = m_goalPos;
		m_target = m_goalTarget;
	}
}

void GuardBreakStealCamera::Exit()
{
	//次のカメラに向きを渡す
	Vector3 toTarget = m_target - m_pos;
	float horizontalDist = Vector3(toTarget.x, 0.0f, toTarget.z).Magnitude();
	m_angleH = atan2f(toTarget.x, toTarget.z);
	m_angleV = atan2f(-toTarget.y, horizontalDist);
}

void GuardBreakStealCamera::UpdateEnemyPos()
{
	if (auto enemy = GuardBreakSteal::GetInstance().GetTarget().lock())
	{
		m_enemyPos = enemy->GetRigidBody().GetPos();
		m_hasEnemy = true;
	}
}

void GuardBreakStealCamera::FixCameraPos()
{
	auto cameraManager = m_owner.lock();
	if (!cameraManager)return;
	auto player = cameraManager->GetContext()->m_player.lock();
	if (!player)return;

	const Vector3 playerPos = player->GetRigidBody().GetPos();
	const Vector3 chest = playerPos + kPlayerChest;
	//敵が取れなければプレイヤーの向き
	Vector3 toEnemy = m_hasEnemy ? (m_enemyPos - playerPos) : player->GetTargetVec();
	toEnemy.y = 0.0f;
	toEnemy = (toEnemy.Magnitude() > 0.001f) ? toEnemy.Normalize() : Vector3(0, 0, 1);
	const Vector3 right = Vector3(0, 1, 0).Cross(toEnemy);

	m_goalPos = chest + Vector3(0, kUp, 0) - toEnemy * kBack - right * kSide;
	m_goalTarget = m_hasEnemy ? (m_enemyPos + kEnemyChest) + (chest - (m_enemyPos + kEnemyChest)) * kTargetToPlayer : (chest + toEnemy * 300.0f - Vector3(0, 200.0f, 0));
}

using BlendSetting = CameraStateBase::BlendSetting;
BlendSetting GuardBreakStealCamera::GetBlendSetting() const
{
	//プレイヤーを中心に回り込む(ボスの投げのカメラと同じ)
	auto cameraManager = m_owner.lock();
	std::shared_ptr<Player> player;
	if (cameraManager) player = cameraManager->GetContext()->m_player.lock();

	return BlendSetting{
		.mode = BlendSetting::Mode::Slerp,
		.duration = kBlendDuration,
		.easingMode = EasingMode::EaseOut,
		.easingPower = kBlendEasingPower,
		.pivot = (player) ? player->GetRigidBody().GetPos() : Vector3(),
	};
}
