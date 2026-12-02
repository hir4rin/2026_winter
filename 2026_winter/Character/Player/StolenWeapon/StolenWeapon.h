#pragma once
#include <string>
#include "Camera/CameraManager.h"

struct UseWeaponProfile
{
	int comboIndex = -1;//アニメを ComboChain のこの行から取る(-1なら animName)
	std::string animName;//プレイヤーのアニメCSVの key(comboIndex が -1 のとき)
	float blendFrame = -1.0f;//animName のときのブレンド(-1なら標準)
	float animSpeed = 1.0f;
	float startFrame = 0.0f;//アニメを始めるフレーム(RPG7 は 4F から)
	float useFrame = 0.0f;//Use() を呼ぶフレーム
	float endFrame = 0.0f;//このフレームで Fall へ(使い終わってから落ちるまで)
	int afterKillFrame = -1;//血殺が始まってから落ちるまで(実フレーム)//-1なら endFrame で落ちる
	CameraManager::CameraStateName camera;//このステートの間のカメラ
};

class EnemyBase;
class EnemyManager;
class Player;

//敵から奪った武器//プレイヤーが持ち、終わったら手放す
class StolenWeapon
{
public:
	enum class Phase
	{
		Detach,//敵の手から外れた瞬間
		ToHand,//回りながら左手へ
		Held,//持っている
		Used,//投げた・撃った後(飛んでいる・当たる)
		Finished,//終わり//プレイヤーが手放す
	};

	StolenWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player);
	virtual ~StolenWeapon();

	//プレイヤーが受け取るときに呼ぶ(作るのは敵で、敵は EnemyManager を持っていないため)
	void Init(std::weak_ptr<EnemyManager> enemyManager) { m_enemyManager = enemyManager; }

	void Update();//Phase で分ける//派生は下の Update〜 を上書き
	virtual void Draw() = 0;

	void Use();//投げる・撃つ//Held / ToHand のときだけ
	virtual void ReturnToOwner();//使う前に終わったとき//敵に返す//ボスのガトリングは投げる
	bool IsFinished()const { return m_phase == Phase::Finished; }
	std::shared_ptr<EnemyBase> GetOwner()const { return m_owner.lock(); }//奪われた敵
	virtual const UseWeaponProfile& GetUseProfile()const = 0;

protected:
	virtual void UpdateToHand();//TODO: 基底で書く(どの武器も同じ「跳ね上がって左手へ」)
	virtual void UpdateHeld() {}
	virtual void OnUse() = 0;//投げる・撃つの中身
	virtual void UpdateUsed() = 0;//飛んでいる間

	virtual void UpdateDetach();//跳ね上がり//Detachの間

	void UpdateSpin(float speed);//回す角度を進める(1Fのラジアン)
	//center を中心に axis で回す → baseRot → m_pos//軸・中心はモデルの空間
	MATRIX CalcSpinMatrix(const MATRIX& baseRot, const VECTOR& axis, const VECTOR& center)const;

	Vector3 GetHandPos()const;//プレイヤーの左手の位置
	Vector3 GetPlayerFramePos(const char* name)const;//プレイヤーの骨の位置

	//モデルの(軸, 上)をワールドの(dir, up)に合わせた行列//剣とRPG7で使う
	MATRIX AxisMatrix(const VECTOR& localAxis, const VECTOR& localUp, const Vector3& pos, const Vector3& dir, const Vector3& up, float scale)const;
	Vector3 SafeNorm(const Vector3& v, const Vector3& def)const;//長さ0なら def


	void ChangePhase(Phase next);//状態を変えて経過を0に戻す

	std::weak_ptr<EnemyBase> m_owner;//奪われた敵
	std::weak_ptr<Player> m_player;
	std::weak_ptr<EnemyManager> m_enemyManager;//まわりの敵を探す(RPG7)
	Phase m_phase = Phase::Detach;
	float m_frame = 0.0f;//今の Phase の経過(タイムスケールを掛けて進める)
	Vector3 m_pos;
	Vector3 m_vel;//跳ね上がりの速度
	Vector3 m_detachPos;//跳ね上がっている本体の位置(ToHandの間も動く)
	float m_spinAngle = 0.0f;//UpdateSpin で回した角度
	int m_modelHandle = -1;
};
