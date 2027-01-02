#include "ButcherAppear.h"
#include "Character/Enemy/ButcherDemon/BossEnemyButcher.h"
#include "Character/Enemy/ButcherDemon/Part/ButcherMovieVictim.h"
#include "Character/Enemy/State/Locomotion/EnemyIdle.h"
#include "Character/Player/Player.h"
#include "Camera/CameraManager.h"
#include "Camera/CameraState/ButcherAppearCamera.h"
#include "Camera/CameraState/PlayerFollowCamera.h"
#include "Battle/BattleManager.h"
#include "Render/BloodDecalManager.h"
#include "Render/EffectManager.h"
#include "Sound/SoundManager.h"
#include "Main/System.h"
#include <cmath>
#include <format>

//時間(フレーム)・位置は tools/BossMovieMock/capture/B.txt と同じ
//位置は中ボスが出てくる所が原点で、+Zが奥・プレイヤーは-Z側から来る
namespace
{
	constexpr float kDegToRad = DX_PI_F / 180.0f;

	//Phaseが始まる時間(ムービーの時間)
	constexpr float kStartTime = -89.0f;//剣兵が歩いている途中から映す
	constexpr float kWindUpTime = 132.0f;
	constexpr float kSwingTime = 163.0f;
	constexpr float kSwingEndTime = 174.0f;
	constexpr float kRoarTime = 222.0f;
	constexpr float kReadyTime = 314.0f;
	constexpr float kEndTime = 382.0f;//操作できるようになる

	//音や血を出す時間
	constexpr float kGrowlTime = 112.0f;//剣兵の後ろでうなる
	constexpr float kSwingSeTime = 160.0f;
	constexpr float kHitTime = 169.0f;//石槌が剣兵に当たる
	constexpr float kHitBloodTime = 171.0f;
	constexpr float kCrashTime = 194.0f;//剣兵が車にぶつかる(車が無ければ床に落ちる)
	constexpr float kCrashBloodTime = 196.0f;
	constexpr float kBodyFallTime = 203.0f;
	constexpr float kRoarVoiceTime = 250.0f;//吠える瞬間

	const Vector3 kBossPos = Vector3(10.0f, 0.0f, -270.0f);//鬼が立つ所
	constexpr float kBossRotYDeg = 180.0f;//-Zを向く
	const Vector3 kPlayerPos = Vector3(0.0f, 0.0f, -1350.0f);//終わりにプレイヤーが立つ所//そこまでは映らない

	//鬼のアニメ
	constexpr float kIdleAnimSpeed = 0.5f;
	constexpr float kWindUpAnimSpeed = 0.07f;//ゆっくり振りかぶる
	constexpr float kWindUpBlendFrame = 16.0f;
	constexpr float kSwingAnimStartFrame = 2.0f;
	constexpr float kSwingAnimSpeed = 0.57f;
	constexpr float kSwingEndAnimStartFrame = 8.3f;
	constexpr float kSwingEndAnimSpeed = 0.3f;
	constexpr float kRoarAnimSpeed = 0.85f;
	constexpr float kRoarBlendFrame = 14.0f;
	constexpr float kReadyBlendFrame = 25.0f;

	//当たった瞬間
	constexpr float kHitStopScale = 0.03f;
	constexpr int kHitStopFrame = 10;
	constexpr float kHitShakePower = 14.0f;
	constexpr float kHitShakeTime = 18.0f;
	constexpr float kHitPunch = 8.0f;
	constexpr float kHitPunchTime = 16.0f;
	constexpr float kHitWindScale = 14.0f;
	constexpr float kHitBloodScale = 20.0f;
	//車にぶつかった瞬間
	constexpr float kCrashStopScale = 0.1f;
	constexpr int kCrashStopFrame = 5;
	constexpr float kCrashShakePower = 18.0f;
	constexpr float kCrashShakeTime = 22.0f;
	constexpr float kCrashDustScale = 8.0f;
	constexpr float kCrashBloodScale = 20.0f;
	//車が無いとき//床に落ちた所と、滑って止まる所(ButcherMovieVictim と合わせる)
	const Vector3 kSlideStartPos = Vector3(-990.0f, 0.0f, -520.0f);
	const Vector3 kSlideEndPos = Vector3(-1400.0f, 0.0f, -520.0f);
	constexpr float kSlideBloodHeight = 40.0f;
	constexpr float kSlideRotYDeg = 270.0f;//飛んでいく向き
	//吠える
	constexpr float kRoarShakePower = 12.0f;
	constexpr float kRoarShakeTime = 50.0f;
	constexpr float kRoarPunch = 8.0f;
	constexpr float kRoarPunchTime = 30.0f;
	constexpr float kRoarDustScale = 9.0f;
	constexpr int kMovieBgmFadeFrame = 60;//ステージの曲→ムービーの曲
	constexpr int kBossBgmFadeFrame = 10;//ムービーの曲→戦いの曲(吠えた瞬間)
	const char* kHeadFrameName = "DEF-spine.006";//空気のゆがみの中心

	constexpr float kPunchInFrame = 2.0f;//画角が広がりきるまで
	constexpr float kPunchOutPower = 2.0f;
	constexpr float kReturnCameraAngleV = DX_PI_F / 10.0f;//戻るカメラの縦の角度(PlayerFollowCamera と同じ)
}

ButcherAppear::ButcherAppear(std::weak_ptr<EnemyBase> owner, bool hasCar) :
	EnemyStateBase(owner),
	m_hasCar(hasCar)
{
}

ButcherAppear::~ButcherAppear()
{
}

void ButcherAppear::Enter()
{
	auto owner = GetBoss();
	if (!owner)return;
	m_origin = owner->m_rb.m_pos;
	m_time = kStartTime;
	m_prevTime = kStartTime;

	owner->m_rb.m_vel = Vector3(0, 0, 0);
	owner->m_rb.m_pos = ToWorld(kBossPos);
	owner->SetFacing(kBossRotYDeg);
	owner->m_isLookAtPlayer = false;
	owner->m_isStartRoared = true;//ムービーで吠えるので、戦いの始まりには吠えない
	owner->m_victim = std::make_shared<ButcherMovieVictim>(m_origin, m_hasCar);
	owner->m_victim->Update(m_time);
	ChangePhase(Phase::Stand);

	System::GetInstance().GetBattleMgr()->SetIsEventPlaying(true);
	System::GetInstance().GetSoundManager().ChangeBgm("MidBossMovie", kMovieBgmFadeFrame);
	PlacePlayer();

	auto player = owner->m_player.lock();
	if (!player)return;
	auto camera = player->GetCameraManager().lock();
	if (!camera)return;
	m_camera = std::make_shared<ButcherAppearCamera>(camera, owner, m_origin);
	m_camera->SetTime(m_time);
	camera->ChangeState(m_camera);
}

void ButcherAppear::Update()
{
	auto owner = GetBoss();
	if (!owner)return;
	owner->m_rb.m_vel = Vector3(0, 0, 0);

	m_prevTime = m_time;
	m_time += System::GetInstance().GetTimeScale();

	switch (m_phase)
	{
	case Phase::Stand:
		UpdateStand();
		break;
	case Phase::WindUp:
		UpdateWindUp();
		break;
	case Phase::Swing:
		UpdateSwing();
		break;
	case Phase::SwingEnd:
		UpdateSwingEnd();
		break;
	case Phase::Roar:
		UpdateRoar();
		break;
	case Phase::Ready:
		//カメラがプレイヤーの後ろに戻るのを待つ
		break;
	}

	//剣兵役とカメラも同じ時間で動かす
	if (owner->m_victim)owner->m_victim->Update(m_time);
	if (m_camera)m_camera->SetTime(m_time);

	if (m_time >= kEndTime)
	{
		Finish();
	}
}

void ButcherAppear::Exit()
{
	if (m_isFinished)return;
	//途中で抜けても止まったままにしない//鬼ごと消されたときは、カメラが自分で戻る
	if (!GetBoss())return;
	System::GetInstance().SetTimeScaleForFrames(1.0f, 0);
	System::GetInstance().GetBattleMgr()->SetIsEventPlaying(false);
	ReturnCamera();
}

std::string ButcherAppear::GetDebugInfo() const
{
	return std::format("{:.0f}/{:.0f}", m_time, kEndTime);
}

void ButcherAppear::ChangePhase(Phase phase)
{
	auto owner = GetBoss();
	if (!owner)return;
	m_phase = phase;

	switch (m_phase)
	{
	case Phase::Stand:
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName("Idle"), true, kIdleAnimSpeed, -1.0f, 0.0f, 0.0f);
		break;
	case Phase::WindUp:
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName("Sweep"), false, kWindUpAnimSpeed, -1.0f, 0.0f, kWindUpBlendFrame);
		break;
	case Phase::Swing:
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName("Sweep"), false, kSwingAnimSpeed, -1.0f, kSwingAnimStartFrame, 0.0f);
		break;
	case Phase::SwingEnd:
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName("Sweep"), false, kSwingEndAnimSpeed, -1.0f, kSwingEndAnimStartFrame, 0.0f);
		break;
	case Phase::Roar:
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName("Roar"), false, kRoarAnimSpeed, -1.0f, 0.0f, kRoarBlendFrame);
		break;
	case Phase::Ready:
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName("Idle"), true, kIdleAnimSpeed, -1.0f, 0.0f, kReadyBlendFrame);
		break;
	}
}

bool ButcherAppear::IsJustTime(float time) const
{
	return m_prevTime < time && m_time >= time;
}

void ButcherAppear::UpdateStand()
{
	if (IsJustTime(kGrowlTime))
	{
		System::GetInstance().GetSoundManager().PlaySE("VoiceButcherGrowl");
	}

	if (m_time >= kWindUpTime)ChangePhase(Phase::WindUp);
}

void ButcherAppear::UpdateWindUp()
{
	if (IsJustTime(kSwingSeTime))
	{
		System::GetInstance().GetSoundManager().PlaySE("BossSwing");
	}

	if (m_time >= kSwingTime)ChangePhase(Phase::Swing);
}

void ButcherAppear::UpdateSwing()
{
	if (IsJustTime(kHitTime))OnHit();
	if (IsJustTime(kHitBloodTime))OnHitBlood();

	if (m_time >= kSwingEndTime)ChangePhase(Phase::SwingEnd);
}

void ButcherAppear::UpdateSwingEnd()
{
	if (IsJustTime(kCrashTime))OnCrash();
	if (IsJustTime(kCrashBloodTime))OnCrashBlood();
	if (IsJustTime(kBodyFallTime))OnBodyFall();

	if (m_time >= kRoarTime)ChangePhase(Phase::Roar);
}

void ButcherAppear::UpdateRoar()
{
	if (IsJustTime(kRoarVoiceTime))OnRoar();

	if (m_time >= kReadyTime)ChangePhase(Phase::Ready);
}

void ButcherAppear::OnHit()
{
	System::GetInstance().SetTimeScaleForFrames(kHitStopScale, kHitStopFrame);
	Impact(kHitShakePower, kHitShakeTime, kHitPunch, kHitPunchTime);
	PlayEffect(AsyncData::KingmechSweepWindEffect, Vector3(10.0f, -110.0f, -270.0f), kHitWindScale, 180.0f);
	PlayEffect(AsyncData::BloodHitEffect, Vector3(90.0f, 120.0f, -500.0f), kHitBloodScale, 270.0f);
	System::GetInstance().GetSoundManager().PlaySE("PartBreak");
	System::GetInstance().GetSoundManager().PlaySE("VoiceEnemyDie0");//剣兵の断末魔
}

void ButcherAppear::OnHitBlood()
{
	SpawnFloorBlood(Vector3(40.0f, 0.0f, -520.0f), 270.0f, true);
}

void ButcherAppear::OnCrash()
{
	System::GetInstance().SetTimeScaleForFrames(kCrashStopScale, kCrashStopFrame);
	Impact(kCrashShakePower, kCrashShakeTime, 0.0f, 0.0f);
	System::GetInstance().GetSoundManager().PlaySE("BossStomp");
	if (!m_hasCar)
	{
		PlayEffect(AsyncData::KingmechDustEffect, kSlideStartPos, kCrashDustScale, 0.0f);
		PlayEffect(AsyncData::BloodHitEffect, kSlideStartPos + Vector3(0.0f, kSlideBloodHeight, 0.0f), kCrashBloodScale, kSlideRotYDeg);
		return;
	}
	PlayEffect(AsyncData::KingmechDustEffect, Vector3(-960.0f, 0.0f, -520.0f), kCrashDustScale, 0.0f);
	PlayEffect(AsyncData::BloodHitEffect, Vector3(-950.0f, 60.0f, -520.0f), kCrashBloodScale, 90.0f);
}

void ButcherAppear::OnCrashBlood()
{
	if (!m_hasCar)
	{
		SpawnFloorBlood(kSlideStartPos, kSlideRotYDeg, false);
		return;
	}
	SpawnFloorBlood(Vector3(-975.0f, 0.0f, -520.0f), 90.0f, false);
}

void ButcherAppear::OnBodyFall()
{
	if (!m_hasCar)
	{
		SpawnFloorBlood(kSlideEndPos, kSlideRotYDeg, true);
		return;
	}
	SpawnFloorBlood(Vector3(-930.0f, 0.0f, -520.0f), 90.0f, true);
}

void ButcherAppear::OnRoar()
{
	auto owner = GetBoss();
	if (!owner)return;
	Impact(kRoarShakePower, kRoarShakeTime, kRoarPunch, kRoarPunchTime);
	PlayEffect(AsyncData::KingmechDustEffect, kBossPos, kRoarDustScale, 0.0f);
	const int headFrame = MV1SearchFrame(owner->m_modelHandle, kHeadFrameName);
	System::GetInstance().GetBattleMgr()->RequestRoarFx(Vector3::FromDxLibVector(MV1GetFramePosition(owner->m_modelHandle, headFrame)));
	System::GetInstance().GetSoundManager().PlaySE("VoiceButcherRoar");
	System::GetInstance().GetSoundManager().ChangeBgm(owner->GetBossBgm(), kBossBgmFadeFrame);
}

std::shared_ptr<BossEnemyButcher> ButcherAppear::GetBoss() const
{
	return std::dynamic_pointer_cast<BossEnemyButcher>(m_owner.lock());
}

Vector3 ButcherAppear::ToWorld(const Vector3& local) const
{
	return m_origin + local;
}

void ButcherAppear::PlayEffect(AsyncData effect, const Vector3& local, float scale, float rotYDeg)
{
	EffectManager::GetInstance().Play(effect, ToWorld(local), rotYDeg * kDegToRad, scale);
}

void ButcherAppear::SpawnFloorBlood(const Vector3& local, float rotYDeg, bool isLarge)
{
	auto decalMgr = System::GetInstance().GetBattleMgr()->GetBloodDecalMgr().lock();
	if (!decalMgr)return;
	BloodAmount amount = BloodAmount::Small;
	if (isLarge)amount = BloodAmount::Large;
	const float rad = rotYDeg * kDegToRad;
	decalMgr->Spawn(ToWorld(local), Vector3(sinf(rad), 0.0f, cosf(rad)), amount);
}

void ButcherAppear::Impact(float shakePower, float shakeTime, float punchDeg, float punchTime)
{
	auto owner = GetBoss();
	if (!owner)return;
	auto player = owner->m_player.lock();
	if (!player)return;
	auto camera = player->GetCameraManager().lock();
	if (!camera)return;
	camera->StartCameraShake(shakePower, shakeTime);
	if (punchTime <= 0.0f)return;
	camera->StartFovPunch(punchDeg, punchTime, kPunchInFrame, kPunchOutPower);
}

void ButcherAppear::PlacePlayer()
{
	auto owner = GetBoss();
	if (!owner)return;
	auto player = owner->m_player.lock();
	if (!player)return;
	player->ForceIdleState();//走り込み・攻撃の途中でも止める
	player->GetRigidBody().ResetVel();
	player->SetPos(ToWorld(kPlayerPos));
	player->SetFacing(0.0f);
}

void ButcherAppear::ReturnCamera()
{
	auto owner = GetBoss();
	if (!owner)return;
	auto player = owner->m_player.lock();
	if (!player)return;
	auto camera = player->GetCameraManager().lock();
	if (!camera)return;
	//プレイヤーの後ろから鬼を見る向き
	const Vector3 toBoss = owner->m_rb.m_pos - player->GetRigidBody().GetPos();
	auto follow = std::make_shared<PlayerFollowCamera>(camera);
	follow->SetCameraAngle(atan2f(toBoss.x, toBoss.z), kReturnCameraAngleV);
	camera->ChangeState(follow);
}

void ButcherAppear::Finish()
{
	auto owner = GetBoss();
	if (!owner)return;
	m_isFinished = true;
	System::GetInstance().GetBattleMgr()->SetIsEventPlaying(false);
	ReturnCamera();
	owner->ChangeState(std::make_shared<EnemyIdle>(owner));
}
