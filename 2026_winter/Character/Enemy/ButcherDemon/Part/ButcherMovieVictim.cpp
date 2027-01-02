#include "ButcherMovieVictim.h"
#include "Main/System.h"
#include "Math/Easing.h"
#include "Render/ModelShaderManager.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float kDegToRad = DX_PI_F / 180.0f;

	//Phaseが始まる時間(ムービーの時間)
	constexpr float kWalkTime = -120.0f;
	constexpr float kTurnTime = 105.0f;
	constexpr float kFlyTime = 170.0f;
	constexpr float kCrashTime = 194.0f;//車が無いときはここから滑る

	//歩き
	const Vector3 kWalkStartPos = Vector3(603.0f, 0.0f, -520.0f);
	const Vector3 kWalkEndPos = Vector3(130.0f, 0.0f, -520.0f);
	constexpr float kWalkRotY = 270.0f;
	constexpr float kWalkAnimSpeed = 0.41f;//足が滑らない速さ

	//振り向き
	const Vector3 kTurnEndPos = Vector3(110.0f, 0.0f, -520.0f);
	constexpr float kTurnRotY = 350.0f;
	constexpr float kTurnFrame = 23.0f;
	constexpr float kTurnEasePower = 2.0f;
	constexpr float kTurnAnimSpeed = 0.5f;
	constexpr float kTurnBlendFrame = 12.0f;

	//飛ぶ
	const Vector3 kFlyVel = Vector3(-46.0f, 6.6f, 0.0f);
	constexpr float kFlyGravity = 0.5f;
	constexpr float kFlyFrame = kCrashTime - kFlyTime;
	constexpr float kFlyPitch = 144.0f;//飛んでいる間に回る角度
	constexpr float kFlyAnimStartFrame = 20.0f;
	constexpr float kFlyAnimEndFrame = 50.0f;//この後は起き上がるので、倒れた所で止める
	constexpr float kFlyAnimSpeed = 0.9f;
	//車が無いときは、ちょうど1回転して寝た姿勢で落ちる
	constexpr float kFlySlidePitch = 360.0f;
	constexpr float kFlySlideRotY = 450.0f;//kDownRotY＋1周

	//倒れた向き
	constexpr float kDownRotY = 90.0f;

	//車にぶつかって落ちる
	const Vector3 kCrashPos = Vector3(-985.0f, 30.0f, -520.0f);
	const Vector3 kDeadPos = Vector3(-930.0f, 0.0f, -520.0f);
	constexpr float kCrashFrame = 10.0f;

	//床を滑る
	const Vector3 kSlideStartPos = Vector3(-994.0f, 14.0f, -520.0f);
	const Vector3 kSlideEndPos = Vector3(-1400.0f, 0.0f, -520.0f);
	constexpr float kSlideFrame = 18.0f;
	constexpr float kSlideEasePower = 2.0f;

	//縦に回すときの中心の高さ(体の真ん中)
	constexpr float kPitchCenterHeight = 100.0f;
}

ButcherMovieVictim::ButcherMovieVictim(const Vector3& origin, bool hasCar) :
	m_origin(origin),
	m_hasCar(hasCar)
{
	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemyModel));
	ChangePhase(Phase::Walk);
}

ButcherMovieVictim::~ButcherMovieVictim()
{
}

void ButcherMovieVictim::Update(float time)
{
	UpdatePhase(time);
	m_anim.Update();

	switch (m_phase)
	{
	case Phase::Walk:
		UpdateWalk(time);
		break;
	case Phase::Turn:
		UpdateTurn(time);
		break;
	case Phase::Fly:
		UpdateFly(time);
		break;
	case Phase::Crash:
		UpdateCrash(time);
		break;
	case Phase::Slide:
		UpdateSlide(time);
		break;
	}

	UpdateMatrix();
}

void ButcherMovieVictim::Draw()
{
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);
}

void ButcherMovieVictim::SetOpacity(float rate)
{
	MV1SetOpacityRate(m_modelHandle, rate);
}

void ButcherMovieVictim::UpdatePhase(float time)
{
	switch (m_phase)
	{
	case Phase::Walk:
		if (time >= kTurnTime)ChangePhase(Phase::Turn);
		break;
	case Phase::Turn:
		if (time >= kFlyTime)ChangePhase(Phase::Fly);
		break;
	case Phase::Fly:
		if (time < kCrashTime)break;
		if (m_hasCar)
		{
			ChangePhase(Phase::Crash);
		}
		else
		{
			ChangePhase(Phase::Slide);
		}
		break;
	case Phase::Crash:
	case Phase::Slide:
		//倒れたまま
		break;
	}
}

void ButcherMovieVictim::ChangePhase(Phase phase)
{
	m_phase = phase;

	switch (m_phase)
	{
	case Phase::Walk:
		m_anim.ChangeAnimWithModelHandle(m_modelHandle, "Walk_Loop_F_0_RM", true, kWalkAnimSpeed, -1.0f, 0.0f, 0.0f);
		break;
	case Phase::Turn:
		m_anim.ChangeAnimWithModelHandle(m_modelHandle, "Idle", true, kTurnAnimSpeed, -1.0f, 0.0f, kTurnBlendFrame);
		break;
	case Phase::Fly:
		m_anim.ChangeAnimWithModelHandle(m_modelHandle, "Kirimomi", false, kFlyAnimSpeed, kFlyAnimEndFrame, kFlyAnimStartFrame, 0.0f);
		break;
	case Phase::Crash:
	case Phase::Slide:
		//きりもみのアニメのまま
		break;
	}
}

void ButcherMovieVictim::UpdateWalk(float time)
{
	float t = (time - kWalkTime) / (kTurnTime - kWalkTime);
	t = std::clamp(t, 0.0f, 1.0f);

	m_pos = Vector3::Lerp(kWalkStartPos, kWalkEndPos, t);
	m_rotY = kWalkRotY;
}

void ButcherMovieVictim::UpdateTurn(float time)
{
	float t = std::clamp((time - kTurnTime) / kTurnFrame, 0.0f, 1.0f);
	t = Easing::Apply(EasingMode::EaseOut, t, kTurnEasePower);

	m_pos = Vector3::Lerp(kWalkEndPos, kTurnEndPos, t);
	m_rotY = std::lerp(kWalkRotY, kTurnRotY, t);
}

void ButcherMovieVictim::UpdateFly(float time)
{
	float frame = time - kFlyTime;
	float t = frame / kFlyFrame;

	//飛んだ時間から位置を出す(カメラの台本とずれないように)
	m_pos = kTurnEndPos + kFlyVel * frame;
	m_pos.y -= 0.5f * kFlyGravity * frame * frame;
	if (m_pos.y < 0.0f)m_pos.y = 0.0f;

	if (m_hasCar)
	{
		m_pitch = kFlyPitch * t;
		m_rotY = kTurnRotY;
	}
	else
	{
		m_pitch = kFlySlidePitch * t;
		m_rotY = std::lerp(kTurnRotY, kFlySlideRotY, t);
	}
}

void ButcherMovieVictim::UpdateCrash(float time)
{
	float t = std::clamp((time - kCrashTime) / kCrashFrame, 0.0f, 1.0f);

	m_pos = Vector3::Lerp(kCrashPos, kDeadPos, t);
	m_rotY = kDownRotY;
	m_pitch = 0.0f;
}

void ButcherMovieVictim::UpdateSlide(float time)
{
	//だんだん遅くなって止まる
	float t = std::clamp((time - kCrashTime) / kSlideFrame, 0.0f, 1.0f);
	t = Easing::Apply(EasingMode::EaseOut, t, kSlideEasePower);

	m_pos = Vector3::Lerp(kSlideStartPos, kSlideEndPos, t);
	m_rotY = kDownRotY;
	m_pitch = 0.0f;
}

void ButcherMovieVictim::UpdateMatrix()
{
	Vector3 worldPos = m_origin + m_pos;

	//体の真ん中を中心に縦に回す
	MATRIX mtx = MGetTranslate(VGet(0.0f, -kPitchCenterHeight, 0.0f));
	mtx = MMult(mtx, MGetRotX(m_pitch * kDegToRad));
	mtx = MMult(mtx, MGetTranslate(VGet(0.0f, kPitchCenterHeight, 0.0f)));
	//向き(モデルは180度ずれている)
	mtx = MMult(mtx, MGetRotY(m_rotY * kDegToRad + DX_PI_F));
	//位置
	mtx = MMult(mtx, MGetTranslate(worldPos.ToDxLibVector()));
	MV1SetMatrix(m_modelHandle, mtx);
}
