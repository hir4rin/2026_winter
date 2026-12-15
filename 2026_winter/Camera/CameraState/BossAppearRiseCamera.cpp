#include "BossAppearRiseCamera.h"
#include "Main/System.h"
#include "../CameraManager.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Player/Player.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float kDegToRad = DX_PI_F / 180.0f;

	//ボスの足元から(前・横・高さ)//前はボス→プレイヤーの向き
	constexpr float kPosFront = 900.0f;
	constexpr float kPosSide = 250.0f;
	constexpr float kPosHeight = 60.0f;//低い所から見上げる
	constexpr float kStartTargetHeight = 80.0f;//起き上がりに合わせて上げる
	constexpr float kEndTargetHeight = 260.0f;
	constexpr float kTiltFrame = 150.0f;//起き上がりの長さ
	constexpr float kFov = 55.0f;
	constexpr float kReturnBlendFrame = 70.0f;//戦闘のカメラへ戻る長さ
	constexpr float kReturnEasingPower = 2.0f;

	constexpr float kCameraNear = 10.0f;
	constexpr float kDefaultCameraNear = 100.0f;//SceneMainと同じ値
	constexpr float kCameraFar = 5000.0f;
}

BossAppearRiseCamera::BossAppearRiseCamera(std::weak_ptr<CameraManager> owner, std::weak_ptr<EnemyBase> boss) :
	CameraStateBase(owner),
	m_boss(boss)
{
}

BossAppearRiseCamera::~BossAppearRiseCamera()
{
}

void BossAppearRiseCamera::Enter(CameraData data)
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
	m_side = Vector3(m_front.z, 0.0f, -m_front.x);

	m_activeBlend = {};
	SetCameraNearFar(kCameraNear, kCameraFar);
	ApplyShot();
}

void BossAppearRiseCamera::Update()
{
	m_timer += 1.0f;
	ApplyShot();
}

void BossAppearRiseCamera::Exit()
{
	//m_angleH/m_angleVを、カメラ→注視点のベクトルから計算し直す(次のStateに正しい向きを渡すため)
	Vector3 toTarget = m_target - m_pos;
	float horizontalDist = Vector3(toTarget.x, 0.0f, toTarget.z).Magnitude();
	m_angleH = atan2f(toTarget.x, toTarget.z);
	m_angleV = atan2f(-toTarget.y, horizontalDist);//プラスでカメラが上(FixCameraPosと同じ向き)

	SetCameraNearFar(kDefaultCameraNear, kCameraFar);
}

void BossAppearRiseCamera::FixCameraPos()
{
}

void BossAppearRiseCamera::CameraSetting()
{
}

void BossAppearRiseCamera::ApplyShot()
{
	const float t = std::clamp(m_timer / kTiltFrame, 0.0f, 1.0f);
	const float ease = t * t * (3.0f - 2.0f * t);//EaseInOut
	const float targetHeight = std::lerp(kStartTargetHeight, kEndTargetHeight, ease);

	m_pos = m_bossPos + m_front * kPosFront + m_side * kPosSide + Vector3(0.0f, kPosHeight, 0.0f);
	m_target = m_bossPos + Vector3(0.0f, targetHeight, 0.0f);
	m_goalFov = kFov * kDegToRad;
	m_fov = m_goalFov;
	m_goalPos = m_pos;
	m_goalTarget = m_target;
}

CameraStateBase::BlendSetting BossAppearRiseCamera::GetOverrideBlendSetting()const
{
	return BlendSetting{
		.mode = BlendSetting::Mode::Lerp,
		.duration = kReturnBlendFrame,
		.easingMode = EasingMode::EaseInOut,
		.easingPower = kReturnEasingPower,
		.pivot = Vector3(),
		.fovEasingMode = EasingMode::EaseInOut,
		.fovEasingPower = kReturnEasingPower,
	};
}
