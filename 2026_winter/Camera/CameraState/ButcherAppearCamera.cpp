#include "ButcherAppearCamera.h"
#include "PlayerFollowCamera.h"
#include "../CameraManager.h"
#include "Character/Enemy/EnemyBase.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float kDegToRad = DX_PI_F / 180.0f;

	//Phaseが始まる時間(ムービーの時間)
	constexpr float kSideTime = -120.0f;
	constexpr float kLookUpTime = 118.0f;
	constexpr float kHitTime = 148.0f;
	constexpr float kCrashTime = 181.0f;
	constexpr float kRoarTime = 222.0f;
	constexpr float kBackTime = 316.0f;

	//位置は全部、中ボスが出てくる所から
	//横から//剣兵と一緒に歩く
	const Vector3 kSideStartPos = Vector3(583.0f, 118.0f, -940.0f);
	const Vector3 kSideEndPos = Vector3(110.0f, 118.0f, -940.0f);
	const Vector3 kSideStartTarget = Vector3(583.0f, 112.0f, -520.0f);
	const Vector3 kSideEndTarget = Vector3(110.0f, 112.0f, -520.0f);
	constexpr float kSideFov = 28.0f;
	constexpr float kSideFrame = 225.0f;//剣兵が止まるまで

	//見上げると、壁だと思った物が鬼
	const Vector3 kLookUpPos = Vector3(150.0f, 45.0f, -880.0f);
	const Vector3 kLookUpTarget = Vector3(50.0f, 235.0f, -380.0f);
	constexpr float kLookUpFov = 52.0f;
	constexpr float kLookUpFrame = 30.0f;
	constexpr float kLookUpEasePower = 2.0f;

	//少し寄りながら、殴られるのを映す
	const Vector3 kHitPos = Vector3(150.0f, 45.0f, -870.0f);
	const Vector3 kHitTarget = Vector3(45.0f, 235.0f, -380.0f);
	constexpr float kHitFrame = 22.0f;

	//車にぶつかる
	const Vector3 kCrashStartPos = Vector3(-560.0f, 120.0f, -980.0f);
	const Vector3 kCrashEndPos = Vector3(-545.0f, 120.0f, -990.0f);
	const Vector3 kCrashStartTarget = Vector3(-960.0f, 90.0f, -500.0f);
	const Vector3 kCrashEndTarget = Vector3(-960.0f, 75.0f, -500.0f);
	constexpr float kCrashStartFov = 55.0f;
	constexpr float kCrashEndFov = 53.0f;
	constexpr float kCrashFrame = 41.0f;

	//吠える
	const Vector3 kRoarStartPos = Vector3(160.0f, 38.0f, -700.0f);
	const Vector3 kRoarEndPos = Vector3(130.0f, 45.0f, -770.0f);
	const Vector3 kRoarStartTarget = Vector3(15.0f, 225.0f, -270.0f);
	const Vector3 kRoarEndTarget = Vector3(15.0f, 235.0f, -270.0f);
	constexpr float kRoarStartFov = 56.0f;
	constexpr float kRoarEndFov = 60.0f;
	constexpr float kRoarFrame = 94.0f;

	//プレイヤーの後ろまで引く//最後は追従カメラと同じ位置
	const Vector3 kBackPos = Vector3(0.0f, 260.0f, -1690.0f);
	const Vector3 kBackTarget = Vector3(0.0f, 150.0f, -1350.0f);
	constexpr float kBackFov = 60.0f;
	constexpr float kBackFrame = 66.0f;
	constexpr float kBackEasePower = 2.0f;

	//寄りではニアを近く//引いたら戻す(近いままだと、遠くの鬼のエプロンに体が透ける)
	constexpr float kNearChangeTime = 335.0f;
	constexpr float kCameraNear = 10.0f;
	constexpr float kDefaultCameraNear = 100.0f;//SceneMainと同じ値
	constexpr float kCameraFar = 5000.0f;
}

ButcherAppearCamera::ButcherAppearCamera(std::weak_ptr<CameraManager> owner, std::weak_ptr<EnemyBase> boss, const Vector3& origin) :
	CameraStateBase(owner),
	m_boss(boss),
	m_origin(origin)
{
}

ButcherAppearCamera::~ButcherAppearCamera()
{
}

void ButcherAppearCamera::Enter(CameraData data)
{
	m_angleH = data.angleH;
	m_angleV = data.angleV;
	m_activeBlend = {};
	m_phase = Phase::Side;
	UpdateSide();
	ApplyCamera();
}

void ButcherAppearCamera::Update()
{
	//鬼がデバッグで消されたら戻る(入力止めは追従カメラが解く)
	if (m_boss.expired())
	{
		auto owner = m_owner.lock();
		if (!owner)return;
		owner->ChangeState(std::make_shared<PlayerFollowCamera>(owner));
		return;
	}

	UpdatePhase();

	switch (m_phase)
	{
	case Phase::Side:
		UpdateSide();
		break;
	case Phase::LookUp:
		UpdateLookUp();
		break;
	case Phase::Hit:
		UpdateHit();
		break;
	case Phase::Crash:
		UpdateCrash();
		break;
	case Phase::Roar:
		UpdateRoar();
		break;
	case Phase::Back:
		UpdateBack();
		break;
	}

	ApplyCamera();
}

void ButcherAppearCamera::Exit()
{
	//m_angleH/m_angleVを、カメラ→注視点のベクトルから計算し直す(次のStateに正しい向きを渡すため)
	Vector3 toTarget = m_target - m_pos;
	float horizontalDist = Vector3(toTarget.x, 0.0f, toTarget.z).Magnitude();
	m_angleH = atan2f(toTarget.x, toTarget.z);
	m_angleV = atan2f(-toTarget.y, horizontalDist);//プラスでカメラが上(FixCameraPosと同じ向き)

	SetCameraNearFar(kDefaultCameraNear, kCameraFar);
}

void ButcherAppearCamera::FixCameraPos()
{
}

void ButcherAppearCamera::CameraSetting()
{
}

void ButcherAppearCamera::UpdatePhase()
{
	switch (m_phase)
	{
	case Phase::Side:
		if (m_time >= kLookUpTime)m_phase = Phase::LookUp;
		break;
	case Phase::LookUp:
		if (m_time >= kHitTime)m_phase = Phase::Hit;
		break;
	case Phase::Hit:
		if (m_time >= kCrashTime)m_phase = Phase::Crash;
		break;
	case Phase::Crash:
		if (m_time >= kRoarTime)m_phase = Phase::Roar;
		break;
	case Phase::Roar:
		if (m_time >= kBackTime)m_phase = Phase::Back;
		break;
	case Phase::Back:
		//ムービーが終わるまでこのまま
		break;
	}
}

void ButcherAppearCamera::UpdateSide()
{
	float t = std::clamp((m_time - kSideTime) / kSideFrame, 0.0f, 1.0f);

	m_pos = m_origin + Vector3::Lerp(kSideStartPos, kSideEndPos, t);
	m_target = m_origin + Vector3::Lerp(kSideStartTarget, kSideEndTarget, t);
	m_goalFov = kSideFov * kDegToRad;
}

void ButcherAppearCamera::UpdateLookUp()
{
	float t = std::clamp((m_time - kLookUpTime) / kLookUpFrame, 0.0f, 1.0f);
	t = Easing::Apply(EasingMode::EaseInOut, t, kLookUpEasePower);

	//横から映していた所から動く
	m_pos = m_origin + Vector3::Lerp(kSideEndPos, kLookUpPos, t);
	m_target = m_origin + Vector3::Lerp(kSideEndTarget, kLookUpTarget, t);
	m_goalFov = std::lerp(kSideFov, kLookUpFov, t) * kDegToRad;
}

void ButcherAppearCamera::UpdateHit()
{
	float t = std::clamp((m_time - kHitTime) / kHitFrame, 0.0f, 1.0f);

	m_pos = m_origin + Vector3::Lerp(kLookUpPos, kHitPos, t);
	m_target = m_origin + Vector3::Lerp(kLookUpTarget, kHitTarget, t);
	m_goalFov = kLookUpFov * kDegToRad;
}

void ButcherAppearCamera::UpdateCrash()
{
	float t = std::clamp((m_time - kCrashTime) / kCrashFrame, 0.0f, 1.0f);

	m_pos = m_origin + Vector3::Lerp(kCrashStartPos, kCrashEndPos, t);
	m_target = m_origin + Vector3::Lerp(kCrashStartTarget, kCrashEndTarget, t);
	m_goalFov = std::lerp(kCrashStartFov, kCrashEndFov, t) * kDegToRad;
}

void ButcherAppearCamera::UpdateRoar()
{
	float t = std::clamp((m_time - kRoarTime) / kRoarFrame, 0.0f, 1.0f);

	m_pos = m_origin + Vector3::Lerp(kRoarStartPos, kRoarEndPos, t);
	m_target = m_origin + Vector3::Lerp(kRoarStartTarget, kRoarEndTarget, t);
	m_goalFov = std::lerp(kRoarStartFov, kRoarEndFov, t) * kDegToRad;
}

void ButcherAppearCamera::UpdateBack()
{
	float t = std::clamp((m_time - kBackTime) / kBackFrame, 0.0f, 1.0f);
	t = Easing::Apply(EasingMode::EaseInOut, t, kBackEasePower);

	//吠えていた所から引く
	m_pos = m_origin + Vector3::Lerp(kRoarEndPos, kBackPos, t);
	m_target = m_origin + Vector3::Lerp(kRoarEndTarget, kBackTarget, t);
	m_goalFov = std::lerp(kRoarEndFov, kBackFov, t) * kDegToRad;
}

void ButcherAppearCamera::ApplyCamera()
{
	//ブレンドは使わないので、目標も今の値と同じにする
	m_goalPos = m_pos;
	m_goalTarget = m_target;
	m_fov = m_goalFov;

	float nearDist = kCameraNear;
	if (m_time > kNearChangeTime)nearDist = kDefaultCameraNear;
	SetCameraNearFar(nearDist, kCameraFar);
}
