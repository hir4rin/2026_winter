#pragma once
#include <memory>
#include "Collision/Collider.h"
#include "Character/CharacterBase.h"

class Player;
class Vector3;

class PlayerState abstract
{
public:
	PlayerState(std::weak_ptr<Player> owner);
	virtual ~PlayerState() = default;

	virtual void Enter() = 0;//状態に入るときの処理
	
	virtual void Update() = 0;//状態の更新処理

	virtual void Exit() = 0;//状態から出るときの処理

	virtual void DebugDraw() {};//デバッグ描画//必要な状態でオーバーライドする

	//ジャスト回避判定に敵の攻撃が当たった時の処理//回避状態でオーバーライドする
	virtual void OnJustDodge(Collider& other, const CharacterBase::AttackData& data) {};
	//無敵かどうか//trueの間はダメージを受けない//必要な状態でオーバーライドする
	virtual bool IsInvincible()const { return false; }

	//壁判定のレイ(kWallCheckDistance)のデバッグ描画//当たっていたら緑、当たっていなかったら赤
	void DebugDrawWallCheck();

	//攻撃のフレーム数を取得(スキル攻撃用
	virtual float GetAttackFrame(float animFrame)const { return animFrame; }
	virtual float GetAttackEndFrame(float animEnd)const { return animEnd; }

	virtual float GetAttackEndFrame() { return 1.0f; }

protected:

	//状態を持つプレイヤーへの弱い参照
	//状態からプレイヤーの情報にアクセスするためのもの
	//循環参照を避けるために弱い参照を使う
	std::weak_ptr<Player> m_owner;

	//カメラと入力方向からPlayerの移動方向を決める
	void HandlerInput();
	//XZ平面の速度制限
	void ClampSpeed();
	//歩く・走るときの速度(m_rb.m_moveVel)を、なりたい速度(targetVel)へ1フレームにaccelだけ近づけて、m_rb.m_velに入れる
	//入力がないときはtargetVelを0にすると減速する
	void UpdateMoveVel(const Vector3& targetVel, float accel);

	//壁と当たったかどうかの判定
	//isOppositeOnly: 蹴った壁の向かいの壁だけを見る(壁キック中に奥の壁を拾わないように)
	bool CheckWall(bool isOppositeOnly = false);
	//次のフレームで壁と当たるかどうかの判定
	bool CheckNextFrameWall();
	//プレイヤーが指定したゾーン(WallKickZone/WallRunZone)の中にいるか
	bool IsInWallZone(Collider::ColRole zoneRole);

	//壁判定のレイの本数(正面・左・右)
	static constexpr int kWallRayNum = 3;
	//壁判定のレイの始点と終点を求める//CheckWallとデバッグ描画で同じものを使う
	//index 0:正面 1:左 2:右
	bool GetWallCheckRay(int index, Vector3& rayStart, Vector3& rayEnd);

};

