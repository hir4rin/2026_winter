#pragma once
#include <memory>
#include <vector>
#include <deque>
#include "Stage/Phase/EnemySpawnData.h"

class EnemyBase;
class Player;
class EnemyBazookaMissile;
class EnemyBullet;

class EnemyManager
{
public:
	EnemyManager();
	virtual ~EnemyManager();

	void AddEnemy(std::shared_ptr<EnemyBase> enemy);//初期化済みの敵を登録する//テストで使う用
	void Update();
	void Draw();
	void DrawShots();//照準線と弾//深度を書かないので、プレイヤーの後に呼ぶ
	//デバッグ描画//文字を出すので、3D・UIを描き終わった後に呼ぶこと//F3で表示を切り替える
	void DebugDraw();
	//デバッグ用のImGuiウィンドウ(HasDebugWindowがtrueの敵だけ)//F2で表示/非表示
	void DrawDebugWindows();


	void SetPlayer(std::weak_ptr<Player> player) { m_player = player; }

	const std::vector<std::shared_ptr<EnemyBase>>& GetEnemies()const { return m_enemies; }

	//フェーズ-----------------------------------------------------------------
	void SetSpawnData(const std::vector<EnemySpawnData>& spawnData) { m_spawnData = spawnData; }
	void StartPhase(int phase);//そのフェーズの敵を出す
	bool IsPhaseEnemiesAllDead()const;
	int GetTotalKillCount()const { return m_totalKillCount; }
	void SetTotalKillCount(int count) { m_totalKillCount = count; }//リスポーン用
	//Group内の敵がすべて死んだかどうか
	bool IsGroupAllDead(const std::string& groupId)const;
	void DebugClearEnemies();//デバッグ用//敵と死体を全部消す
	//配置データ1つ分の敵を出す(トレーニング用。フェーズの全滅判定には入れない)
	std::shared_ptr<EnemyBase> SpawnFromData(const EnemySpawnData& data);
private:
	void SpawnEnemy();
	void UpdateCorpses();//死体の数が上限を超えたら、古い順に消す
	void UpdateMissiles();//敵が撃った弾を受け取って動かし、終わったものを消す
	void UpdateBullets();//銃の弾//やることはミサイルと同じ

	std::shared_ptr<EnemyBase> CreateEnemy(const EnemySpawnData& data);//配置データ1つ分の敵を作る

	//グループ-----------------------------------------------------------------
	void UpdateGroupAlert();//同じグループの誰かがプレイヤーを見つけていたら、全員に気づかせる
	
private:
	static constexpr size_t kMaxCorpseNum = 3;//残しておく死体の最大数

	std::vector<std::shared_ptr<EnemyBase>> m_enemies;
	std::deque<std::shared_ptr<EnemyBase>> m_corpses;//死体を死んだ順に並べたもの
	std::vector<std::shared_ptr<EnemyBazookaMissile>> m_missiles;//敵が撃った弾//撃った敵が倒されても飛び続ける
	std::vector<std::shared_ptr<EnemyBullet>> m_bullets;//銃の弾

	std::weak_ptr<Player> m_player;//プレイヤーの弱参照

	std::vector<EnemySpawnData> m_spawnData;//敵配置のデータ(全フェーズ分)
	std::vector<std::weak_ptr<EnemyBase>> m_phaseEnemies;//今のフェーズで出した敵
	int m_totalKillCount = 0;//倒した数の合計

	bool m_wasFPressed = false;//Fキーの押しっぱなし判定用
	bool m_wasIPressed = false;//Iキーの押しっぱなし判定用
	bool m_isDebugIdle = false;//デバッグ用//trueなら敵をずっとIdleにする
	bool m_wasF3Pressed = false;//F3キーの押しっぱなし判定用
	bool m_isDebugDraw = true;//デバッグ用//trueなら敵のデバッグ表示を出す
};
