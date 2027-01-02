#include "GateOpenCamera.h"
#include "Main/System.h"
#include "../CameraManager.h"
#include "Character/Player/Player.h"
#include "PlayerFollowCamera.h"
#include <cmath>

namespace
{
	constexpr float kShowFrame = 120.0f;//戻り始めるまで
	constexpr float kDistance = 700.0f;//扉から手前への距離
	constexpr float kHeight = 100.0f;//扉の真ん中からの高さ
}

GateOpenCamera::GateOpenCamera(std::weak_ptr<CameraManager> owner, const Vector3& gatePos, float gateRotYDeg) :
	CameraStateBase(owner),
	m_gatePos(gatePos),
	m_gateRotYDeg(gateRotYDeg)
{
}

GateOpenCamera::~GateOpenCamera()
{
}

void GateOpenCamera::Enter(CameraData data)
{
	m_angleH = data.angleH;
	m_angleV = data.angleV;
	m_timer = 0.0f;
	ResetBlend(data.pos, data.target);

	const float rad = m_gateRotYDeg * DX_PI_F / 180.0f;
	Vector3 front = Vector3(sinf(rad), 0.0f, cosf(rad));

	//プレイヤーのいる側から見る
	if (auto cameraManager = m_owner.lock())
	{
		if (auto player = cameraManager->GetContext()->m_player.lock())
		{
			const Vector3 toPlayer = player->GetRigidBody().GetPos() - m_gatePos;
			if (toPlayer.Dot(front) < 0.0f)
			{
				front = front * -1.0f;
			}
		}
	}

	m_goalPos = m_gatePos + front * kDistance + Vector3(0.0f, kHeight, 0.0f);
	m_goalTarget = m_gatePos;
}

void GateOpenCamera::Update()
{
	m_timer += System::GetInstance().GetTimeScale();//扉と同じ進み方

	if (IsBlending())
	{
		UpdateBlend(m_goalPos, m_goalTarget);
	}
	else
	{
		m_pos = m_goalPos;
		m_target = m_goalTarget;
	}

	auto cameraManager = m_owner.lock();
	if (cameraManager && m_timer > kShowFrame)
	{
		cameraManager->ChangeState(std::make_shared<PlayerFollowCamera>(m_owner));
		return;
	}
}

void GateOpenCamera::Exit()
{
	//扉の方を向いたまま追従カメラに渡す
	Vector3 toTarget = m_target - m_pos;
	float horizontalDist = Vector3(toTarget.x, 0.0f, toTarget.z).Magnitude();
	m_angleH = atan2f(toTarget.x, toTarget.z);
	m_angleV = atan2f(-toTarget.y, horizontalDist);
}

void GateOpenCamera::FixCameraPos()
{
}

void GateOpenCamera::CameraSetting()
{
}
