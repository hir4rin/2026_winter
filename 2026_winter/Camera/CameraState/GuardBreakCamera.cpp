#include "GuardBreakCamera.h"
#include "../CameraManager.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Player/StolenWeapon/StolenWeapon.h"
#include <cmath>

namespace
{
	const Vector3 kPlayerChest = Vector3(0.0f, 130.0f, 0.0f);//プレイヤーの胸
	const Vector3 kEnemyChest = Vector3(0.0f, 100.0f, 0.0f);//敵の胸
	constexpr float kUp = 260.0f;//上へ
	constexpr float kBack = 220.0f;//後ろへ
	constexpr float kSide = 90.0f;//左へ
	constexpr float kTargetToPlayer = 0.3f;//注視点をプレイヤーへ寄せる割合

	constexpr float kBlendDuration = 20.0f;//ブレンドの長さ
	constexpr float kBlendEasingPower = 2.0f;//イージングの強さ
}

GuardBreakCamera::GuardBreakCamera(std::weak_ptr<CameraManager> owner) :CameraStateBase(owner)
{
}

GuardBreakCamera::~GuardBreakCamera()
{
}

void GuardBreakCamera::Enter(CameraData data)
{
	m_angleH = data.angleH;
	m_angleV = data.angleV;
	UpdateEnemyPos();
	ResetBlend(data.pos, data.target);
}

void GuardBreakCamera::Update()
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

void GuardBreakCamera::Exit()
{
	//次のカメラに向きを渡す
	Vector3 toTarget = m_target - m_pos;
	float horizontalDist = Vector3(toTarget.x, 0.0f, toTarget.z).Magnitude();
	m_angleH = atan2f(toTarget.x, toTarget.z);
	m_angleV = atan2f(-toTarget.y, horizontalDist);
}

void GuardBreakCamera::UpdateEnemyPos()
{
	auto cameraManager = m_owner.lock();
	if (!cameraManager)return;
	auto player = cameraManager->GetContext()->m_player.lock();
	if (!player)return;

	//武器を奪われた敵//見失ったら最後の位置のまま
	auto weapon = player->GetStolenWeapon();
	if (!weapon)return;
	auto enemy = weapon->GetOwner();
	if (!enemy)return;

	m_enemyPos = enemy->GetRigidBody().GetPos();
	m_hasEnemy = true;
}

void GuardBreakCamera::FixCameraPos()
{
	auto cameraManager = m_owner.lock();
	if (!cameraManager)return;
	auto player = cameraManager->GetContext()->m_player.lock();
	if (!player)return;

	const Vector3 playerPos = player->GetRigidBody().GetPos();
	const Vector3 chest = playerPos + kPlayerChest;
	//敵が取れなければプレイヤーの向き
	Vector3 toEnemy;
	if (m_hasEnemy)
	{
		toEnemy = m_enemyPos - playerPos;
	}
	else
	{
		toEnemy = player->GetTargetVec();
	}
	toEnemy.y = 0.0f;
	if (toEnemy.Magnitude() > 0.001f)
	{
		toEnemy = toEnemy.Normalize();
	}
	else
	{
		toEnemy = Vector3(0, 0, 1);
	}
	const Vector3 right = Vector3(0, 1, 0).Cross(toEnemy);

	m_goalPos = chest + Vector3(0, kUp, 0) - toEnemy * kBack - right * kSide;
	if (m_hasEnemy)
	{
		//敵の胸からプレイヤーへ少し寄せる
		const Vector3 enemyChest = m_enemyPos + kEnemyChest;
		m_goalTarget = enemyChest + (chest - enemyChest) * kTargetToPlayer;
	}
	else
	{
		m_goalTarget = chest + toEnemy * 300.0f - Vector3(0, 200.0f, 0);
	}
}

using BlendSetting = CameraStateBase::BlendSetting;
BlendSetting GuardBreakCamera::GetBlendSetting() const
{
	//プレイヤーを中心に回り込む
	Vector3 pivot;
	if (auto cameraManager = m_owner.lock())
	{
		if (auto player = cameraManager->GetContext()->m_player.lock())
		{
			pivot = player->GetRigidBody().GetPos();
		}
	}

	return BlendSetting{
		.mode = BlendSetting::Mode::Slerp,
		.duration = kBlendDuration,
		.easingMode = EasingMode::EaseOut,
		.easingPower = kBlendEasingPower,
		.pivot = pivot,
	};
}
