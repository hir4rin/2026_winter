#pragma once
#include "Collision/Collider.h"
#include "Animation.h"
#include "Character/Player/PlayerEnums.h"
#include <unordered_map>

class HitCol;

class CharacterBase : public Collider
{
public:
	//防御力//やられに移行するかに使うよう
	enum class Armor
	{
		None = -1,
		Low,
		Middle,
		High,
	};
	//攻撃力//やられに移行させるかに使うよう
	enum class AttackDamagePower
	{
		None = -1,
		Low,
		Middle,
		High,
	};

	//部位破壊確殺のパターン//プレイヤーと敵で共通して使う
	enum class PartBrokenPattern
	{
		Short,//近距離
		Long,//遠距離
	};

	//ヒット時のカメラの揺れの強さ
	enum class ShakePower
	{
		Low,
		High,
	};

	//攻撃パラメーター
	struct AttackData
	{
		float attackPower;//攻撃力
		float brokenRate;//部位破壊率(%)//0〜100
		Vector3 knockBackPower;//攻撃が当たったときの吹き飛ばしの力//YがY方向の吹き飛ばしの力、Xが水平面での吹き飛ばしの力
		float knockBackFrame;//攻撃が当たった時の吹き飛ばす時間の割合
		float hitStopTime;//攻撃が当たったときのヒットストップの時間
		float hitStopFrame = 0.0f;//ヒットストップの長さ(フレーム)
		float ownHitStop = 0.0f;//攻撃した側のヒットストップ
		float ownHitStopFrame = 0.0f;//攻撃した側のヒットストップの長さ(フレーム)
		bool allTimeScaleFlag = false;//trueなら個々ではなく全体のタイムスケールでヒットストップ
		float kAttackColOffset;//攻撃判定を前に出す距離
		bool isKirimomi;//吹っ飛ぶかどうか
		AttackType attackType = AttackType::None;//弱攻撃か強攻撃か//プレイヤーの通常攻撃以外はNone
		bool isLastHit = false;//最後の区間か
		bool isKessatsu = false;//血殺の一撃か//当たったら死ぬ
		int comboIndex = -1;//コンボの段数
		bool isCameraShake = false;//当たったときにカメラを揺らすか
		ShakePower shakePower = ShakePower::Low;//揺れの強さ
		bool isStolenWeapon = false;//奪った武器の攻撃//当たった敵は OnStolenWeaponHit
	};

	//被ダメ情報
	struct HitInfo
	{
		Vector3 knockBackVel;
		float knockBackPowerXZ = 0.0f;//水平方向の吹き飛ばしの強さ(負ならプレイヤー側へ引き寄せる)
		float duration = 0.0f;
		bool isKirimomi = false;
	};


public:
    CharacterBase();
    virtual ~CharacterBase();
    //キャラクターの更新処理
    virtual void Update() = 0;
    //キャラクターの描画処理
	virtual void Draw() = 0;

	/// <summary>
	/// やられ判定の生成を行う
	/// </summary>
	/// <param name="owner"></param>
	void InitHitCol(std::weak_ptr<CharacterBase> owner);//やられ判定の初期化//継承先で呼ぶ

	Vector3 GetTargetVec() const { return m_targetVec; }

	int GetModelHandle() const { return m_modelHandle; }
	Animation& GetAnimation() { return m_anim; }//アニメーションの取得
	Vector3 GetForward() const { return forward; }//カメラの前方向のベクトルを返す
	//const AttackData& GetAttackData() { return m_attackData; }//攻撃データの取得
	virtual void OnDamage(Collider& other, AttackData& data) = 0;//ダメージを受けた時の処理

	bool GetIsDead()const { return m_isDead; }//死んでいるかどうかのフラグを返す
	std::shared_ptr<HitCol> GetHitCol() { return m_hitCol; }//やられ判定の取得

	//向き(Y軸回転)を直接セットする//演出などで座標と一緒に向きも固定したいときに使う
	void SetRotY(float angleY) { m_rotAngleY = angleY; }
	//モデルの傾き(前後軸まわり)の目標をセットする//壁走りなどで使う//見た目だけでカプセルは傾かない
	void SetTargetTilt(float angle) { m_targetTiltAngle = angle; }

	int GetHp()const { return m_hp; }//体力の取得

	int GetWaistFrame()const { return m_waistFrame; }//腰のボーンのフレーム番号を返す
	Vector3 GetWaistPos()const;//腰のボーンのワールド座標を返す(ボーンが無ければキャラの座標)

	void OnTriggerEnter(Collider& other)override;
	void OnTriggerExit(Collider& other)override;

protected:
	void UpdateAngleAndPos();//回転角度と座標の更新//
	void ApplyPos()override;

	/// <summary>
	/// 頭をtargetPosの方に向ける//アニメーションの姿勢に回転を足すので、アニメーションの更新の後に呼ぶ
	/// </summary>
	/// <param name="headFrame">回す頭のボーンのフレーム番号</param>
	/// <param name="isLook">falseなら正面に戻す</param>
	/// <param name="targetPos">見る座標</param>
	void UpdateHeadLook(int headFrame, bool isLook, const Vector3& targetPos);

	int m_modelHandle = -1;//モデルのハンドル
	int m_hp = -1;//体力
	int m_waistFrame = -1;//腰のボーンのフレーム番号//継承先でモデル読み込み後にセットする
	float m_rotAngleY = 0.0f;//回転角度
	float m_rotAngleX = 0.0f;//回転角度
	float m_targetAngleY = 0.0f;//目標の回転角度//回転を滑らかにするためのもの
	float m_tiltAngle = 0.0f;//今の傾き(モデルの前後軸まわり)
	float m_targetTiltAngle = 0.0f;//目標の傾き
	float m_headAngle = 0.0f;//今の頭の向き(体の正面からの角度)
	float m_modelScale = 1.0f;//モデルの大きさ//ボスを大きくする用
	float m_modelOffsetY = 0.0f;//見た目だけ上下にずらす(足元の位置・当たり判定は変えない)


	Vector3 m_targetVec = {};//移動したい方向のベクトル
	//移動方向//カメラの向き
	Vector3 forward = Vector3(0, 0, 0);
	Vector3 down = Vector3(0, 0, 0);
	Vector3 left = Vector3(0, 0, 0);
	Vector3 right = Vector3(0, 0, 0);

	Animation m_anim;//アニメーション(アニメーションブレンド、アニメーション再生など)//今回はフレームで管理するように後で修正がいる
	std::unordered_map<std::string, std::string> m_animNames;//アニメーションの名前を管理
	const std::string& GetAnimName(const std::string& key)const;//アニメーションの名前を取得する
	std::unordered_map<std::string, float> m_animSpeeds;//アニメーションの再生速度(アニメCSVの3列目)//キーはGetAnimNameと同じ
	float GetAnimSpeed(const std::string& key)const;//アニメーションの再生速度を取得する//無ければ1.0//ChangeAnimのtimescaleに渡す
	bool HasAnim(const std::string& key)const;//アニメCSVにそのキーがあるか

	std::shared_ptr<HitCol> m_hitCol;//やられ判定


	Armor m_armor = Armor::None;//アーマー
	AttackDamagePower m_attackPower = AttackDamagePower::None;//攻撃力
	AttackData m_attackData = {};//攻撃時はデータを入れて渡し、被弾時はデータを受け取る

	bool m_isGround = true;//地面にいるかどうか
	bool m_isHit = false;//攻撃を喰らったか
	bool m_isDead = false;//死んでいるか
	bool m_isDieOut = false;//吹っ飛び途中で消える処理を行うかどうか
	bool m_isAttackHit = false;//攻撃が当たったか

};

