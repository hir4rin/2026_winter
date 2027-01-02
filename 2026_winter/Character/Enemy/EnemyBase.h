#pragma once
#include "Character/CharacterBase.h"
#include "Character/Enemy/State/Locomotion/EnemyIdle.h"
#include "Character/Enemy/State/Locomotion/EnemyChase.h"
#include "Character/Enemy/State/Defence/EnemyGuard.h"
#include "Character/Enemy/State/Defence/EnemyGuardBreak.h"
#include "Character/Enemy/State/Defence/EnemyParry.h"
#include "State/Attack/EnemyAttack.h"
#include "State/Attack/EnemyAttackPre.h"
#include "State/Attack/EnemyAttackEnd.h"
#include "Character/Enemy/State/Locomotion/EnemyBack.h"
#include "Character/Enemy/State/Locomotion/EnemyCaution.h"
#include "Character/Enemy/State/Locomotion/EnemyPatrol.h"
#include "State/Hit/EnemyKnockBack.h"
#include "State/Hit/EnemyKnockDown.h"
#include "State/Hit/EnemyWeaponStolen.h"
#include "Character/Enemy/State/Hit/EnemyAirStay.h"
#include "Character/Enemy/State/Hit/EnemyAirFall.h"
#include "State/Hit/EnemyHitDrop.h"
#include "State/Hit/EnemyDie.h"
#include "State/Hit/EnemyHitGround.h"
#include "State/Hit/EnemyHitLargeHit.h"
#include "State/Hit/EnemyHitAir.h"
#include "State/Hit/EnemyAssasined.h"
#include "State/Hit/EnemyAirAssasined.h"
#include "State/Hit/EnemyPartBrokenKilled.h"
#include "State/Hit/EnemyVanish.h"
#include "Main/Game.h"
#include "Stage/Phase/EnemySpawnData.h"


class Player;
class EnemyStateBase;
enum class AsyncData : int;
enum class BloodAmount : int;
class EnemyBazookaMissile;
class EnemyBullet;
enum class AttackTokenType;
class StolenWeapon;

/// <summary>
/// 敵の攻撃1つ分のデータ//EnemySwordmanAttack.csvの1行
/// 時間・フレームの値は、負の値なら今までのコードの値(進行度など)を使う
/// </summary>
struct EnemyAttackNode
{
	std::string name;//攻撃の名前(デバッグ用)
	int index = -1;//攻撃の番号

	//予備動作(EnemyAttackPre)
	std::string preAnimName;//予備動作のアニメーション(EnemySwordmanAnim.csvのkey)
	float preAnimTimeScale = 1.0f;//予備動作のアニメーションの再生速度
	float preAnimEndFrame = -1.0f;//予備動作のアニメーションを止めるフレーム//負の値なら最後まで
	float preBlendFrame = -1.0f;//予備動作のブレンドのフレーム数//負の値ならデフォルト(20F)
	float preTime = 0.0f;//予備動作の長さ(フレーム)//これがたったら攻撃へ
	float preLookTime = 0.0f;//プレイヤーの方を向き続けるフレーム//これ以降は向きを固定する

	//攻撃(EnemyAttack)
	std::string animName;//攻撃のアニメーション(EnemySwordmanAnim.csvのkey)
	float animTimeScale = 1.0f;//攻撃のアニメーションの再生速度
	float animEndFrame = -1.0f;//攻撃のアニメーションを止めるフレーム//負の値なら最後まで
	float attackFinishFrame = -1.0f;//攻撃を終えて後隙へ移るフレーム//負の値ならアニメの最後まで
	float blendFrame = -1.0f;//ブレンドのフレーム数//負の値ならデフォルト(20F)
	float attackColStartFrame = -1.0f;//当たり判定ON開始(フレーム)//負の値なら進行度0.3
	float attackColEndFrame = -1.0f;//当たり判定ON終了(フレーム)//負の値なら進行度0.5
	float moveSpeedBeforeCol = 0.0f;//判定ONまでの踏み込み速度
	float moveSpeedDuringCol = 0.0f;//判定中の踏み込み速度//判定が終わったら止まる
	float attackRange = 0.0f;//この距離に入ったら攻撃を選ぶ

	//攻撃のデータ(AttackDataに渡す)
	float attackPower = 0.0f;//攻撃力
	float brokenRate = 0.0f;//部位破壊率(%)
	float knockBackXZ = 0.0f;//吹き飛ばし(横)
	float knockBackY = 0.0f;//吹き飛ばし(縦)
	bool isKirimomi = false;//キリモミ吹っ飛びするかどうか
	float hitStopTime = 0.0f;//ヒットストップ(秒)
	float hitStopFrame = 0.0f;//ヒットストップの長さ(フレーム)
	float ownHitStop = 0.0f;//攻撃した側のヒットストップ
	float ownHitStopFrame = 0.0f;//攻撃した側のヒットストップの長さ(フレーム)
	bool allTimeScaleFlag = false;//trueなら個々ではなく全体のタイムスケールでヒットストップ

	//当たり判定
	float colRadius = 0.0f;//判定の半径
	float colForwardOffset = 0.0f;//判定を前に出す距離(AttackCol::ApplyPosでさらに前に出る)
	float colOffsetY = 0.0f;//判定の高さ

	//攻撃の後
	float attackEndTimeFrame = 0.0f;//後隙(EnemyAttackEnd)の長さ(フレーム)
	float coolTime = 0.0f;//攻撃後のクールタイム(フレーム)

	//SE
	std::string seName;//SEの名前//空ならなし
	float seFrame = -1.0f;//SEを鳴らす攻撃のアニメのフレーム//負の値なら鳴らさない

	int nextAttack = -1;//連撃するときの次のindex//負の値なら連撃しない
};

//敵の攻撃CSVの列番号
//ComboNodeTypeと名前(Noneなど)がぶつからないように、enumを構造体の中に入れている
struct EnemyAttackNodeType
{
	enum : int
	{
		Name = 0,
		Index,
		PreAnimName,
		PreAnimTimeScale,
		PreAnimEndFrame,
		PreBlendFrame,
		PreTime,
		PreLookTime,
		AnimName,
		AnimTimeScale,
		AnimEndFrame,
		AttackFinishFrame,
		BlendFrame,
		AttackColStartFrame,
		AttackColEndFrame,
		MoveSpeedBeforeCol,
		MoveSpeedDuringCol,
		AttackRange,
		AttackPower,
		BrokenRate,
		KnockBackXZ,
		KnockBackY,
		IsKirimomi,
		HitStopTime,
		HitStopFrame,
		OwnHitStop,
		OwnHitStopFrame,
		AllTimeScaleFlag,
		ColRadius,
		ColForwardOffset,
		ColOffsetY,
		AttackEndTimeFrame,
		CoolTime,
		SeName,
		SeFrame,
		NextAttack,
		Size,//列数
	};
};

/// <summary>
/// 敵の種類ごとのステータス//EnemyStatus.csvの1行
/// </summary>
struct EnemyStatus
{
	std::string type;//敵の種類(Stage〜.csvのtypeと同じ名前)

	//基本
	int hp = 0;//体力
	float moveSpeed = 0.0f;//追いかける速度
	float backSpeed = 0.0f;//距離を取るときの速度
	float patrolSpeed = 0.0f;//巡回の速度
	float cautionSpeed = 0.0f;//警戒移動(回り込み)の速度

	//当たり判定
	float bodyColOffsetY = 0.0f;//体のカプセルの足のオフセット
	float bodyColHeight = 0.0f;//体のカプセルの頭の高さ
	float bodyColRadius = 0.0f;//体のカプセルの半径
	float hitColOffsetY = 0.0f;//やられ判定の高さ
	float hitColRadius = 0.0f;//やられ判定の半径

	//ガード
	float guardRate = 0.0f;//弱攻撃をガードする確率(%)
	float guardTime = 0.0f;//ガードを続ける時間(フレーム)
	float parryGauge = 0.0f;//弾きになるガードゲージの量
	float parryTime = 0.0f;//弾きの長さ(フレーム)
	float guardBreakTime = 0.0f;//ガードブレイクの長さ(フレーム)
	int forceHitCount = 0;//被弾後にガードせず必ず当たる弱攻撃の数
	float forceHitResetTime = 0.0f;//確定ヒットが解除されるまでの時間(フレーム)

	//部位破壊
	float partBreakRate = 1.0f;//被部位破壊率(倍率)//攻撃の部位破壊率に掛ける
	bool canShoot = true;//射撃するか//性格(EnemyPersonality.csv)だけで変える

	//AIの判断
	float backDistance = 0.0f;//攻撃後に距離を取る距離
	float chaseRate = 0.0f;//Idleの後にChaseを選ぶ確率(%)//残りはCaution
	float idleTime = 0.0f;//Idleの最大時間(フレーム)
	float cautionTime = 0.0f;//Cautionの最大時間(フレーム)
	float chaseTargetUpdateTime = 0.0f;//追跡中にターゲットを更新する間隔(フレーム)

	//索敵
	float viewLength = 0.0f;//視界の長さ
	float viewHalfAngleDeg = 0.0f;//視野の半分の角度(度)

	//被弾
	float knockDownTime = 0.0f;//ダウンしている時間(フレーム)
	float knockBackTime = 0.0f;//吹っ飛び後の時間(フレーム)

	//見た目(部位破壊)
	int leftArmFrame = -1;//左腕のボーン番号
	int headFrame = -1;//頭のボーン番号
	float leftArmModelScale = 1.0f;//左腕パーツモデルのスケール補正
	float headModelScale = 1.0f;//頭パーツモデルのスケール補正
};

//EnemyStatus.csvの列番号
struct EnemyStatusType
{
	enum : int
	{
		Type = 0,
		Hp,
		MoveSpeed,
		BackSpeed,
		PatrolSpeed,
		CautionSpeed,
		BodyColOffsetY,
		BodyColHeight,
		BodyColRadius,
		HitColOffsetY,
		HitColRadius,
		GuardRate,
		GuardTime,
		ParryGauge,
		ParryTime,
		GuardBreakTime,
		ForceHitCount,
		ForceHitResetTime,
		PartBreakRate,
		BackDistance,
		ChaseRate,
		IdleTime,
		CautionTime,
		ChaseTargetUpdateTime,
		ViewLength,
		ViewHalfAngleDeg,
		KnockDownTime,
		KnockBackTime,
		LeftArmFrame,
		HeadFrame,
		LeftArmModelScale,
		HeadModelScale,
		Size,//列数
	};
};

//EnemyPersonality.csvの列番号
struct EnemyPersonalityType
{
	enum : int
	{
		Name = 0,
		Ai,
		GuardRate,
		ForceHitCount,
		ParryGauge,
		PartBreakRate,
		CanShoot,
	};
};

class EnemyBase : public CharacterBase
{
public:
	enum class HitType : int
	{
		None = -1,
		Air = 0,
		Ground = 1,
		Drop = 2,
	};

	struct PatrolPoint
	{
		Vector3 pos;
		float waitTime = 0.0f;//このポイントにたどり着いてから、次のポイントへ出発するまでの待機フレーム数//0なら待たずに出発、負の値ならずっと待機
		int index = -1;//パトロールポイントのインデックス//EnemyManagerで管理するために使う
	};

	struct GuardInfo
	{
		float GurardGauge = 0.0f;
		float GuardTimer = 0.0f;
	};
	//性格の動き
	enum class EnemyAiType
	{
		Normal,
		Guard,//ガードのみ
	};
	//トレーニングの敵の動き(TrainingManager が設定する)
	enum class TrainingAi
	{
		Normal,//ステージと同じ
		Stand,//立っているだけ(Idleから動かない)
		Guard,//ガードし続ける
		Attack,//その場から動かず、間をあけてランダムな技を出す
	};
	//トレーニングの部位破壊
	enum class TrainingPartBreak
	{
		Normal,//ステージと同じ(確率)
		Always,//ダメージが通れば必ず
		Never,//しない
	};

public:
	EnemyBase(std::weak_ptr<Player> player);
	virtual ~EnemyBase();
	virtual void Init() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;
	//デバッグ描画//頭の上にステート名・HP・クールタイム、足元に向きと踏み込み先の線を出す
	//ステートごとの3D描画(巡回経路など)もここから呼ぶ//文字を出すので、3D・UIを描き終わった後に呼ぶこと
	virtual void DebugDraw();
	bool GetIsLifeZero()const { return m_isLifeZero; }//体力が0になったかどうかを返す

	void OnCollision(Collider& other)override;
	void OnDamage(Collider& other, AttackData& data)override;
	void PlayGuardSe(bool isParry);//ガードで受けた音(この当たりは斬った音を鳴らさない)
	bool TakeHitGuarded();//今の当たりをガードで受けたか(読んだら戻す)

	virtual void OnAssasined();//暗殺確定時
	virtual void OnAirAssasined();//空中暗殺確定時
	virtual void OnPartBrokenKilled(PartBrokenPattern pattern);//確殺確定時
	void PlayFloorBlood(BloodAmount amount);//床に血の跡を残す(血はプレイヤーの反対側へ飛ぶ)

	//ガード中のふちの光//EnemyManagerがUpdateの後とDrawの前後で呼ぶ
	void UpdateGuardRim();
	void BeginGuardRim()const;
	void EndGuardRim()const;
	//ガードブレイク(EnemyGuardBreak の Enter で呼ぶ)//紫の閃光とガラス片を出し、ガードの光を止める
	void StartGuardBreakEffect();

	//スーパーアーマー//黒く染まっている間は怯まない//EnemyManagerがUpdateの後とDrawの前後で呼ぶ
	virtual bool IsArmor()const { return false; }//今アーマーが付いているか
	void UpdateArmorLook();
	void BeginArmorLook()const;
	void EndArmorLook()const;
	bool GetIsExecuted()const { return m_isExecuted; }//確殺・暗殺が始まったかどうか//trueなら確殺・暗殺の対象にしない
	bool GetIsPlayerFound()const { return m_isPlayerFound; }//プレイヤーを発見したかどうか//trueなら暗殺の対象にしない
	void SetIsPlayerFound(bool isPlayerFound) { m_isPlayerFound = isPlayerFound; }

	//部位破壊
	virtual void OnHeadBreak() {};
	virtual void OnPartBreak() { m_isPartBroken = true; };//攻撃で部位破壊したとき

	//部位破壊したかどうか
	bool GetIsPartBroken() { return m_isPartBroken; }


	//頭を敵のほうに向かせる
	void UpdateLookAtPlayer(int headFrame);

	//PatrollStateに設定
	void SetPatrolState() { ChangeState(std::make_shared<EnemyPatrol>(GetSharedPtr())); }
	//落下のStateに設定//上から降ってくる敵
	void SetDropState() { ChangeState(std::make_shared<EnemyAirFall>(GetSharedPtr())); }

	std::shared_ptr<EnemyStateBase> GetCurrentState() { return m_currentState; }

	//攻撃のデータ(EnemySwordmanAttack.csvなど)//indexから攻撃1つ分のデータを取得する
	const EnemyAttackNode& GetAttackNode(int index)const { return m_attackList[index]; }
	//種類ごとのステータス(EnemyStatus.csv)
	const EnemyStatus& GetStatus()const { return m_status; }
	

	//死体の消去
	void StartVanish();//死体を消え始めさせる
	bool GetIsVanishing()const { return m_isVanishing; }//消えている途中かどうか
	bool GetIsVanished()const { return m_isVanished; }//消え終わったかどうか//trueならEnemyManagerが削除する
	virtual void SetOpacity(float rate);//モデルの不透明度を設定する(1.0で不透明、0.0で透明)

	//ロックオン・攻撃の吸い寄せの対象にするか
	virtual bool IsTargetable()const { return true; }
	//ボスか(ボスのHPバーを出す)
	virtual bool IsBoss()const { return false; }
	//ボス戦の曲(SoundManagerの名前)
	virtual const char* GetBossBgm()const { return "Boss"; }
	//登場演出を始める(無いならfalse)//PhaseManager の BossAppear で呼ぶ
	virtual bool StartAppearMovie() { return false; }
	//中ボスの登場ムービーを始める(無いならfalse)//PhaseManager の MidBossAppear で呼ぶ
	virtual bool StartMidBossMovie() { return false; }
	virtual bool IsAppearMoviePlaying()const { return false; }//どちらの演出でも、流れている間はtrue
	//ボスのHPバーに出す名前
	virtual const char* GetBossName()const { return ""; }
	//連撃の2撃目以降で、プレイヤーの方を向き直すか(EnemyAttack::Enter)//falseなら向きはそのまま
	virtual bool IsChainAttackLookAtPlayer()const { return false; }
	//一緒に出す敵(ボスの腕など)を作る//Initの後にEnemyManagerが呼んで登録する
	virtual std::vector<std::shared_ptr<EnemyBase>> CreateChildEnemies() { return {}; }

	//撃つ敵-----------------------------------------------------------------
	//falseなら攻撃で近接の判定を出さない
	virtual bool UseAttackCol()const { return true; }
	//攻撃の判定が出るフレームで1回呼ぶ//撃つ敵はここで弾を出す
	virtual void OnAttackFire() {}
	//撃った弾を渡す//EnemyManagerが毎フレーム受け取って持つ(撃った敵が倒されても飛び続けるように)
	virtual std::vector<std::shared_ptr<EnemyBazookaMissile>> TakeFiredMissiles() { return {}; }
	virtual std::vector<std::shared_ptr<EnemyBullet>> TakeFiredBullets() { return {}; }//銃の弾
	//照準線を描く//プレイヤーの後に描くので Draw と分ける
	virtual void DrawAimLine() {}
	//プレイヤーとの間に壁があるか//巡回・見張りの視界に使う
	virtual bool IsSightBlocked()const { return false; }

	//巡回ルートの設定//routeIdはPatrolRouteX.csvのXの番号
	void SetPatrolRoute(int routeId);

	//敵配置CSV(EnemySpawnData)から設定する用----------------------------------------
	//向きを設定する//rotYDegは0で+Zを向く(Unityと同じ)
	void SetFacing(float rotYDeg);
	//巡回ルートを直接設定する
	void SetPatrolPoints(const std::vector<EnemySpawnRoutePoint>& route);
	//その場で見張る//今いる位置に、ずっと待機する巡回ポイントを1つだけ置く(視界でプレイヤーを探す処理を巡回と共通にするため)
	void SetWatchPoint();
	//グループ(同じgroupIdの敵)
	void SetGroupId(const std::string& groupId) { m_groupId = groupId; }
	const std::string& GetGroupId()const { return m_groupId;}
	//性格を設定する//空ならふつう
	void SetPersonality(const std::string& name);
	//同じグループの敵がプレイヤーを見つけたときに呼ばれる//巡回・見張り中なら追跡を始める
	void OnAlerted();
	//------------------------------------------------------------------------------

	//デバッグ用//trueの間はIdleのままにする//被弾のStateには遷移するが、IdleからChaseなどには遷移しない
	void SetDebugIdle(bool isDebugIdle);


	void SetTraining(TrainingAi ai, bool isLockHp, TrainingPartBreak partBreak);
	//トレーニングの動きを進める(EnemyManager::Update の後に毎フレーム)
	void UpdateTraining();

	//デバッグ用のImGuiウィンドウ(攻撃を選んで出す・ステータスを見る)//HasDebugWindowがtrueの敵だけEnemyManagerが呼ぶ
	virtual bool HasDebugWindow()const { return false; }
	void DrawDebugWindow();
	virtual void DrawDebugWindowExtra() {}//敵ごとのデバッグの項目(専用のステートに行くボタンなど)

	//奪える武器//切り上げが当たったときに呼ぶ。奪えない敵は nullptr
	virtual std::shared_ptr<StolenWeapon> CreateStolenWeapon() { return nullptr; }
	//奪われた武器が当たった//結果(即死・ダメージ)は敵が決める//標準は雑魚なら即死・ボスは何もしない
	virtual void OnStolenWeaponHit();

	//奪われた武器が戻ってきたとき
	virtual void OnStolenWeaponReturned(){}



	std::shared_ptr<EnemyBase> GetSharedPtr() { return std::dynamic_pointer_cast<EnemyBase>(shared_from_this()); }
	std::weak_ptr<EnemyBase> GetWeakPtr() { return GetSharedPtr(); }
protected:
	void ApplyPos()override;//座標の適用//

	static bool IsBreakAttack(const AttackData& data);//ガード・アーマーを割れる攻撃か
	void PlayBreakEffect(AsyncData flash, AsyncData shards, float height, float scale);//割れる閃光と破片を出す(ガードブレイク・アーマー)
	void StartArmorBreakEffect();//アーマーが割れるエフェクト・音//黒を一瞬で消す
	void DieByStolenWeapon();//奪った武器で死ぬ//血殺 → 地上はその場で・空中は落ちて着地で

	//ここでやりたいこと
	//・プレイヤーを追いかける
	//・攻撃する
	//・警戒状態//Playerの位置と自分の位置から円を描くように移動
	//・距離を取る//そのまま後ろ側に移動
	std::weak_ptr<Player> m_player;//プレイヤーの弱参照
	/// 追いかけるとなったときのplayerの位置を決める(target)
	/// </summary>
	/// <returns>playerの位置を返す</returns>
	Vector3 TargetPlayerPos();
	/// <summary>
	///distance分バックステップをする
	/// </summary>
	/// <param name="distance">バックステップの距離</param>
	/// <returns>distance分離れたらtrueを返す</returns>
	bool BackMove(Vector3 target, float distance);

	virtual int SelectAttackIndex();//今の距離で出せる攻撃のindexを返す(無ければ-1)
	float GetMaxAttackRange()const;//一番長いattackRange
	virtual float GetKeepDistance()const { return GetMaxAttackRange(); }//Chase・Cautionで保つ距離
	virtual AttackTokenType GetAttackTokenType(int attackIndex)const;//その攻撃で使う攻撃権の種類//標準は近接

	//intervalごとにtrueを返す関数
	bool CountInterval(float& timer, float interval);


	/// <summary>
	/// targetの方向にdistanceまで移動する関数
	/// </summary>
	/// <param name="distance">オフセット</param>
	/// <returns>到達したらtrueを返す</returns>
	bool ChaseTarget(Vector3 target, float distance,float speed);
	/// <summary>
	/// 半円上を移動、またdistance分の距離は確保する
	/// </summary>
	/// <param name="distance">保つ距離</param>
	void CautionMove(Vector3 target, float distance);


	void ToPlayerLook();//Playerの方を向く
	void FinishHitProcess();//Hitの終了処理
	void PlayBloodSplash(Collider& other);//血しぶきを再生する//otherは当たった攻撃の判定
	int PlayBlood(AsyncData effect, const Vector3& pos);//posで血を再生する(+Zはプレイヤー→敵の向き)//再生ハンドルを返す
	void PlayHeadBreakBlood(AsyncData effect);//首の付け根から血を出す(確殺・暗殺で頭を切ったとき)
	void UpdateHeadBloodPos();//再生中の首の血を首の位置へ動かす
	void PlayPartBreakBlood();//腕の付け根から体の外側へ血を出す(部位破壊したとき)
	void UpdatePartBloodPos();//再生中の部位破壊の血を腕の付け根へ動かす
	void UpdateBloodPos(int& handle, int frame);//再生中の血をボーンの位置へ動かす//再生が終わったらhandleを-1にする
	//確殺、暗殺後のenemyの状態制御
	void FinisherPerformanceProcess();//確殺、暗殺後のenemyの状態制御

	//判断のState遷移------------------------------------------------------------
	//「次に何をするか」を決めるところだけを敵側の仮想関数にしている(敵の種類ごとに上書きできる)
	//打ち上げ→落下→着地のような、どの敵でも同じ流れの遷移は各Stateの中に直接書いたまま
	//ここの初期の遷移先は、仮想関数にする前の各Stateの遷移と同じ
	virtual std::shared_ptr<EnemyStateBase> NextAfterIdle();//Idleの待機時間が終わった
	virtual std::shared_ptr<EnemyStateBase> NextOnArrived();//Chaseで攻撃距離に入った、または目的地に着いた
	virtual std::shared_ptr<EnemyStateBase> NextAfterCaution();//Cautionの警戒時間が終わった
	virtual std::shared_ptr<EnemyStateBase> NextAfterAttack();//攻撃のモーションが終わった
	virtual std::shared_ptr<EnemyStateBase> NextAfterAttackEnd();//攻撃の後隙が終わった
	virtual std::shared_ptr<EnemyStateBase> NextAfterParry();//弾きが終わった
	virtual std::shared_ptr<EnemyStateBase> NextOnPlayerFound();//巡回・見張り中にプレイヤーを見つけた(グループの仲間が見つけたときも)
	virtual std::shared_ptr<EnemyStateBase> NextAfterRecover();//被弾・ダウン・着地・ガード・ガードブレイクから立ち直った
	//----------------------------------------------------------------------------

	void ChangeState(std::shared_ptr<EnemyStateBase> newState);//状態遷移用
	//攻撃の流れ(予備動作・攻撃・後隙)のステートか
	virtual bool IsAttackFlowState(const std::shared_ptr<EnemyStateBase>& state)const;

	//攻撃CSVの生データ(DataManagerで読み込んだもの)からm_attackListを作る//各敵のコンストラクタで呼ぶ
	void InitializeAttackList(const std::vector<std::vector<std::string>>& rawData);
	//ステータスの生データからtypeの行を探してm_statusを作る//各敵のコンストラクタで呼ぶ
	void InitializeStatus(const std::vector<std::vector<std::string>>& rawData, const std::string& type);
	//性格の値をm_statusに上書きする//空欄は元のまま
	void ApplyPersonality();

private:
	//ステートの文字色
	unsigned int GetDebugCategoryColor(EnemyStateBase::DebugCategory category);

	//影付きで中央に文字を描く
	void DrawDebugTextCenter(int x, int y, const std::string& text, unsigned int color);

	//デバッグウィンドウ(EnemyBaseDebugWindow.cpp)
	void DrawDebugWindowStatus();//今の状態を見る
	void DrawDebugWindowControl();//AIを止める・ステートを変える
	void DrawDebugWindowAttack();//攻撃を選んで出す・攻撃のデータを変える
	void DrawDebugWindowStatusEdit();//ステータスを変える
	void UpdateDebugLoopAttack();//Idleに戻ったら選んだ攻撃をもう一度出す

protected:
	virtual void DebugExecuteAttack(int index);//indexの攻撃を出す//専用のステートの技があるボスは上書きする
	std::shared_ptr<EnemyStateBase> m_currentState;
	std::shared_ptr<EnemyStateBase> m_prevState;

	Vector3 m_targetPos;//敵の行動の指標のターゲット

	float m_attackCoolTime = 0.0f;//攻撃のクールタイム
	int m_forceHitCount = 0;//残りの確定ヒット数
	bool m_isHitGuarded = false;//今の当たりをガードで受けた
	int m_guardSeCount = 0;//ガードの音を交互に鳴らす
	float m_forceHitTimer = 0.0f;//最後に被弾してからの時間
	float m_chasingTime = 0.0f;//追いかけている時間
	float m_cautionUpdateTimer = 0.0f;
	float m_cautionTime = 0.0f;//警戒している時間
	float m_idleTime = 0.0f;//待機時間
	float m_knockBackFrame = 0;//吹き飛ばしのフレーム数
	float m_knockBackDownFrame = 0.0f;//吹き飛ばし後のダウン時間
	float m_airCount = 0.0f;//空中にいる時間//AirStayのときに使う
	float m_guardRimRate = 0.0f;//ガードのふちの光のかかり具合(0～1)
	float m_guardRimTimer = 0.0f;//ふちの光の明滅用
	float m_armorRate = 0.0f;//アーマーで黒く染まっている具合(0～1)
	bool m_isLifeZero = false;//体力が0になったか
	HitType m_hitType = HitType::None;//空中にいるかどうか

	//部位破壊したかどうか
	bool m_isPartBroken = false;
	int m_headBloodHandle = -1;//再生中の首の血
	int m_partBloodHandle = -1;//再生中の部位破壊の血
	//確殺・暗殺が始まったか(処刑済み)//アニメの終わりを待たずに対象から外すためのもの
	bool m_isExecuted = false;

	//死体の消去
	bool m_isVanishing = false;//消えている途中か
	bool m_isVanished = false;//消え終わったか

	//巡回ルートのデータ
	std::vector<PatrolPoint> m_patrolPoints;
	int m_currentPatrolIndex = -1;//現在の巡回ポイントのインデックス
	bool m_isPlayerFound = true;//プレイヤーを発見したか(一度見つけたらtrueのまま)//巡回・見張りで配置したときだけfalse
	std::string m_groupId;//同じグループの敵がプレイヤーを見つけたら一緒に気づく//空ならグループ無し


	//ガード
	GuardInfo m_guardInfo;

	//攻撃
	std::vector<EnemyAttackNode> m_attackList;//攻撃のデータ//要素の番号=攻撃のindex//各敵のコンストラクタでDataManagerから入れる
	int m_currentAttackIndex = 0;//今出している攻撃のindex//AttackPreで決めて、Attack・AttackEndでも同じものを使う

	//ステータス
	EnemyStatus m_status;//種類ごとのステータス//各敵のコンストラクタでInitializeStatusを呼んで入れる

	//性格
	std::string m_personalityName;
	EnemyAiType m_aiType = EnemyAiType::Normal;

	
	//頭
	bool m_isLookAtPlayer = false;//頭をプレイヤーの方に向けるか

	bool m_isDebugIdle = false;//デバッグ用//trueならIdleから他のStateに遷移しない
	bool m_isDebugIdleGlobal = false;//EnemyManagerのI(全部の敵をIdle)がオンか

	//デバッグウィンドウ
	bool m_isDebugStopAI = false;//trueならこの敵だけIdleから動かない(選んだ攻撃は出せる)
	bool m_isDebugLockHp = false;//trueなら毎フレームHPを最大に戻す
	bool m_isDebugSkipPre = false;//trueなら予備動作を飛ばして攻撃する
	bool m_isDebugLoopAttack = false;//trueならIdleに戻ってから選んだ攻撃をもう一度出す
	int m_debugSelectedAttack = 0;//ウィンドウで選んでいる攻撃のindex
	float m_debugLoopInterval = 60.0f;//繰り返すまでの間隔(実フレーム)
	float m_debugLoopTimer = 0.0f;//Idleに戻ってからの時間

	//トレーニング
	TrainingAi m_trainingAi = TrainingAi::Normal;
	bool m_isTrainingLockHp = false;//trueなら毎フレームHPを最大に戻す
	TrainingPartBreak m_trainingPartBreak = TrainingPartBreak::Normal;
	int m_trainingAttackTimer = 0;//Idleに戻ってからのフレーム(攻撃してくるとき)



	friend class EnemyIdle;
	friend class EnemyChase;
	friend class EnemyAttack;
	friend class EnemyAttackPre;
	friend class EnemyAttackEnd;
	friend class EnemyBack;
	friend class EnemyCaution;
	friend class EnemyPatrol;
	friend class EnemyGuard;
	friend class EnemyGuardBreak;
	friend class EnemyParry;
	friend class EnemyKnockBack;
	friend class EnemyKnockDown;
	friend class EnemyWeaponStolen;
	friend class EnemyAirStay;
	friend class EnemyAirFall;
	friend class EnemyHitDrop;
	friend class EnemyDie;
	friend class EnemyHitGround;
	friend class EnemyHitLargeHit;
	friend class EnemyHitAir;
	friend class EnemyAssasined;
	friend class EnemyAirAssasined;
	friend class EnemyPartBrokenKilled;
	friend class EnemyVanish;

};



