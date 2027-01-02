#pragma once
#include "Character/CharacterBase.h"
#include "PlayerEnums.h"
#include "Character/Player/State/Locomotion/PlayerStateIdle.h"//他のStateから他のStateに遷移するため(便利)
#include "Character/Player/State/Locomotion/PlayerStateMove.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateFastRun.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateJump.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateFall.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateAirStay.h"
#include "Character/Player/State/Defence/PlayerStateHit.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateAttack.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateSkillAttack.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateUlt.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateAssasin.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateAirAssasin.h"//以下同文
#include "Character/Player/State/Attack/PlayerStatePartBrokenKill.h"//以下同文
#include "Character/Player/State/Defence/PlayerStateDie.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateDashAttack.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateAttackLanding.h"//以下同文
#include "Character/Player/State/Defence/PlayerStateDodge.h"//以下同文
#include "Character/Player/State/Defence/PlayerStateJustDodge.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateResultMove.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateStartMovie.h"
#include "Character/Player/State/Locomotion/PlayerStateEndingJump.h"
#include "Character/Player/State/Locomotion/PlayerStateWallRun.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateWallKick.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateWallStay.h"//以下同文
#include "Character/Player/State/Locomotion/PlayerStateWallRunKick.h"//以下同文
#include "Character/Player/State/Defence/PlayerAttackParried.h"//以下同文
#include "Character/Player/State/Defence/PlayerHitKirimomiState.h"//以下同文
#include "Character/Player/State/Defence/PlayerHitAirState.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateGuardBreakChance.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateGuardBreakAttack.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateCharge.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateChargeAttack.h"//以下同文
#include "Character/Player/State/Attack/PlayerStateBossFinisher.h"//以下同文
#include "DataLoader/AnimData.h"
#include "Render/CharacterLook.h"
#include "Character/Player/PlayerAfterImage.h"
#include "PlayerSwordTrail.h"
#include <memory>

class PlayerState;
class Camera;
class PlayerWeapon;
class AttackCol;
class CameraManager;
class EnemyBase;
class EnemyManager;
class LockOnManager;
class StolenWeapon;

struct ComboNode
{

	std::string animName;//アニメーションの名
	float animTimeScale = 1.0f;//アニメーションの再生速度
	int index = -1;//攻撃の種類を管理するための変数
	AttackType attackType = AttackType::None;//弱攻撃か強攻撃か//CSVの-1:なし 0:弱 1:強 2:スキル
	float attackPower = 0;//攻撃力
	float brokenRate = 0;//部位破壊率(%)//0〜100
	float moveStartFrame = 0.0f;//突進を開始するアニメーションのフレーム
	float moveEndFrame = -1.0f;//突進を終了するアニメーションのフレーム//負の値なら進行率のデフォルト値を使う
	float moveSpeedX = 0;//前方向に突進する速度
	float moveSpeedY = 0;//垂直方向の速度
	std::vector<int> nextWeakAttack;//弱攻撃ボタンでつながる次のコンボ番号
	std::vector<int> nextHeavyAttack;//強攻撃ボタンでつながる次のコンボ番号
	float knockBackXZ = 0;//XZ方向のノックバックの距離//攻撃を受けたときに、どれくらいふっとぶか
	float knockBackY = 0;//Y方向のノックバックの距離//攻撃を受けたときにY軸に飛ぶ量
	bool isKirimomi = false;//吹っ飛ぶかどうか//吹っ飛ばない攻撃は、相手を引き寄せるような攻撃にする<-かなりあり！！！！！！！！
	float hitStopTime = 0.0f;//ヒットストップ(秒)
	float hitStopFrame = 0.0f;//ヒットストップの長さ(フレーム)
	float ownHitStop = 0.0f;//攻撃した側のヒットストップ
	float ownHitStopFrame = 0.0f;//攻撃した側のヒットストップの長さ(フレーム)
	bool allTimeScaleFlag = false;//trueなら個々ではなく全体のタイムスケールでヒットストップ
	//振りのSE//CSVはseFrame・seNameを;区切りで(名前が1つなら全部同じ音)
	struct SwingSe
	{
		float frame = 0.0f;//鳴らすフレーム(当たり判定と同じ数え方)
		std::string name;
	};
	std::vector<SwingSe> swingSes;
	//当たり判定のON/OFFフレーム//StartとEndは同じ番号どうしでペア
	//複数入れたら多段ヒットになる//CSVはnextAttackと同じで;区切り
	std::vector<float> attackColStartFrames;//攻撃の当たり判定を有効にするアニメーションのフレーム
	std::vector<float> attackColEndFrames;//攻撃の当たり判定を無効にするアニメーションのフレーム
	float endFrame = -1.0f;//アニメーションの最終フレーム//負の値なら総フレーム数//コンボが途切れるフレームも兼ねる
	float blendFrame = -1.0f;//ブレンドのフレーム数
	float comboInputStartFrame = -1.0f;//コンボの先行入力の受付開始フレーム//負の値なら進行率のデフォルト値を使う
	float comboInputEndFrame = -1.0f;//コンボの入力の受付終了フレーム//負の値なら進行率のデフォルト値を使う
	float cancelFrame = -1.0f;//予約済みの次のコンボに移行するフレーム//負の値なら進行率のデフォルト値を使う
	float actionCancelFrame = -1.0f;//回避・ジャンプ・確殺でキャンセルできるフレーム//負の値なら進行率のデフォルト値を使う
	std::vector<std::pair<float, float>> slashWindows;//刀の軌跡を伸ばすフレームの区間(開始, 終了)//空なら出さない
	bool isCameraShake = false;//当たったときにカメラを揺らすか
	CharacterBase::ShakePower shakePower = CharacterBase::ShakePower::Low;//揺れの強さ

};
struct ComboInfo
{

	int currentComboIndex = -1;//現在のコンボの段数//攻撃の段数を管理するための変数
	bool isHit = false;//攻撃が当たったかどうか//当たっていたら動きを止める
	bool isAirAttack = false;//空中で攻撃をしたかどうか
	bool isAirSkillAttack = false;//空中でスキル攻撃をしたかどうか
	int SkillGauge = 0;//スキルゲージ
	float UltGauge = 0.0f;//必殺技ゲージ
	//int nextComboIndex = -1;//次のコンボの段数

};

//いずれ行と列のなまえにしたさがある
enum ComboNodeType : int
{
	None = 0,
	AnimName = 1,
	AnimTimeScale = 2,
	Index = 3,
	AttackTypeCol = 4,//enum class AttackTypeと名前がぶつかるのでColを付ける
	AttackPower = 5,
	BrokenRate = 6,
	MoveTimeStart = 7,
	MoveTimeEnd = 8,
	MoveSpeedX = 9,
	MoveSpeedY = 10,
	NextLightAttack = 11,
	NextHeavyAttack = 12,
	knockBackXZ = 13,
	knockBackY = 14,
	IsKirimomi = 15,
	HitStopTime = 16,
	HitStopFrame = 17,
	OwnHitStop = 18,
	OwnHitStopFrame = 19,
	AllTimeScaleFlag = 20,
	SeFrame = 21,
	SeName = 22,
	AttackColStartFrame = 23,
	AttackColEndFrame = 24,
	EndFrame = 25,
	BlendFrame = 26,
	ComboInputStartFrame = 27,
	ComboInputEndFrame = 28,
	CancelFrame = 29,
	ActionCancelFrame = 30,
	Size = 31,//ここまでは必須の列
	SlashStart = 31,//ここから後ろは省略できる
	SlashEnd = 32,
	IsCameraShake = 33,
	ShakePowerCol = 34,//CharacterBase::ShakePowerと名前がぶつかるのでColを付ける

};
namespace ComboIndex
{
	constexpr int None = -1;
	constexpr int LightAttack1 = 0;
	constexpr int LightAttack2 = 1;
	constexpr int LightAttack3 = 2;
	constexpr int LightAttack4 = 3;

	constexpr int HeavyAttack1 = 4;
	constexpr int HeavyAttack2 = 5;
	constexpr int HeavyAttack3 = 6;

	constexpr int upAttack = 7;

	constexpr int AirAttack1 = 8;
	constexpr int AirAttack2 = 9;
	constexpr int AirAttack3 = 10;
	constexpr int AirAttack4 = 11;
	constexpr int AirAttack5 = 12;

	constexpr int AirHeavyAttack1 = 13;

	constexpr int DashAttack = 14;
	constexpr int SkillAttack0 = 15;//地上スキルの打ち上げ//終わったら自動でスキル攻撃1へ
	constexpr int SkillAttack1 = 16;
	constexpr int SkillAttack2 = 17;
	constexpr int SkillAttack3 = 18;
	constexpr int AirSkillAttack1 = 19;//空中から直接出すスキル攻撃1//y軸の移動なし//次はスキル攻撃2へ
	constexpr int GuardBreakAttack0 = 20;//ブレイク時の打ち上げ
	constexpr int GuardBreakAttack1 = 21;//ブレイク時の切り上げ
	constexpr int SkillLightAttack1 = 22;//地上弱スキル(LB+X)1段目
	constexpr int SkillLightAttack2 = 23;
	constexpr int SkillLightAttack3 = 24;
	constexpr int ChargeAttack1 = 25;//チャージ攻撃(Y長押し)1段目
	constexpr int ChargeAttack2 = 26;
	constexpr int CounterDashAttack = 29;//ジャスト回避後の反撃

};

struct DamageInfo
{
	float damageTimer = 0.0f;//被ダメ後無敵時間
	const float kDamageTime = 180.0f;//被ダメ後無敵時間の長さ
};

//壁キック、壁走り用
struct WallHitInfo
{
	bool isWallHit = false;//壁に接触しているかどうか
	Vector3 wallNormal = Vector3(0, 0, 0);//壁の法線ベクトル//壁の向き
	Vector3 hitPos = Vector3(0, 0, 0);//壁に接触した座標//壁走りの開始位置の判定に使う
};;


enum class WaveNumForPlayer : int
{
	Wave1 = 0,
	Wave2 = 1,
	Wave3 = 2,
	WaveSize = 3,
};

//血殺の出し方
struct KessatuSetting
{
	int frame = 0;//血殺中の赤い画面の長さ
	float timeScale = 1.0f;//スローの速さ
	int slowFrame = 0;//スローの長さ
	bool isChangeCamera = false;//カメラを切り替えるかどうか
};

class Player : public CharacterBase//Playerクラスのインスタンスから、Playerクラスのshared_ptrを取得できるようになる
{
public:
	Player();
	virtual ~Player();

	void Init();
	void SetCameraManager(std::weak_ptr<CameraManager> cameraManager) { m_cameraManager = cameraManager; }//カメラマネージャーのセット
	void SetEnemyManager(std::weak_ptr<EnemyManager> enemyManager) { m_enemyManager = enemyManager; }//EnemyManagerのセット

	void Update() override {}//CharacterBase::Updateの実装(実際の更新はUpdate(Camera&)で行う)
	void Update(Camera& camera);
	void Draw();
	void EffectDraw();

	void SetPos(Vector3 pos) { m_rb.m_pos = pos; };//座標のセット
	void SetIsTitleMode(bool isTitleMode) { m_isTitleMode = isTitleMode; }//タイトル画面かどうかのセット//trueの場合、移動方向をカメラ基準ではなく固定軸にする

	void OnCollision(Collider& other) override;
	void OnDamage(Collider& other, AttackData& data) override;
	void OnJustDodge(Collider& other, AttackData& data);//ジャスト回避判定に敵の攻撃が当たった時の処理//現在の状態に通知する
	void OnParried();//攻撃を敵に弾かれたときの処理//ひるませる
	Vector3 CalcKnockBackDir(Collider& other);//攻撃者→プレイヤーの水平の向き

	void OnAttackHit(int otherId);//攻撃が当たった時の処理


	ComboInfo& GetComboInfo() { return m_comboInfo; }//攻撃コンボの情報を取得する
	const ComboNode& GetComboNode(int comboIndex)const { return m_comboChain[comboIndex]; }//コンボの段数からComboNodeを取得する

	float GetCameraRockOnRange()const { return kPlayerRockOnRange; }//ロックオンする範囲を返す

	//スキルゲージの増減
	void AddSkillGauge(int value);//スキル増減
	//必殺技ゲージの増減
	void AddUltGauge(float value);//必殺技増減
	//ゲージの取得
	int GetSkillGauge()const { return m_comboInfo.SkillGauge; }//スキルゲージの取得
	float GetUltGauge()const { return m_comboInfo.UltGauge; }//必殺技ゲージの取得
	//チュートリアルを開くまでスキル・必殺技を使えなくする
	void SetSkillLocked(bool isLocked) { m_isSkillLocked = isLocked; }
	void SetUltLocked(bool isLocked) { m_isUltLocked = isLocked; }
	bool GetIsSkillLocked()const { return m_isSkillLocked; }
	bool GetIsUltLocked()const { return m_isUltLocked; }
	int GetMaxGauge()const { return kMaxGaugeValue; }//スキル・必殺技ゲージの最大値
	int GetSkillCost()const { return kSkillAttackGaugeCost; }//スキル1回分
	int GetMaxHp()const;//最大HP
	//血殺(必殺技ゲージ)を最大にする//ラストヒットイベント演出用
	void MaxUltGauge() { m_comboInfo.UltGauge = static_cast<float>(kMaxGaugeValue); }
	//トレーニングの無限用//倒れた後は戻さない
	void MaxSkillGauge() { m_comboInfo.SkillGauge = kMaxGaugeValue; }
	void RestoreHp() { if (m_hp > 0) m_hp = GetMaxHp(); }
	//回復の残り
	int GetHealCount()const { return m_healCount; }
	int GetMaxHealCount()const { return kMaxHealCount; }
	void AddHealCount(int value);
	void OnCheckpointActivated();//チェックポイントに触れた//スキルゲージと回復を増やす


	//カメラが注視するプレイヤーの座標//打ち上げ(スキル0)が当たってからスキル1が終わるまでは、Yだけ打ち上げた敵の高さになる
	Vector3 GetCameraFocusPos()const;

	//ロックオン//読み取り専用で渡す
	const std::shared_ptr<LockOnManager> GetLockOnManager()const { return m_lockOnManager;}
	bool IsLockOn()const;

	//内部ターゲット
	void SetSoftTarget(std::shared_ptr<EnemyBase> target);
	void ClearSoftTarget() { m_softTarget.reset(); }
	std::shared_ptr<EnemyBase> GetSoftTarget()const;//死んでいたらnullptrを返す
	//攻撃の対象//ロックオン中はロックオン対象、そうでなければ内部ターゲット
	std::shared_ptr<EnemyBase> GetAttackTarget()const;

	bool IsMoveState()const;//Move,FastRunのときtrue

	//このフレームに足の軌跡を伸ばすか//毎フレーム呼ぶ
	void SetFootTrailEmitting(bool isEmitting);
	//このフレームに肩の光の帯を伸ばすか//毎フレーム呼ぶ
	void SetShoulderTrailEmitting(bool isEmitting);

	//死んだ原因
	enum class DeathCause
	{
		None,
		Hp,//HPが0
		Fall,//落下
	};
	DeathCause GetDeathCause()const { return m_deathCause; }

	//暗殺
	void SetAssasinTarget(std::shared_ptr<EnemyBase> target) { m_assasinTarget = target; }
	void ClearAssasinTarget() { m_assasinTarget.reset(); }
	std::shared_ptr<EnemyBase> GetAssasinTarget()const;//死んでいたらnullptrを返す
	const bool CanAssasin()const;
	bool CanInputAssasinState()const;//Yで暗殺に入れるステートのときtrue
	//暗殺演出中かどうか//演出中は暗殺対象を固定する
	void SetIsAssasinating(bool value) { m_isAssasinating = value; }
	bool GetIsAssasinating()const { return m_isAssasinating; }

	//確殺
	void SetPartBrokenTarget(std::shared_ptr<EnemyBase> target) { m_partBrokenTarget = target; }
	void ClearPartBrokenTarget() { m_partBrokenTarget.reset(); }
	std::shared_ptr<EnemyBase> GetPartBrokenTarget()const;//死んでいたらnullptrを返す
	const bool CanPartBrokenFinish()const;
	bool CanInputPartBrokenState()const;//Yで確殺に入れるステートのときtrue
	//プレイヤーの向いている方向
	Vector3 GetTargetVec()const { return m_targetVec; }
	//向きをすぐ変える(0で+Z)//リスポーン用
	void SetFacing(float rotY) { m_targetVec = Vector3(sinf(rotY), 0.0f, cosf(rotY)); m_rotAngleY = rotY - DX_PI_F; }
	//必殺技の長い刀の伸び具合(0〜1)
	float GetUltBladeRate()const;
	//確殺演出中かどうか//演出中は確殺対象を固定する
	void SetIsPartBrokenKilling(bool value) { m_isPartBrokenKilling = value; }
	bool GetIsPartBrokenKilling()const { return m_isPartBrokenKilling; }

	//攻撃の上昇の倍率//ボス戦で上げる
	void SetAttackRiseScale(float scale) { m_attackRiseScale = scale; }
	float GetAttackRiseScale()const { return m_attackRiseScale; }

	//ブレイクの通知
	void RequestGuardBreakChance(std::shared_ptr<EnemyBase> target) { m_guardBreakChanceTarget = target; }
	std::shared_ptr<PlayerStateGuardBreakChance> GetGuardBreakChanceState()const { return std::dynamic_pointer_cast<PlayerStateGuardBreakChance>(m_currentState); }
	bool IsGuardBreakAttacking()const { return std::dynamic_pointer_cast<PlayerStateGuardBreakAttack>(m_currentState) != nullptr; }
	//ボスのトドメのムービーの通知//次のUpdateでPlayerStateBossFinisherへ
	void RequestBossFinisher(std::shared_ptr<EnemyBase> target) { m_bossFinisherTarget = target; }
	std::shared_ptr<PlayerStateBossFinisher> GetBossFinisherState()const { return std::dynamic_pointer_cast<PlayerStateBossFinisher>(m_currentState); }
	//登場演出を始める
	void StartStartMovie(const PlayerStartMovieFrame& frame) { ChangeState(std::make_shared<PlayerStateStartMovie>(GetWeakPtr(), frame)); }
	//列車から飛び降りる(エンディング)
	void StartEndingJump(const Vector3& outDir, const Vector3& backDir) { ChangeState(std::make_shared<PlayerStateEndingJump>(GetWeakPtr(), outDir, backDir)); }
	bool IsEndingJumping()const { return std::dynamic_pointer_cast<PlayerStateEndingJump>(m_currentState) != nullptr; }
	//演出の間だけ姿を消す(列車のエンディングで爆風に包まれている間)
	void SetHidden(bool isHidden) { m_isHidden = isHidden; }
	//演出で必殺技状態でなくても翼を出す(列車のエンディングの始まり)
	void SetEventWing(bool isShow);
	//壁に張り付いたら自動で蹴る(チュートリアルの最後の縦穴)
	void SetAutoWallKick(bool isAuto) { m_isAutoWallKick = isAuto; }
	bool IsAutoWallKick()const { return m_isAutoWallKick; }
	bool IsWallKicking()const { return std::dynamic_pointer_cast<PlayerStateWallKick>(m_currentState) != nullptr; }
	//必殺技状態中かどうか
	bool GetIsUltimating() { return m_isUltimating; }

	//今の攻撃のフレーム//スキル攻撃用
	float GetAttackFrame();
	void ReserveKessatsu(const Vector3& pos) { m_isKessatsuReserved = true; m_kessatsuPos = pos; }
	void ClearKessatsuReserve() { m_isKessatsuReserved = false; }
	bool IsKessatsuReserved()const { return m_isKessatsuReserved; }
	const Vector3& GetKessatsuPos()const { return m_kessatsuPos; }
	void StartSkillKessatsu(const Vector3& pos);
	//変更後
	void StartSkillKessatsu(const KessatuSetting& setting,const Vector3& pos);


	//内部ロックオンのために
	std::weak_ptr<CameraManager> GetCameraManager()const { return m_cameraManager; }
	//プレイヤーの移動制限
	void SetLimitPlayerArea(int num,bool value) { m_isWaveArea[num] = value; }

	//リザルト集計用//攻撃が敵に当たった時に呼ぶ(与えたダメージ、コンボ数(総ヒット数)を加算する)
	void AddAttackResult(float damage) { m_totalDamageDealt += damage; m_totalHitCount++; }
	int GetTotalDamageDealt()const { return static_cast<int>(m_totalDamageDealt); }//リザルト用//与えた合計ダメージ
	int GetTotalHitCount()const { return m_totalHitCount; }//リザルト用//コンボ数(総ヒット数)
	int GetDamageTakenCount()const { return m_damageTakenCount; }//リザルト用//被弾回数

	//ラストヒットイベント演出用:外部からIdleステートに遷移させるだけの専用関数(汎用化はしない)
	void ForceIdleState();

	//色変え
	void SetResultUp();
	void ChangeResultMove();

	//攻撃中かどうか
	bool IsAttackState()const;
	//下へ動く攻撃(moveSpeedYがマイナス)のときtrue
	bool IsDropAttackState()const;
	
	void ReceiveStolenWeapon(std::shared_ptr<StolenWeapon> weapon);//敵から渡される
	bool HasStolenWeapon()const;//PlayerStateGuardBreakAttack が見る
	std::shared_ptr<StolenWeapon> GetStolenWeapon()const { return m_stolenWeapon; }//カメラが奪った敵を見るのに使う
	void ReturnStolenWeapon();//使う前に終わったとき//持っていれば ReturnToOwner
private:
	/// <summary>
	/// 状態を変更する関数
	/// </summary>
	/// <param name="newState"></param>
	void ChangeState(std::shared_ptr<PlayerState> newState);//状態遷移の関数////

	void InitializeComboChain();//CSVからコンボデータの読み込みをする
	void UpdateAngle();//回転処理
	void BloodWingUpdate();//必殺技状態の翼エフェクトの再生・停止と、背中への追従
	void StartBloodWingActivate();//必殺技状態に入るときの演出を出す//翼は演出の途中から出す
	void Heal();//回復する(RB)//最大HPの一定割合
	void HealEffectUpdate();//回復のエフェクトを足元に合わせる
	void GetFootTrailPos(int side, Vector3& base, Vector3& tip)const;//足の軌跡の帯の根元(すね)と先(つま先)
	void UpdateShoulderStrands();//風の筋を出したり消したりする
	void GetShoulderTrailPos(int side, int index, Vector3& base, Vector3& tip)const;//肩の風の筋の端
	static MATRIX ScaleRotation(const MATRIX& rot, float rate);//回転行列の回転量だけを割合で弱める(回転軸はそのまま)
	static MATRIX GetRotationOnly(const MATRIX& mat);//行列から回転だけを取り出す(拡大縮小と平行移動を除く)
	static MATRIX GetFrameBaseModelMatrix(int modelHandle, int frameIndex);//アニメーションが付いていない初期姿勢での、フレームのモデル空間の行列
	void ApplyPos()override;//座標の適用//Playerクラスでは、座標に加えて、首のボーンの回転も適用する
	void UpdateRotAngle();//移動の向きへ回す

	bool CanSkillAttack(bool changeGauge = true);//スキル攻撃ができるかどうか//trueならゲージを減らす
	bool CanUltAttack()const;//必殺技状態に入れるかどうか//ゲージは発動中に時間で減らす
	void UpdateUltDrain();//必殺技状態中のゲージを減らす//0で終わり
	void EndUlt();//必殺技状態を終える
	bool CanUltFinish()const;//専用必殺技(PlayerStateUlt)を出せるかどうか//必殺技状態中に地上の特定のステートからだけ

	void UpdateSoftTarget();//内部ターゲットの消去条件をチェック
	void UpdateGuardBreakChance();//チャンス状態へ

	//頭を向ける
	void UpdatePlayerHeadLook();

	std::shared_ptr<Player> GetSharedPtr() {return std::dynamic_pointer_cast<Player>(shared_from_this());}

	std::weak_ptr<Player> GetWeakPtr() {return GetSharedPtr();}

	std::shared_ptr<StolenWeapon> m_stolenWeapon;//奪った武器(1本)

private:
	//コンボチェーン
	std::vector<ComboNode> m_comboChain = {};//コンボのデータ
	ComboInfo m_comboInfo = {};//コンボの情報//現在のコンボの段数などを管理するためのもの
	DamageInfo m_damageInfo = {};//被ダメ後無敵時間の情報
	std::shared_ptr<AttackCol> m_burstAttackCol;//吹き飛ばしようのCollider
	bool m_wasReloadPressed = false;//F8キーの押しっぱなし判定用(ComboChain.csvの読み込み直し)

	DeathCause m_deathCause = DeathCause::None;
	//DeathZoneに入った・落下死の高さより下に落ちたら死ぬ
	bool CheckFallDeath();


	//リザルト集計用
	float m_totalDamageDealt = 0.0f;//与えた合計ダメージ
	int m_totalHitCount = 0;//コンボ数(総ヒット数)
	int m_damageTakenCount = 0;//被弾回数

	bool m_isWaveArea[static_cast<int>(WaveNumForPlayer::WaveSize)] = {false};//ウェーブごとに敵がスポーンしたかどうかのフラグ//EnemyManagerのフラグと同じものを持つ

	std::shared_ptr<PlayerState> m_currentState;//プレイヤーの状態//攻撃中、移動中など//状態遷移の管理をするためのもの
	std::shared_ptr<PlayerState> m_prevState;//前の状態

	bool m_isDashing = false;//ダッシュの勢いが続いているか//着地でFastRunに戻す
	bool m_isUltimating = false;//必殺技状態かどうか
	bool m_isSkillLocked = false;//スキルを使えない(チュートリアル前)
	bool m_isUltLocked = false;//必殺技を使えない(チュートリアル前)
	bool m_isSkillInvisible = false;//スキル攻撃中にモデル(本体・羽・武器)を描画しないか//代わりにエフェクトを出す
	bool m_isHidden = false;//演出で姿を消しているか(本体・武器)
	bool m_isAutoWallKick = false;//壁に張り付いたら自動で蹴る
	bool m_isKessatsuReserved = false;//スキルの終わりに血殺する
	Vector3 m_kessatsuPos = {};//血殺の位置
	bool m_isCameraFocusOverride = false;//カメラの注視点のYを敵の高さで上書きするか//打ち上げ(スキル0)が当たってからスキル1の間だけtrue
	std::weak_ptr<EnemyBase> m_cameraFocusEnemy;//上書き中にカメラが高さを合わせる敵(打ち上げた敵)
	bool m_isTitleMode = false;//タイトル画面かどうか//trueの場合、移動方向をカメラ基準ではなく固定軸にする
	const int kPlayerNeckBoneIndex = 25;//首のボーンのインデックス
	int m_headFrame = -1;//頭のボーンのフレーム番号(通常のモデル)//見つからなければ-1で頭を向けない
	int m_bloodWingPlayingHandle = -1;//必殺技状態の翼エフェクト(再生中)のハンドル//再生していなければ-1
	int m_bloodWingActivateHandle = -1;//必殺技状態に入るときの演出のハンドル//再生していなければ-1
	bool m_isEventWing = false;//演出で翼を出しているか
	float m_bloodWingDelay = 0.0f;//翼を出すまでの残りフレーム//演出で血を吸い込み終わってから翼を出す
	int m_bloodWingFrame = -1;//翼の付け根にする背中(肩甲骨の高さ)のボーン//通常のモデル用
	int m_healEffectHandle = -1;//回復のエフェクトのハンドル//再生していなければ-1
	static constexpr int kMaxHealCount = 3;//回復を持てる数
	int m_healCount = kMaxHealCount;//回復の残り
	std::shared_ptr<PlayerWeapon> m_weapon;//武器

	int m_whiteHandle;

	CharacterLook m_look;//法線マップ・遮蔽・光沢つきで描く(CharacterLookPS.hlsl)
	PlayerAfterImage m_afterImage;//ジャスト回避の残像
	PlayerSwordTrail m_swordTrail;//刀の軌跡(白い風切り)
	PlayerSwordTrail m_footTrail[2];//足の軌跡(ジャンプの白いもや)//0が左、1が右
	int m_calfFrame[2] = { -1, -1 };//すね
	int m_footFrame[2] = { -1, -1 };//足首
	int m_ballFrame[2] = { -1, -1 };//つま先
	//ダッシュ中に肩から伸びる細い風の筋//短く出ては消え、出直すたびに場所を移る
	struct ShoulderStrand
	{
		PlayerSwordTrail trail;
		Vector3 offset;//x 外側 / y 上 / z 後ろ
		float phase = 0.0f;//なびきの位相
		float timer = 0.0f;//今の状態の残りフレーム
		bool isOn = false;
	};
	static constexpr int kShoulderStrandNum = 5;//片方の肩の筋の数
	ShoulderStrand m_shoulderStrand[2][kShoulderStrandNum];
	bool m_isShoulderTrailEmitting = false;
	int m_clavicleFrame[2] = { -1, -1 };//鎖骨
	int m_upperarmFrame[2] = { -1, -1 };//二の腕の付け根
	float m_shoulderSwayFrame = 0.0f;//筋をなびかせる時間
	bool m_isTrailSamplePending = false;//Updateが進んだので、描くときに刀の位置を軌跡に足す
	float m_trailTimeScale = 1.0f;//そのフレームのタイムスケール


	//エフェクトマネージャー作るからいったん表示させる
	int m_efHandle = -1;//エフェクトのハンドル
	int m_efPlayingHandle = -1;//再生中のエフェクトのハンドル
	int m_efAreaMaxHandle[static_cast<int>(WaveNumForPlayer::WaveSize)] ={ -1,-1,-1 } ;//壁エフェクトのハンドル
	int m_efAreaMaxPlayingHandle[static_cast<int>(WaveNumForPlayer::WaveSize)] = { -1,-1,-1 };//再生中

	int m_efAreaMinHandle[static_cast<int>(WaveNumForPlayer::WaveSize)] = { -1,-1,-1 };
	int m_efAreaMinPlayingHandle[static_cast<int>(WaveNumForPlayer::WaveSize)] = { -1,-1,-1 };

	const float kPlayerRockOnRange = 300.0f;//ロックオンする範囲//この範囲内に敵がいたらロックオンする

	const int kMaxGaugeValue = 100;//スキル・必殺技ゲージの最大値
	const int kSkillAttackGaugeCost = 25;//スキル攻撃を行う際に消費するスキルゲージ量

	std::weak_ptr<CameraManager> m_cameraManager;//カメラマネージャ-の弱参照
	std::weak_ptr<EnemyManager> m_enemyManager;//EnemyManagerの弱参照
	

	std::shared_ptr<LockOnManager> m_lockOnManager;//ロックオンマネージャー
	//内部ターゲット
	std::weak_ptr<EnemyBase> m_softTarget;
	float m_softTargetKeepTimer  = 0.0f;//攻撃していない間に減り、0になったら内部ターゲットを消す
	//暗殺ターゲット//サーチはロックオンマネージャーに任せてる
	std::weak_ptr<EnemyBase> m_assasinTarget;
	bool m_isAssasinating = false;//暗殺演出中かどうか//trueの間はロックオンマネージャーが暗殺対象を更新しない
	//部位破壊したターゲット//サーチはロックオンマネージャーに任せてる
	std::weak_ptr<EnemyBase> m_partBrokenTarget;
	bool m_isPartBrokenKilling = false;//確殺演出中かどうか//trueの間はロックオンマネージャーが確殺対象を更新しない
	float m_attackRiseScale = 1.0f;//攻撃の上昇の倍率
	std::weak_ptr<EnemyBase> m_guardBreakChanceTarget;//ブレイクした敵
	std::weak_ptr<EnemyBase> m_bossFinisherTarget;//トドメのムービーのボス

	//壁走り、壁キック用
	//当たった壁との情報//壁走りの開始位置の判定に使う
	WallHitInfo m_wallHitInfo = {};////当たったかどうか//壁の法線ベクトル//壁に接触した座標
	Vector3 m_lastKickWallNormal = Vector3(0, 0, 0);//最後に壁キックした壁の法線ベクトル
	

	//PlayerState
	friend class PlayerState;//PlayerStateクラスから、Playerクラスのprivateメンバにアクセスできるようにする
	friend class PlayerStateIdle;
	friend class PlayerStateMove;
	friend class PlayerStateFastRun;
	friend class PlayerStateJump;
	friend class PlayerStateFall;
	friend class PlayerStateAirStay;
	friend class PlayerStateHit;
	friend class PlayerStateAttack;
	friend class PlayerStateAttackBase;
	friend class PlayerStateSkillAttack;
	friend class PlayerStateUlt;
	friend class PlayerStateAssasin;
	friend class PlayerStateAirAssasin;
	friend class PlayerStatePartBrokenKill;
	friend class PlayerStateDie;
	friend class PlayerStateDashAttack;
	friend class PlayerStateAttackLanding;
	friend class PlayerStateDodge;
	friend class PlayerStateJustDodge;
	friend class PlayerStateResultMove;
	friend class PlayerStateStartMovie;
	friend class PlayerStateEndingJump;
	friend class PlayerStateWallRun;
	friend class PlayerStateWallKick;
	friend class PlayerStateWallStay;
	friend class PlayerStateWallRunKick;
	friend class PlayerAttackParried;
	friend class PlayerHitKirimomiState;
	friend class PlayerHitAirState;
	friend class PlayerStateGuardBreakChance;
	friend class PlayerStateGuardBreakAttack;
	friend class PlayerStateCharge;
	friend class PlayerStateChargeAttack;
	friend class PlayerStateBossFinisher;
	friend class PlayerStateWeaponUse;
	//武器
	friend class PlayerWeapon;

};



