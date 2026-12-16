#include "KingmechAppear.h"
#include "Character/Enemy/Kingmech/BossEnemyKingmech.h"
#include "Character/Player/Player.h"
#include "Camera/CameraManager.h"
#include "Camera/CameraState/BossAppearCamera.h"
#include "Camera/CameraState/BossAppearRiseCamera.h"
#include "Camera/CameraState/PlayerFollowCamera.h"
#include "Battle/BattleManager.h"
#include "Render/EffectManager.h"
#include "Sound/SoundManager.h"
#include "Main/System.h"
#include "Character/Enemy/State/Locomotion/EnemyIdle.h"
#include "EffekseerForDXLib.h"
#include <cmath>

namespace
{
	//アニメ
	const char* kSleepAnim = "Idle1_Toilet";//うずくまって待つ
	const char* kRiseAnim = "TransitionIdle1ToIdle3";//起き上がる(60F)
	const char* kRoarAnim = "Roar";//吠える(65F)

	//段のフレーム(実フレーム)
	constexpr float kEyeFrame = 40.0f;//目が光る
	constexpr float kRiseFrame = 70.0f;//起き上がり始め//カメラを切り替える
	constexpr float kRoarFrame = 220.0f;//吠える//曲を鳴らす
	constexpr float kEndFrame = 285.0f;//戦闘開始
	constexpr int kStageBgmFadeFrame = 30;//ステージの曲を止める

	//目(head の骨から見た位置。骨のXが上・Yが後ろ・Zが横。モデルの単位)//tools/BossAppear/headshot で決めた
	constexpr float kEyeUp = -16.4f;
	constexpr float kEyeFront = -21.0f;//仮面の少し前
	constexpr float kEyeSide = 9.0f;
	const char* kHeadFrameName = "head";
	constexpr float kEyeEffectScale = 30.0f;//1/20で作っている(20で等倍)

	//カメラの揺れ
	constexpr float kEyeShakePower = 3.0f;
	constexpr float kEyeShakeTime = 10.0f;
	constexpr float kRoarShakePower = 12.0f;
	constexpr float kRoarShakeTime = 60.0f;
	constexpr float kRoarFovPunch = 8.0f;//吠えた瞬間に画角を広げる
	constexpr float kRoarFovPunchTime = 30.0f;
	constexpr float kRoarFovPunchIn = 3.0f;
	constexpr float kRoarFovPunchPower = 2.0f;
	constexpr float kRiseDustScale = 20.0f;//土煙(1/20で作っている)
	constexpr float kRoarDustScale = 14.0f;

	constexpr float kReturnCameraAngleV = DX_PI_F / 10.0f;//戻るカメラの縦の角度(PlayerFollowCamera と同じ)
}

KingmechAppear::KingmechAppear(std::weak_ptr<EnemyBase> owner) :
	EnemyStateBase(owner)
{
}

KingmechAppear::~KingmechAppear()
{
}

void KingmechAppear::Enter()
{
	auto owner = GetBoss();
	if (!owner)return;
	owner->m_rb.m_vel = Vector3(0, 0, 0);
	owner->m_isLookAtPlayer = false;

	//プレイヤーの方を向いてうずくまる
	Vector3 toPlayer = owner->TargetPlayerPos() - owner->m_rb.m_pos;
	toPlayer.y = 0.0f;
	if (toPlayer.Magnitude() > 0.0f)
	{
		const float deg = atan2f(toPlayer.x, toPlayer.z) * 180.0f / DX_PI_F;
		owner->SetFacing(deg);
	}
	ChangeAnim(kSleepAnim, true, 0.0f);//最初からうずくまっている

	System::GetInstance().GetBattleMgr()->SetIsEventPlaying(true);
	System::GetInstance().GetSoundManager().FadeOutBgm(kStageBgmFadeFrame);
	ChangeCamera(false);
}

void KingmechAppear::Update()
{
	auto owner = GetBoss();
	if (!owner)return;
	owner->m_rb.m_vel = Vector3(0, 0, 0);
	m_frame += 1.0f;
	UpdateEyePos();

	auto& sound = System::GetInstance().GetSoundManager();
	//目が光る
	if (m_step == 0 && m_frame >= kEyeFrame)
	{
		m_step = 1;
		auto& effect = EffectManager::GetInstance();
		m_eyeHandles[0] = effect.Play(AsyncData::KingmechEyeGlowEffect, GetEyePos(1.0f), 0.0f, kEyeEffectScale);
		m_eyeHandles[1] = effect.Play(AsyncData::KingmechEyeGlowEffect, GetEyePos(-1.0f), 0.0f, kEyeEffectScale);
		sound.PlaySE(sound.HasSE("BossBoot") ? "BossBoot" : "FinisherCharge");//起動の音が無ければ仮の音
		if (auto player = owner->m_player.lock())
		{
			if (auto camera = player->GetCameraManager().lock())camera->StartCameraShake(kEyeShakePower, kEyeShakeTime);
		}
	}
	//起き上がる
	if (m_step == 1 && m_frame >= kRiseFrame)
	{
		m_step = 2;
		ChangeAnim(kRiseAnim, false);
		EffectManager::GetInstance().Play(AsyncData::KingmechDustEffect, owner->m_rb.m_pos, 0.0f, kRiseDustScale);
		ChangeCamera(true);
	}
	//吠える
	if (m_step == 2 && m_frame >= kRoarFrame)
	{
		m_step = 3;
		ChangeAnim(kRoarAnim, false);
		EffectManager::GetInstance().Play(AsyncData::KingmechDustEffect, owner->m_rb.m_pos, 0.0f, kRoarDustScale);
		System::GetInstance().GetBattleMgr()->RequestRoarFx(GetEyePos(0.0f));
		sound.PlaySE("BossRoar");
		sound.ChangeBgm("Boss", 0);
		if (auto player = owner->m_player.lock())
		{
			if (auto camera = player->GetCameraManager().lock())
			{
				camera->StartCameraShake(kRoarShakePower, kRoarShakeTime);
				camera->StartFovPunch(kRoarFovPunch, kRoarFovPunchTime, kRoarFovPunchIn, kRoarFovPunchPower);
			}
		}
	}
	if (m_frame >= kEndFrame)
	{
		Finish();
	}
}

void KingmechAppear::Exit()
{
	StopEyes();
	//途中で抜けても止まったままにしない
	if (!m_isFinished)
	{
		System::GetInstance().GetBattleMgr()->SetIsEventPlaying(false);
	}
}

bool KingmechAppear::IsPlaying() const
{
	return !m_isFinished;
}

std::shared_ptr<BossEnemyKingmech> KingmechAppear::GetBoss() const
{
	return std::dynamic_pointer_cast<BossEnemyKingmech>(m_owner.lock());
}

void KingmechAppear::ChangeAnim(const char* key, bool isLoop, float blendFrame)
{
	auto owner = GetBoss();
	if (!owner)return;
	owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName(key), isLoop, owner->GetAnimSpeed(key), -1.0f, 0.0f, blendFrame);
}

void KingmechAppear::ChangeCamera(bool isRise)
{
	auto owner = GetBoss();
	if (!owner)return;
	auto player = owner->m_player.lock();
	if (!player)return;
	auto camera = player->GetCameraManager().lock();
	if (!camera)return;

	if (isRise)
	{
		camera->ChangeState(std::make_shared<BossAppearRiseCamera>(camera, owner));
		return;
	}
	camera->ChangeState(std::make_shared<BossAppearCamera>(camera, owner));
}

Vector3 KingmechAppear::GetEyePos(float side) const
{
	auto owner = GetBoss();
	if (!owner)return Vector3();
	const int head = MV1SearchFrame(owner->m_modelHandle, kHeadFrameName);
	if (head < 0)return owner->m_rb.m_pos;
	const MATRIX mat = MV1GetFrameLocalWorldMatrix(owner->m_modelHandle, head);
	const VECTOR pos = VTransform(VGet(kEyeUp, kEyeFront, kEyeSide * side), mat);
	return Vector3(pos.x, pos.y, pos.z);
}

void KingmechAppear::UpdateEyePos()
{
	for (int i = 0; i < 2; i++)
	{
		if (m_eyeHandles[i] < 0)continue;
		float side = 1.0f;
		if (i == 1)side = -1.0f;
		const Vector3 pos = GetEyePos(side);
		SetPosPlayingEffekseer3DEffect(m_eyeHandles[i], pos.x, pos.y, pos.z);
	}
}

void KingmechAppear::StopEyes()
{
	for (int& handle : m_eyeHandles)
	{
		if (handle < 0)continue;
		StopEffekseer3DEffect(handle);
		handle = -1;
	}
}

void KingmechAppear::Finish()
{
	auto owner = GetBoss();
	if (!owner)return;
	m_isFinished = true;
	StopEyes();
	System::GetInstance().GetBattleMgr()->SetIsEventPlaying(false);
	if (auto player = owner->m_player.lock())
	{
		if (auto camera = player->GetCameraManager().lock())
		{
			//プレイヤーの後ろからボスを見る向きで戻す(ゆっくり戻すブレンドだと向きが引き継がれないため)
			Vector3 toBoss = owner->m_rb.m_pos - player->GetRigidBody().GetPos();
			auto follow = std::make_shared<PlayerFollowCamera>(camera);
			follow->SetCameraAngle(atan2f(toBoss.x, toBoss.z), kReturnCameraAngleV);
			camera->ChangeState(follow);
		}
	}
	owner->ChangeState(std::make_shared<EnemyIdle>(owner));
}
