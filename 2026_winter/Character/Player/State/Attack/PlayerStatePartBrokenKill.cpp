#include "PlayerStatePartBrokenKill.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Enemy/State/Hit/EnemyPartBrokenKilled.h"
#include "Main/System.h"
#include "Sound/SoundManager.h"
#include "../Camera/CameraManager.h"
#include "Math/Easing.h"
#include "Render/BloodDecalManager.h"
#include "Battle/BattleManager.h"
#include "Battle/ResultRecorder.h"
#include <algorithm>
#include <iterator>

namespace
{
	//スタート時にたどり着く敵までの距離
	constexpr float kStartDistance = 50.0f;
	//最初のStartのフレーム
	constexpr float kStartMaxTimer = 20.0f;
	//実行中の動く速度
	constexpr float kExecuteSpeed = 8.0f;
	//実行中のフレーム
	constexpr float kExecuteTimer = 25.0f;

	//確殺のパターン分岐の条件の敵とプレイヤーの距離
	constexpr float kPatternSelectDistance = 180.0f;



	//const std::string kAttackStartName = "root|Combo_Attack_01_01";
	const std::string kAttackStartName = "Combo_Attack_01_01";
	const float kAttackAnimEndFrame = 23.07f;//アニメーション倍率をかける

	//ShortのStart中のタイムスケールイージング(min->max->min)
	constexpr float kTimeScaleMin = 0.3f;
	constexpr float kTimeScaleMax = 0.9f;
	constexpr float kTimeScalePeakRate = 0.5f;//Startのアニメ進行度のどこで最大になるか(0~1)
	constexpr float kTimeScalePower = 2.0f;

	//ShortのExecute中のタイムスケールイージング(1.0->kExecuteTimeScaleEnd)
	constexpr float kShortHeadBrokenAnimFrame = 37.0f;//頭が取れるアニメフレーム(Assasin04)
	constexpr float kExecuteTimeScaleEnd = 0.4f;
	constexpr float kExecuteTimeScalePower = 2.0f;

	//Long----
	// 最初はイースインアウト
	//めっっちゃすすむフレーム21.68
	//そのあとピタッととまる　39
	constexpr float kStartMoveFrame = 21.68f;
	constexpr float kEndMoveFrame = 39.0f;
	//実行中の動く速度(Long)
	constexpr float kLongExecuteSpeed = 20.0f;

	//音を鳴らすタイミング(何番目のアニメの何フレームか)
	//Short: 0=Combo_Attack_01_01 1=Assasin04(StabChest)、Long: 0=Assasin01(RunSlashFinisher)
	struct PartBrokenSe
	{
		CharacterBase::PartBrokenPattern pattern;
		int animStep;
		float animFrame;
		const char* name;
	};
	const PartBrokenSe kSeList[] = {
		{ CharacterBase::PartBrokenPattern::Short, 0, 5.0f, "PartBrokenReady" },//踏み込んで斬る振りの始まり(刀の先が速くなる6〜10F)
		{ CharacterBase::PartBrokenPattern::Short, 1, 21.0f, "PartBrokenStab" },//突き刺す(刀が前に出きるのが22F、止まるのが25F)
		{ CharacterBase::PartBrokenPattern::Short, 1, kShortHeadBrokenAnimFrame, "PartBrokenHead" },//首が飛ぶ
		{ CharacterBase::PartBrokenPattern::Long, 0, 9.0f, "PartBrokenReady" },//刀を下ろして構える(9〜12F)
		{ CharacterBase::PartBrokenPattern::Long, 0, 22.0f, "PartBrokenDash" },//一閃(刀の先が一番速いのが23F)
		{ CharacterBase::PartBrokenPattern::Long, 0, kEndMoveFrame, "PartBrokenHead" },//首が飛ぶ
		{ CharacterBase::PartBrokenPattern::Long, 0, 82.0f, "PartBrokenEndSwing" },//血振り(64〜76F)の後の振り直し(82〜93F、刀の先が一番速いのが87〜88F。音の一番強い所は頭から約0.1秒)
	};
	constexpr int kSeNum = static_cast<int>(std::size(kSeList));

}

PlayerStatePartBrokenKill::PlayerStatePartBrokenKill(std::weak_ptr<Player> player):PlayerState(player)
{
	//playerが既に破棄されていたら早期リターンする
	if (m_owner.expired())return;
}

PlayerStatePartBrokenKill::~PlayerStatePartBrokenKill()
{
}

void PlayerStatePartBrokenKill::Enter()
{
	auto player = m_owner.lock();
	if (!player) return;
	System::GetInstance().GetSoundManager().PlaySE("ExecutePress");//Yを押した瞬間
	//落下禁止を有効化
	player->SetPreventFall(true);

	auto partBrokenTarget = player->GetPartBrokenTarget();
	if (!partBrokenTarget)return;
	if (auto recorder = System::GetInstance().GetBattleMgr()->GetResultRecorder().lock()) recorder->AddTechnique(ResultData::Technique::PartBrokenKill);


	//パターン分岐//もっと細かく分けてもいい
	SelectedPattern();
	m_animStep = 0;
	m_isSePlayed.assign(kSeNum, false);

	//確殺対象を固定する
	player->SetIsPartBrokenKilling(true);

	//キャラ同士の押し戻しを有効化
	player->SetIsGhost(true);

	//敵のほうを向く
	Vector3 toEnemy = partBrokenTarget->GetRigidBody().GetPos() - player->GetRigidBody().GetPos();
	toEnemy.y = 0.0f;
	player->m_targetVec = toEnemy.Normalize();


	//暗殺名前一覧
	//	Execute01->Execute01Victim     移動させないとださい　△
	//	Execute02->Execute02Victim　　まあまあ　　　採用
	//	Execute03->Execute03Victim   一瞬
	//	Execute04->FootPlantVictim   一瞬そこそこ　　いいけどかぶってる感あるから　一旦見送り
	//	Assasin01->RunSlashFinisher　ちょっと地味　移動ぎり感すごい   確殺採用
	//	Assasin02->fromAvobeForwardVictim 地上からなら微妙
	//	Assasin03->StabBehindVictim　まあまあ　でも終わりポーズがださい
	//	Assasin04->StabChestVictim   わりかし  確殺採用

	switch (m_pattern)
	{
	case CharacterBase::PartBrokenPattern::Short:
	{
		//player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, player->GetAnimName("Assasin04"), false, 1.0f);
		player->m_anim.Init(player->m_modelHandle, kAttackStartName.c_str(), false, 0.7f);
		//スタートする
		m_state = PartBrokenKill::Start;

		//敵のステートを変える
		partBrokenTarget->OnPartBrokenKilled(CharacterBase::PartBrokenPattern::Short);

		//カメラを切り替える
		auto cameraManager = player->m_cameraManager.lock();
		if (!cameraManager)return;
		cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::PartBrokenShortCameraStart);

		//System::GetInstance().SetTimeScale(0.7f);
	}
		break;
	case CharacterBase::PartBrokenPattern::Long:
	{
		player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, player->GetAnimName("Assasin01"), false, 1.0f);
		//スタートする
		m_state = PartBrokenKill::Start;

		//敵のステートを変える
		partBrokenTarget->OnPartBrokenKilled(CharacterBase::PartBrokenPattern::Long);

		//カメラを切り替える
		auto cameraManager = player->m_cameraManager.lock();
		if (!cameraManager)return;
		cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::PartBrokenLongCameraStart);
		//System::GetInstance().SetTimeScale(0.7f);
	}
		break;
	}

	
}

void PlayerStatePartBrokenKill::Update()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto partBrokenTarget = player->GetPartBrokenTarget();
	if (!partBrokenTarget)return;
	auto cameraManager = player->m_cameraManager.lock();
	if (!cameraManager)return;

	switch (m_pattern)
	{
	case CharacterBase::PartBrokenPattern::Short:
		ShortPatternUpdate();
		break;
	case CharacterBase::PartBrokenPattern::Long:
		LongPatternUpdate();
		break;
	}

	player->m_anim.Update();
	UpdateSe();
}

void PlayerStatePartBrokenKill::UpdateSe()
{
	auto player = m_owner.lock();
	if (!player) return;

	const float frame = player->m_anim.GetNowAnimFrame();
	for (int i = 0; i < kSeNum; ++i)
	{
		const auto& se = kSeList[i];
		if (m_isSePlayed[i]) continue;
		if (se.pattern != m_pattern || se.animStep != m_animStep) continue;
		if (frame < se.animFrame) continue;

		System::GetInstance().GetSoundManager().PlaySE(se.name);
		m_isSePlayed[i] = true;
	}
}

void PlayerStatePartBrokenKill::Exit()
{
	auto player = m_owner.lock();
	if (!player) return;
	//落下禁止を無効化
	player->SetPreventFall(false);

	//キャラ同士の押し戻しを有効化
	player->SetIsGhost(false);

	//確殺対象の固定を解除する
	player->SetIsPartBrokenKilling(false);
	//ターゲットをリセット
	player->ClearPartBrokenTarget();

	//タイムスケールを戻し忘れないようにする
	System::GetInstance().SetTimeScale(1.0f);
}

void PlayerStatePartBrokenKill::DebugDraw()
{
	auto player = m_owner.lock();
	if (!player) return;

}

void PlayerStatePartBrokenKill::SelectedPattern()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto partBrokenTarget = player->GetPartBrokenTarget();
	if (!partBrokenTarget)return;

	float distance = (player->GetRigidBody().GetPos() - partBrokenTarget->GetRigidBody().GetPos()).Magnitude();

	if (distance < kPatternSelectDistance)
	{
		//近距離
		m_pattern = CharacterBase::PartBrokenPattern::Short;
	}
	else
	{
		//遠距離
		m_pattern = CharacterBase::PartBrokenPattern::Long;
	}

}

void PlayerStatePartBrokenKill::ShortPatternUpdate()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto partBrokenTarget = player->GetPartBrokenTarget();
	if (!partBrokenTarget)return;
	auto cameraManager = player->m_cameraManager.lock();
	if (!cameraManager)return;

	Vector3 playerPos = player->GetRigidBody().GetPos();
	Vector3 enemyPos = partBrokenTarget->GetRigidBody().GetPos();

	Vector3 toPlayer = playerPos - enemyPos;
	toPlayer = toPlayer.Normalize();
	toPlayer.y = 0;

	switch (m_state)
	{
	case PartBrokenKill::Start:
	{
		//敵のそばまでlerpで近寄る
		Vector3 targetPos = enemyPos + toPlayer * kStartDistance;

		m_startTimer += 1.0f * System::GetInstance().GetTimeScale();
		float t = m_startTimer / kStartMaxTimer;

		player->m_rb.m_pos = Vector3::Lerp(playerPos, targetPos, t);
		//if (m_startTimer > kStartMaxTimer)
		//{
		//	m_state = PartBrokenKill::Execute;
		//	player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, player->GetAnimName("Assasin04"), false, 1.0f);

		//	//cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::AssasinCamera);
		//	//System::GetInstance().SetTimeScale(0.7f);
		//}
		//Startのアニメの進行度(0~1)でタイムスケールをイージングする 0.3->0.9->0.3
		{
			float p = std::clamp(player->m_anim.GetNowAnimFrame() / kAttackAnimEndFrame, 0.0f, 1.0f);
			float scale;
			if (p < kTimeScalePeakRate)
			{
				float e = Easing::Apply(EasingMode::EaseOut, p / kTimeScalePeakRate, kTimeScalePower);
				scale = kTimeScaleMin + (kTimeScaleMax - kTimeScaleMin) * e;
			}
			else
			{
				float e = Easing::Apply(EasingMode::EaseIn, (p - kTimeScalePeakRate) / (1.0f - kTimeScalePeakRate), kTimeScalePower);
				scale = kTimeScaleMax + (kTimeScaleMin - kTimeScaleMax) * e;
			}
			System::GetInstance().SetTimeScale(scale);
		}

		if (player->m_anim.GetNowAnimFrame() >= kAttackAnimEndFrame)
		{
			m_state = PartBrokenKill::Execute;
			player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, player->GetAnimName("Assasin04"), false, 1.0f);
			m_animStep = 1;
			System::GetInstance().SetTimeScale(1.0f);
			cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::PartBrokenShortCamera);
		}

	}
	break;
	case PartBrokenKill::Execute:
		//実行中
		//ちょこっとだけ動かす
		//player->m_rb.m_vel = toPlayer * -1 * kExecuteSpeed;
		m_excuteTimer += 1.0f * System::GetInstance().GetTimeScale();
		{
			//頭が取れるフレームまでのアニメ進行度(0~1)でタイムスケールをイージングする 1.0->0.4
			float p = std::clamp(player->m_anim.GetNowAnimFrame() / kShortHeadBrokenAnimFrame, 0.0f, 1.0f);
			float e = Easing::Apply(EasingMode::EaseIn, p, kExecuteTimeScalePower);
			System::GetInstance().SetTimeScale(1.0f + (kExecuteTimeScaleEnd - 1.0f) * e);
		}
		if (player->m_anim.GetNowAnimFrame() >= kShortHeadBrokenAnimFrame)
		{
			partBrokenTarget->PlayFloorBlood(BloodAmount::Large);
			System::GetInstance().GetBattleMgr()->RequestScreenBlood();
			System::GetInstance().GetSoundManager().PlayExecuteVoice();
			m_state = PartBrokenKill::End;
			System::GetInstance().SetTimeScale(1.0f);
			cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::PartBrokenShortCameraEnd);
		}

		break;
	case PartBrokenKill::End:
		break;
	}


	if (player->m_anim.GetAnimEndFlag())
	{
		player->ChangeState(std::make_shared<PlayerStateIdle>(m_owner));//Idle状態に遷移する
		return;
	}
}

void PlayerStatePartBrokenKill::LongPatternUpdate()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto partBrokenTarget = player->GetPartBrokenTarget();
	if (!partBrokenTarget)return;
	auto cameraManager = player->m_cameraManager.lock();
	if (!cameraManager)return;

	Vector3 playerPos = player->GetRigidBody().GetPos();
	Vector3 enemyPos = partBrokenTarget->GetRigidBody().GetPos();

	Vector3 toPlayer = playerPos - enemyPos;
	toPlayer = toPlayer.Normalize();
	toPlayer.y = 0;

	switch (m_state)
	{
	case PartBrokenKill::Start:
	{
		//敵のそばまでlerpで近寄る
		Vector3 targetPos = enemyPos + toPlayer * kStartDistance;

		m_startTimer += 1.0f * System::GetInstance().GetTimeScale();
		float t = m_startTimer / kStartMaxTimer;
		t = std::clamp(t, 0.0f, 1.0f);

		player->m_rb.m_pos = Vector3::EaseLerp(playerPos, targetPos, t,EasingMode::EaseInOut,2.0f);

		//if (m_startTimer > kStartMaxTimer)
		//{
		//	m_state = PartBrokenKill::Execute;
		//	player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, player->GetAnimName("Assasin04"), false, 1.0f);

		//	//cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::AssasinCamera);
		//	//System::GetInstance().SetTimeScale(0.7f);
		//}

		if (player->m_anim.GetNowAnimFrame() >= kStartMoveFrame)
		{
			m_state = PartBrokenKill::Execute;
			cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::PartBrokenLongCamera);

		}

	}
	break;
	case PartBrokenKill::Execute:
		//実行中
		//急スピード
		player->m_rb.m_vel = player->m_targetVec * kLongExecuteSpeed;
		m_excuteTimer += 1.0f * System::GetInstance().GetTimeScale();
		if (player->m_anim.GetNowAnimFrame() >= kEndMoveFrame)
		{
			partBrokenTarget->PlayFloorBlood(BloodAmount::Large);
			System::GetInstance().GetBattleMgr()->RequestScreenBlood();
			System::GetInstance().GetSoundManager().PlayExecuteVoice();
			m_state = PartBrokenKill::End;
			//System::GetInstance().SetTimeScale(1.0f);
			//cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::PlayerCaemra);
		}

		break;
	case PartBrokenKill::End:
		break;
	}


	if (player->m_anim.GetAnimEndFlag())
	{
		player->ChangeState(std::make_shared<PlayerStateIdle>(m_owner));//Idle状態に遷移する
		return;
	}

}
