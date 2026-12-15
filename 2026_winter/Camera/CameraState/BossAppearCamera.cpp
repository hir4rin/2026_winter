#include "BossAppearCamera.h"
#include "Main/System.h"
#include "../CameraManager.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Player/Player.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float kDegToRad = DX_PI_F / 180.0f;

	//ボスの足元から(前・横・高さ)//前はボス→プレイヤーの向き//横はカメラから見て右
	constexpr float kStartFront = 380.0f;
	constexpr float kEndFront = 330.0f;//少しずつ寄る
	constexpr float kPosHeight = 105.0f;
	constexpr float kTargetFront = 60.0f;
	constexpr float kTargetSide = 45.0f;//頭が体の真ん中から少しずれている
	constexpr float kTargetHeight = 100.0f;
	constexpr float kPushFrame = 70.0f;//寄りきるまで
	constexpr float kFov = 40.0f;

	//寄りなのでニアを近くする
	constexpr float kCameraNear = 10.0f;
	constexpr float kDefaultCameraNear = 100.0f;//SceneMainと同じ値
	constexpr float kCameraFar = 5000.0f;
}

BossAppearCamera::BossAppearCamera(std::weak_ptr<CameraManager> owner, std::weak_ptr<EnemyBase> boss) :
	CameraStateBase(owner),
	m_boss(boss)
{
}

BossAppearCamera::~BossAppearCamera()
{
}

void BossAppearCamera::Enter(CameraData data)
{
	m_angleH = data.angleH;
	m_angleV = data.angleV;
	m_timer = 0.0f;
	m_front = Vector3(0.0f, 0.0f, 1.0f);

	auto boss = m_boss.lock();
	if (boss)
	{
		m_bossPos = boss->GetRigidBody().GetPos();
		std::shared_ptr<Player> player;
		if (auto cameraManager = m_owner.lock())player = cameraManager->GetContext()->m_player.lock();
		if (player)
		{
			Vector3 toPlayer = player->GetRigidBody().GetPos() - m_bossPos;
			toPlayer.y = 0.0f;
			if (toPlayer.Magnitude() > 0.0f)m_front = toPlayer.Normalize();
		}
	}
	else
	{
		m_bossPos = data.target;
	}

	m_activeBlend = {};
	SetCameraNearFar(kCameraNear, kCameraFar);
	ApplyShot();
}

void BossAppearCamera::Update()
{
	m_timer += 1.0f;
	ApplyShot();
}

void BossAppearCamera::Exit()
{
	//m_angleH/m_angleVを、カメラ→注視点のベクトルから計算し直す(次のStateに正しい向きを渡すため)
	Vector3 toTarget = m_target - m_pos;
	float horizontalDist = Vector3(toTarget.x, 0.0f, toTarget.z).Magnitude();
	m_angleH = atan2f(toTarget.x, toTarget.z);
	m_angleV = atan2f(-toTarget.y, horizontalDist);//プラスでカメラが上(FixCameraPosと同じ向き)

	SetCameraNearFar(kDefaultCameraNear, kCameraFar);
}

void BossAppearCamera::FixCameraPos()
{
}

void BossAppearCamera::CameraSetting()
{
}

void BossAppearCamera::ApplyShot()
{
	const float t = std::clamp(m_timer / kPushFrame, 0.0f, 1.0f);
	const float ease = 1.0f - (1.0f - t) * (1.0f - t);//EaseOut
	const float front = std::lerp(kStartFront, kEndFront, ease);

	const Vector3 right = Vector3(-m_front.z, 0.0f, m_front.x);//カメラから見て右
	const Vector3 head = m_bossPos + m_front * kTargetFront + right * kTargetSide;
	m_pos = head + m_front * (front - kTargetFront) + Vector3(0.0f, kPosHeight, 0.0f);
	m_target = head + Vector3(0.0f, kTargetHeight, 0.0f);
	m_goalFov = kFov * kDegToRad;
	m_fov = m_goalFov;
	m_goalPos = m_pos;
	m_goalTarget = m_target;
}

