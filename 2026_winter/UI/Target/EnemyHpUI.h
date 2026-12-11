#pragma once
#include <memory>
#include <vector>
#include "UI/UIBase.h"

class EnemyManager;
class EnemyBase;

//雑魚の敵の頭の上のHPバー(当ててから出す。倒したら斬って消す)
class EnemyHpUI : public UIBase
{
public:
	EnemyHpUI(std::weak_ptr<EnemyManager> enemyManager);
	~EnemyHpUI() override;

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	struct Entry
	{
		std::weak_ptr<EnemyBase> enemy;
		float hpRate = 1.0f;
		float whiteRate = 1.0f;//遅れて減る所
		int whiteWait = 0;
		int hitAge = 999;//最後に当たってから
		bool isShown = false;//一度でも当たった
		float alpha = 0.0f;
		int deadFrame = -1;//撃破してから(-1なら生きている)
		bool isRemove = false;
		bool hasPos = false;
		float x = 0.0f;//頭の上の点(実解像度)
		float y = 0.0f;
	};

	bool IsHideScene() const;
	Entry* FindEntry(const std::shared_ptr<EnemyBase>& enemy);
	void UpdateEntry(Entry& entry);
	//頭の上の点を画面の座標にする(写らなければfalse)
	bool CalcScreenPos(const std::shared_ptr<EnemyBase>& enemy, float& x, float& y) const;

	//バーを描く(x,yは帯の左上)
	void DrawBar(const Entry& entry, float x, float y, float alpha) const;
	void DrawFlash(float x, float y, float alpha) const;
	void DrawBreak(const Entry& entry) const;
	void DrawSlash(float x, float y, int t) const;
	void DrawSparks(float x, float y, int t) const;

	static float Rand01(int seed);

	std::weak_ptr<EnemyManager> m_enemyManager;
	std::vector<Entry> m_entries;
	int m_frame = 0;

	int m_frameHandle = -1;
	int m_fillHandle = -1;
	int m_gemHandle = -1;
};
