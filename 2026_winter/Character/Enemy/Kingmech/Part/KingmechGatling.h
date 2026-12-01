#pragma once
#include "DxLib.h"
#include "Math/Vector3.h"
#include <memory>

class BossEnemyKingmech;

//Kingmechの右腕のガトリング(ボスの部品)//腕に付いている・補給で落ちてくる
//切り落とされた後はプレイヤーの KingmechGatlingWeapon が動かす
class KingmechGatling
{
public:
	enum class Phase
	{
		Attached,//ボスの腕に付いている(ボスのメッシュを描く)
		Gone,//切り落とされた・爆発して無くなった
		Supply,//補給で上から落ちてくる
	};

public:
	KingmechGatling(std::weak_ptr<BossEnemyKingmech> owner);
	virtual ~KingmechGatling();

	void Update();
	void Draw();
	void Draw(const MATRIX& extra);//extraを掛けて描く

	MATRIX CalcArmMatrix()const;//腕に付いているガトリングの今の行列
	void Detach();//腕から外す//Attachedのときだけ
	void StartSupply();//補給を始める//Goneのときだけ
	void DebugRemove();//デバッグ用//付いていたら外す

	//トドメのムービー
	void ResetForFinisher();//どの状態でも無くなった状態にする
	void Vanish();

	Phase GetPhase()const { return m_phase; }

private:
	void UpdateSupply();
	void FinishSupply();
	MATRIX CalcSupplyMatrix()const;//落ちてくる途中の行列

private:
	std::weak_ptr<BossEnemyKingmech> m_owner;//持ち主のボス
	int m_modelHandle = -1;//ガトリングのモデル(複製)//補給で落ちてくるときに描く
	int m_bossMeshIndex = -1;//ボスのモデルのガトリングのメッシュ
	int m_bossArmFrame = -1;//ガトリングが付いているボスの骨(lowerarm_r)

	Phase m_phase = Phase::Attached;
	float m_frame = 0.0f;//今のフェーズの経過時間
};
