#include "PhaseManager.h"
#include "Character/Enemy/EnemyManager.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Player/Player.h"
#include "DataLoader/DataManager.h"
#include "Collision/BoxShape.h"
#include "Battle/BattleManager.h"
#include "Main/System.h"
#include "Camera/CameraManager.h"
#include "DxLib.h"
#include <cassert>
#include <cmath>

namespace
{
	constexpr float kDebugSkipBackDistance = 300.0f;//F4で移すとき、エリアの手前どれだけ離すか
	constexpr float kBossFovOffset = 30.0f;//ボス戦で視野角を広げる角度(度)
	constexpr float kBossFovBlendFrame = 60.0f;//広げるのにかけるフレーム数
	constexpr int kBossBgmFadeFrame = 60;//ステージの曲からボスの曲への切り替え
	constexpr int kStageBgmFadeFrame = 90;//中ボスを倒してステージの曲に戻す
	constexpr float kBossAttackRiseScale = 1.22f;//ボス戦の攻撃の上昇の倍率//高さは2乗で効くので約1.5倍
}

void PhaseManager::Init(std::weak_ptr<EnemyManager> enemyManager, std::weak_ptr<Player> player, int startPhase, int killCount)
{
	m_enemyManager = enemyManager;
	m_player = player;
	m_currentPhase = 0;
	m_phaseStartKills.clear();

	auto& data = DataManager::GetInstance();
	m_transitions = data.GetPhaseFlow();
	m_areas = data.GetPhaseAreas();
	assert(!m_transitions.empty() && "遷移表CSVがありません");

	if (auto enemyMgr = m_enemyManager.lock())
	{
		enemyMgr->SetSpawnData(data.GetEnemySpawnData());
	}

	ResolveAreaIndex();
	assert(GetMissingAreaNames().empty() && "遷移表のエリア名がエリアCSVにありません");

	if (startPhase > 0)
	{
		StartFromPhase(startPhase, killCount);
		return;
	}

	//Startの行から始める
	for (const auto& t : m_transitions)
	{
		if (t.from != 0 || t.condition != PhaseConditionType::Start)continue;
		ChangePhase(t.to, t.event,t.eventParam,t.eventDelay);
		return;
	}
	assert(false && "遷移表にStartの行がありません");
}

void PhaseManager::ResolveAreaIndex()
{
	//EnterAreaの行は、エリア名を番号に直しておく
	for (auto& t : m_transitions)
	{
		if (t.condition != PhaseConditionType::EnterArea)continue;

		t.areaIndex = -1;//引き直しのときに前の番号が残らないように
		for (int i = 0; i < static_cast<int>(m_areas.size()); i++)
		{
			if (m_areas[i].name != t.param)continue;
			//名前が一緒なら
			t.areaIndex = i;
			break;
		}
	}
}

void PhaseManager::Update()
{
	if (m_currentPhase <= 0)return;
	//ボスの登場演出の間は進めない
	if (UpdateBossAppearMovie())return;
	m_phaseFrame++;
	m_gateMovieTimer += System::GetInstance().GetTimeScale();//倒れるアニメと同じ進み方

	//次のフェーズへ進条件を満たしたかを調べ、満たしたら次のを出すようにする

	for (const auto& trans : m_transitions)
	{
		if (trans.from != m_currentPhase)continue;
		//条件が満たされているかチェック
		if (!IsConditionFulfilled(trans))continue;

		ChangePhase(trans.to, trans.event,trans.eventParam,trans.eventDelay);
		return;
	}
}

void PhaseManager::StartFromPhase(int phase, int killCount)
{
	m_currentPhase = phase;
	m_phaseFrame = 0;
	m_killCountAtPhaseStart = killCount;
	m_phaseStartKills[phase] = killCount;

	if (auto enemyMgr = m_enemyManager.lock())
	{
		enemyMgr->SetTotalKillCount(killCount);
		enemyMgr->StartPhase(phase);
	}

	//ボス戦の途中から始めるなら、視野角などはすぐ入れる(チュートリアルなどのイベントは起こさない)
	//フェーズ番号はボス戦以降が小さくならない前提
	for (const auto& t : m_transitions)
	{
		if (t.event != PhaseEvent::BossAppear || t.to <= 0 || t.to > phase)continue;
		ApplyBossSettings(0.0f);
		break;
	}
	//中ボス戦の頭からなら曲だけ
	for (const auto& t : m_transitions)
	{
		if (t.event != PhaseEvent::MidBossAppear || t.to != phase)continue;
		m_isMidBossBattle = true;
		PlayBossBgm(0);
		break;
	}
}

void PhaseManager::ApplyBossSettings(float fovBlendFrame)
{
	auto player = m_player.lock();
	if (!player)return;
	if (auto cameraMgr = player->GetCameraManager().lock())
	{
		cameraMgr->SetFovOffset(kBossFovOffset, fovBlendFrame);
	}
	player->SetAttackRiseScale(kBossAttackRiseScale);
	int bgmFade = 0;
	if (fovBlendFrame > 0.0f)bgmFade = kBossBgmFadeFrame;
	PlayBossBgm(bgmFade);
}

void PhaseManager::PlayBossBgm(int fadeFrame)
{
	const char* name = "Boss";
	if (auto enemyMgr = m_enemyManager.lock())
	{
		for (const auto& enemy : enemyMgr->GetEnemies())
		{
			if (!enemy->IsBoss() || enemy->GetIsLifeZero())continue;
			name = enemy->GetBossBgm();
			break;
		}
	}
	System::GetInstance().GetSoundManager().ChangeBgm(name, fadeFrame);
}

bool PhaseManager::StartBossAppearMovie()
{
	auto enemyMgr = m_enemyManager.lock();
	if (!enemyMgr)return false;
	for (const auto& enemy : enemyMgr->GetEnemies())
	{
		if (!enemy->IsBoss() || enemy->GetIsLifeZero())continue;
		if (!enemy->StartAppearMovie())continue;
		m_appearBoss = enemy;
		m_isBossAppearMovie = true;
		m_isMidBossMovie = false;
		return true;
	}
	return false;
}

bool PhaseManager::StartMidBossMovie()
{
	auto enemyMgr = m_enemyManager.lock();
	if (!enemyMgr)return false;
	for (const auto& enemy : enemyMgr->GetEnemies())
	{
		if (enemy->GetIsLifeZero())continue;
		if (!enemy->StartMidBossMovie())continue;
		m_appearBoss = enemy;
		m_isBossAppearMovie = true;
		m_isMidBossMovie = true;
		m_isMidBossBattle = true;
		return true;
	}
	return false;
}

bool PhaseManager::UpdateBossAppearMovie()
{
	if (!m_isBossAppearMovie)return false;
	auto boss = m_appearBoss.lock();
	if (boss && boss->IsAppearMoviePlaying())return true;

	m_isBossAppearMovie = false;
	if (m_isMidBossMovie)
	{
		m_isMidBossMovieEnd = true;
		PlayBossBgm(kBossBgmFadeFrame);//吠えた所でもう流れている//途中で抜けたとき用
		return false;
	}
	ApplyBossSettings(kBossFovBlendFrame);
	return false;
}

void PhaseManager::ChangePhase(int next, PhaseEvent event, const std::string& eventParam, int eventDelay)
{
	const int prevPhase = m_currentPhase;
	m_currentPhase = next;
	m_phaseFrame = 0;
	m_gateMovieName.clear();//見せる前に次へ進んだら、やめてふつうに開ける
	m_gateMovieTimer = 0.0f;

	//中ボスを倒した
	if (m_isMidBossBattle)
	{
		m_isMidBossBattle = false;
		if (m_stageBgm)System::GetInstance().GetSoundManager().ChangeBgm(m_stageBgm, kStageBgmFadeFrame);
	}

	if (auto enemyMgr = m_enemyManager.lock())
	{
		m_killCountAtPhaseStart = enemyMgr->GetTotalKillCount();
		if (next > 0) m_phaseStartKills[next] = m_killCountAtPhaseStart;
		//-1(終了)なら敵は出さない
		if (next > 0)
		{
			enemyMgr->StartPhase(next);
		}
		else if(next == -1 && event != PhaseEvent::Ending)//エンディングはその後に合図を出す
		{
			//終了の合図だけ出す(遷移はSceneMain)
			System::GetInstance().GetBattleMgr()->SetIsBattleEnd(true);
		}
	}

	//eventの処理
	switch (event)
	{
	case PhaseEvent::BossAppear:
		//登場演出があるボスは、終わってから視野角などを入れる
		if (StartBossAppearMovie())break;
		ApplyBossSettings(kBossFovBlendFrame);
		break;
	case PhaseEvent::MidBossAppear:
		StartMidBossMovie();
		break;
	case PhaseEvent::GameClear:
		//printfDx("GameClear\n");//仮
		break;
	case PhaseEvent::Tutorial:
		m_tutorialId = eventParam;
		m_tutorialDelay = eventDelay;
		break;
	case PhaseEvent::Ending:
		m_isEndingRequested = true;
		break;
	case PhaseEvent::GateOpen:
		m_gateMovieName = eventParam;
		m_gateMovieDelay = eventDelay;
		m_gateMoviePrevPhase = prevPhase;
		break;
	default:
		break;
	}

}

bool PhaseManager::IsConditionFulfilled(const PhaseTransition& trans) const
{
	auto enemyMgr = m_enemyManager.lock();
	if (!enemyMgr)return false;


	//一旦いまはこれだけ
	switch (trans.condition)
	{
	case PhaseConditionType::Start:
		return true;
	case PhaseConditionType::AllDead:
		if (trans.param.empty())return enemyMgr->IsPhaseEnemiesAllDead();
		return enemyMgr->IsGroupAllDead(trans.param);
		break;
	case PhaseConditionType::Timer:
		return m_phaseFrame >= trans.intParam;
	case PhaseConditionType::KillCount:
		return GetPhaseKillCount() >= trans.intParam;
	case PhaseConditionType::EnterArea:
	{
		auto player = m_player.lock();
		if (!player)return false;
		//Releaseではassertが無いので、ここでも弾く
		if (trans.areaIndex < 0 || trans.areaIndex >= static_cast<int>(m_areas.size()))return false;
		//足元で判定する
		return IsInArea(m_areas[trans.areaIndex], player->GetRigidBody().GetPos());
	}

	default:
		return false;
	}


	return false;
}

void PhaseManager::DebugSkipToBossPrevPhase()
{
	//ボスのフェーズへ進む行//遷移表の BossAppear の行
	const PhaseTransition* toBoss = nullptr;
	for (const auto& t : m_transitions)
	{
		if (t.event != PhaseEvent::BossAppear || t.from <= 0)continue;
		toBoss = &t;
		break;
	}
	//ボスがいないステージ(列車など)は、最後のフェーズへ飛ぶ
	if (!toBoss)
	{
		DebugSkipToLastPhase();
		return;
	}

	//ボスのフェーズ中なら次のフェーズへ//プレイヤーはそのまま
	if (m_currentPhase >= toBoss->to)
	{
		for (const auto& t : m_transitions)
		{
			if (t.from != m_currentPhase || t.to <= 0)continue;
			if (auto enemyMgr = m_enemyManager.lock())
			{
				enemyMgr->DebugClearEnemies();
			}
			ChangePhase(t.to, PhaseEvent::None);
			return;
		}
		return;
	}

	//今いる敵を消す
	if (auto enemyMgr = m_enemyManager.lock())
	{
		enemyMgr->DebugClearEnemies();
	}
	ChangePhase(toBoss->from, PhaseEvent::None);

	//エリアの手前(-Z側)に移す//高さは箱の中心にして、床に落とす
	if (toBoss->condition != PhaseConditionType::EnterArea || toBoss->areaIndex < 0)return;
	auto player = m_player.lock();
	if (!player)return;
	const PhaseArea& area = m_areas[toBoss->areaIndex];
	float back = area.halfExtents.z + kDebugSkipBackDistance;
	float rad = area.rotYDeg * DX_PI_F / 180.0f;
	player->SetPos(area.position + Vector3(-sinf(rad) * back, 0.0f, -cosf(rad) * back));
	player->GetRigidBody().ResetVel();
}

void PhaseManager::DebugSkipToLastPhase()
{
	//終わり(-1)へ進む行の from が最後のフェーズ
	const PhaseTransition* toEnd = nullptr;
	for (const auto& t : m_transitions)
	{
		if (t.to != -1 || t.from <= 0)continue;
		toEnd = &t;
		break;
	}
	if (!toEnd)return;
	//もう最後のフェーズなら何もしない
	if (m_currentPhase >= toEnd->from)return;

	//今いる敵を消す//プレイヤーはそのまま
	if (auto enemyMgr = m_enemyManager.lock())
	{
		enemyMgr->DebugClearEnemies();
	}
	ChangePhase(toEnd->from, PhaseEvent::None);
}

bool PhaseManager::IsTutorialReady() const
{
	return !m_tutorialId.empty() && m_phaseFrame >= m_tutorialDelay;
}

std::string PhaseManager::TakeTutorial()
{
	std::string id = m_tutorialId;
	m_tutorialId.clear();//2回開かないように
	m_tutorialDelay = 0;
	return id;
}

bool PhaseManager::IsTutorialLocked(const std::string& id) const
{
	if (m_currentPhase <= 0)return false;//始まっていない・終わった

	for (const auto& t : m_transitions)
	{
		if (t.event != PhaseEvent::Tutorial || t.eventParam != id)continue;
		if (m_currentPhase < t.to)return true;
		//フェーズに入っても、開くまでは待つ
		return m_tutorialId == id;
	}
	return false;
}

bool PhaseManager::TakeEndingRequest()
{
	const bool isRequested = m_isEndingRequested;
	m_isEndingRequested = false;
	return isRequested;
}

bool PhaseManager::TakeMidBossMovieEnd()
{
	const bool isEnd = m_isMidBossMovieEnd;
	m_isMidBossMovieEnd = false;
	return isEnd;
}

bool PhaseManager::IsGateMovieReady() const
{
	return !m_gateMovieName.empty() && m_gateMovieTimer >= static_cast<float>(m_gateMovieDelay);
}

std::string PhaseManager::TakeGateMovie()
{
	std::string name = m_gateMovieName;
	m_gateMovieName.clear();//ここから扉が開き始める
	return name;
}

int PhaseManager::GetGatePhase() const
{
	if (!m_gateMovieName.empty())return m_gateMoviePrevPhase;
	return m_currentPhase;
}

bool PhaseManager::IsInArea(const PhaseArea& area, const Vector3& pos) const
{
	//箱の向きに合わせて、中心から見た位置に直す
	BoxShape box(area.halfExtents, area.rotYDeg * DX_PI_F / 180.0f);
	//playerを回転させることで箱と比較する(回転を影響させなくする
	Vector3 local = box.WorldToLocalDir(pos - area.position);

	return fabsf(local.x) <= area.halfExtents.x &&
		fabsf(local.y) <= area.halfExtents.y &&
		fabsf(local.z) <= area.halfExtents.z;
}

int PhaseManager::GetPhaseKillCount() const
{
	auto enemyMgr = m_enemyManager.lock();
	if (!enemyMgr)return 0;
	//開始時の撃破数を引く
	return enemyMgr->GetTotalKillCount() - m_killCountAtPhaseStart;
}

int PhaseManager::GetKillCountAtPhaseStart(int phase) const
{
	auto it = m_phaseStartKills.find(phase);
	return it != m_phaseStartKills.end() ? it->second : -1;
}

void PhaseManager::DebugDraw() const
{
	DrawFormatString(10, 150, GetColor(0, 255, 0), "Phase:%d Frame:%d Kill:%d",
		m_currentPhase, m_phaseFrame, GetPhaseKillCount());
}

void PhaseManager::SetAreas(const std::vector<PhaseArea>& areas)
{
	m_areas = areas;
	//名前や順番が変わっているかもしれないので引き直す(エディタ中はassertしない)
	ResolveAreaIndex();
}

bool PhaseManager::IsPlayerInArea(int index) const
{
	if (index < 0 || index >= static_cast<int>(m_areas.size()))return false;
	auto player = m_player.lock();
	if (!player)return false;
	return IsInArea(m_areas[index], player->GetRigidBody().GetPos());
}

std::vector<std::string> PhaseManager::GetMissingAreaNames() const
{
	std::vector<std::string> names;
	for (const auto& t : m_transitions)
	{
		if (t.condition != PhaseConditionType::EnterArea)continue;
		if (t.areaIndex < 0)names.push_back(t.param);
	}
	return names;
}

void PhaseManager::DrawAreas(int selectedIndex) const
{
	for (int i = 0; i < static_cast<int>(m_areas.size()); i++)
	{
		const PhaseArea& area = m_areas[i];
		unsigned int color;
		if (i == selectedIndex)
		{
			color = GetColor(255, 255, 255);//選択中は白
		}
		else if (IsPlayerInArea(i))
		{
			color = GetColor(255, 0, 0);//中にいるときは赤
		}
		else
		{
			color = GetColor(255, 255, 0);//黄
		}
		//判定と同じBoxShapeで描く
		BoxShape box(area.halfExtents, area.rotYDeg * DX_PI_F / 180.0f);
		box.DebugDraw(area.position, color);
	}
}
