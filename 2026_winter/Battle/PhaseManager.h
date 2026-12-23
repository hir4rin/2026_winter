#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "Stage/Phase/EnemySpawnData.h"
#include "Stage/Phase/PhaseFlowData.h"
#include "Stage/Phase/PhaseAreaData.h"

class EnemyManager;
class EnemyBase;
class Player;

//フェーズ進行の管理
class PhaseManager
{
public:
	PhaseManager() = default;
	~PhaseManager() = default;


	//最初のフェーズを始める//DataManagerで読み込んだ後に呼ぶ
	//startPhaseが1以上なら、そのフェーズから始める(リスポーン用。フェーズの頭のイベントは起こさない)
	void Init(std::weak_ptr<EnemyManager> enemyManager, std::weak_ptr<Player> player, int startPhase = 0, int killCount = 0);

	void Update();

	int GetCurrentPhase()const { return m_currentPhase; }//0:未開始 -1:終了
	int GetPhaseKillCount()const;//このフェーズの撃破数
	int GetKillCountAtPhaseStart(int phase)const;//そのフェーズが始まったときの撃破数(まだなら-1)

	void DebugDraw()const;

	//デバッグ用//ボスの一つ手前のフェーズにして、敵を消し、プレイヤーをボスのエリアの手前に移す
	//ボスのフェーズ中なら次のフェーズへ飛ぶ
	void DebugSkipToBossPrevPhase();
	//デバッグ用//最後のフェーズ(終わりへ進む行の from)へ飛ぶ//ボスのいないステージ用
	void DebugSkipToLastPhase();
	//デバッグ用//フェーズを終わったことにする(敵を出さない・リザルトの合図も出さない)
	void DebugFinish() { m_currentPhase = -1; }

	bool IsTutorialReady()const;//待ち終わったチュートリアルがあるか
	std::string TakeTutorial();//idを受け取って頼みを消す
	bool IsTutorialLocked(const std::string& id)const;//そのチュートリアルをまだ開いていないか(遷移表に無ければfalse)

	bool TakeEndingRequest();//エンディングを始める合図(受け取ったら消える)

	//エリア(エディタ用)-----------------------------------------------------
	const std::vector<PhaseArea>& GetAreas()const { return m_areas; }
	void SetAreas(const std::vector<PhaseArea>& areas);//名前→番号も引き直す
	bool IsPlayerInArea(int index)const;
	std::vector<std::string> GetMissingAreaNames()const;//遷移表にあってエリアに無い名前
	void DrawAreas(int selectedIndex = -1)const;//箱の線枠(選択中は白)
	//-----------------------------------------------------------------------

private:
	//EnterAreaの行のエリア名を番号に直す(無ければ-1)
	void ResolveAreaIndex();

	//途中のフェーズから始める(リスポーン用)
	void StartFromPhase(int phase, int killCount);
	//ボス戦の視野角・攻撃の上昇
	void ApplyBossSettings(float fovBlendFrame);
	//ボスの登場演出を始める(無ければfalse)
	bool StartBossAppearMovie();
	//演出中ならtrue//終わったらボス戦の設定を入れる
	bool UpdateBossAppearMovie();

	//次のフェーズ
	void ChangePhase(int next, PhaseEvent event,const std::string& eventParam = "",int eventDelay = 0);

	//条件が満たされたかどうか
	bool IsConditionFulfilled(const PhaseTransition& trans)const;

	//posがエリアの箱の中にあるか
	bool IsInArea(const PhaseArea& area, const Vector3& pos)const;

private:
	std::weak_ptr<EnemyManager> m_enemyManager;
	std::weak_ptr<Player> m_player;//EnterAreaの判定用

	std::vector<PhaseTransition> m_transitions;//遷移表
	std::vector<PhaseArea> m_areas;//EnterArea用のエリア
	int m_currentPhase = 0;
	int m_phaseFrame = 0;//経過フレーム
	int m_killCountAtPhaseStart = 0;//フェーズ開始時の撃破数
	std::map<int, int> m_phaseStartKills;//フェーズ→始まったときの撃破数

	std::string m_tutorialId;//開くチュートリアル(空なら無し)
	int m_tutorialDelay = 0;//フェーズが始まってから開くまでのフレーム

	bool m_isEndingRequested = false;

	std::weak_ptr<EnemyBase> m_appearBoss;//登場演出中のボス
	bool m_isBossAppearMovie = false;
};
