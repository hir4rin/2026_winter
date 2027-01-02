#pragma once
#include <unordered_map>
#include "Sound/SoundManager.h"
#include "Camera/CameraOption.h"
#include <memory>
#include <source_location>
#include <string>
#include <vector>

class BattleManager;
enum class StageType : int;
enum class EnemyType : int;


//非同期ロードリストの種類//ここ治す
enum class AsyncData : int
{
	//プレイヤー
	PlayerModel,
	PlayerWeaponModel,
	PlayerWingModel,
	PlayerEffectSkill,
	PlayerEffectSkill2 = 5,
	PlayerEffectSkill3,
	PlayerHitEffect,
	PlayerSwordHitEffect,
	PlayerSwordHitEffect2,
	PlayerDamageEffect,
	JumpAttackFootEffect,
	//敵
	EnemyModel,
	EnemyHitEffect,
	EnemyHitEffectUlt,
	EnemyPartLeftArmModel,//部位破壊で落ちる左腕
	EnemyPartHeadModel,//部位破壊で落ちる頭(ヘルメット)
	EnemySwordModel,//剣兵の剣(奪って投げる)
	EnemyGunnerModel,
	EnemyGunnerWeaponModel,//ガンナーの銃
	EnemyGunnerPartLeftArmModel,//ガンナーの部位破壊で落ちる左腕(盾なし)
	EnemyGunnerPartHeadModel,//ガンナーの部位破壊で落ちる頭(体と同じ色)
	EnemyBazookaWeaponModel,//バズーカ兵のRPG7
	//ボス
	BossModel,
	BossArmLModel,//背中の左腕(ボスのモデルから切り出したもの)
	BossArmRModel,//背中の右腕
	BossPirateSwordModel,//海賊のボスの剣(カトラス)
	KingmechModel,//新しいボス(Kingmech)//ToiletMech の頭をゴーレムの兜に替えたもの
	KingmechGatlingModel,//Kingmechの右腕のガトリング(切り落として投げ返す)
	ButcherModel,//中ボス(ButcherDemon)
	ButcherHammerModel,//中ボスの石のハンマー
	BossAttackHadouEffect,
	BossAttackFireEffect,
	BossSummonEffect,
	KingmechMissileWarningEffect,//ミサイルの雨の予告の円(45F)
	KingmechMissileFallEffect,//上から落ちてくるミサイル(15Fで着弾)
	KingmechMissileExplodeEffect,//ミサイルの爆発
	KingmechGatlingExplodeEffect,//投げ返したガトリングの爆発
	KingmechSweepWindEffect,//横なぎの風圧
	KingmechGroundPunchEffect,//地面パンチの衝撃
	KingmechDashTrailEffect,//ダッシュアタックの突進中の土煙
	KingmechDashImpactEffect,//ダッシュアタックのぶつかった衝撃
	KingmechEyeGlowEffect,//登場演出で目が光る(目1つぶん)
	KingmechDustEffect,//登場演出の土煙(起き上がる・吠える)
	EnemyBazookaMissileEffect,//バズーカ兵のミサイル弾(本体・炎・煙)
	//マスコット
	MascotModel,
	//ステージ
	TitleStageModel,
	StageModel,
	StageModelCollider,
	DemoStageModel,//デモステージ(UnityのDemoStageBuilderで生成)
	TrainStageModel,//列車ステージの見た目(tools/TrainStage で生成)
	TrainStageColModel,//列車ステージの当たり判定(箱だけの軽いモデル)
	TrainTunnelModel,//列車ステージで流し続けるトンネル(Z方向に13200でループする)
	TrainTrackModel,//トンネルの外の線路(トンネルと同じ位置・間隔で並べる。tools/TrainTunnel/build_track.py)
	CyberStageModel,//ステージ1の見た目(UnityのCyberStageToolで生成)
	CyberStageColModel,//ステージ1の当たり判定(箱だけの軽いモデル)
	TutorialStageModel,//チュートリアルのステージの見た目(UnityのTutorialStageToolで生成)
	TutorialStageColModel,//チュートリアルのステージの当たり判定
	TrainingRoomModel,//トレーニングルームの見た目(UnityのTrainingRoomToolで生成)
	TrainingRoomColModel,//トレーニングルームの当たり判定
	BossArenaModel,//強敵挑戦の屋上の見た目(UnityのBossArenaToolで生成)
	BossArenaColModel,//強敵挑戦の屋上の当たり判定
	BossArenaBackModel,//強敵挑戦の屋上のまわりの街(遠景)
	AreaWallEffect,
	WallBreakEffect,
	//スキル
	DebugGhostDashEffect,//強スキル1
	DebugGhostDash3DEffect,//強スキル2
	DebugGleamLight1Effect,//地上弱スキル1〜3段目
	DebugGleamLight2Effect,
	DebugGleamLight3Effect,
	GhostSkill3FallEffect,//スキル3の落下中の分身と残像//プレイヤーに追従させる
	GhostSkill3ImpactEffect,//スキル3の着地の分身と閃光
	GhostLaunchEffect,//スキル0(打ち上げ)の白い分身
	BloodWingEffect,//必殺技状態の黒い片翼//必殺技状態の間プレイヤーの背中に追従させる
	BloodWingActivateEffect,//必殺技状態に入るときの演出//血を背中に吸い込んで翼として弾ける
	PlayerCharmModel,//刀の柄頭に下げる房飾り
	PlayerUltWeaponModel,//必殺技(PlayerStateUlt)中だけ持たせる刀身の長い刀	//敵が斬られたときの血しぶき(3パターンからランダムで再生する)
	BloodHitEffect,//通常ヒットの血(横へ飛んで弧を描く)
	BloodHitEffectC,//低く左右に広がる扇形
	BloodHitEffectD,//低く片側へ流れる
	BloodAssassinEffect,//暗殺の血(2〜3回脈打つ)
	BloodKillEffect,//確殺の血(長く噴き続ける)
	BloodPartBreakEffect,//部位破壊の血(肩から噴いて滴り続ける)
	BloodUltEffect,//血殺・トドメの白い血
	UltBloodAbsorbEffect,//必殺技(LT2回)の溜めで周りの血を刀へ吸い込む
	GuardBreakFlashEffect,//ガードブレイクの紫の閃光
	GuardBreakShardsEffect,//ガードブレイクで飛び散るガラス片
	ArmorBreakFlashEffect,//アーマーが割れたときの白い閃光
	ArmorBreakShardsEffect,//アーマーが割れて飛び散る黒い破片
	HitWindEffect,//斬ったときの風(敵を巻く白い弧)
	SkillHitEffect,//スキル攻撃が当たったときの風(赤黒)
	JumpKickEffect,//地上からジャンプしたときの風の三日月と踏み跡の光
	RiseTakeoffEffect,//上昇攻撃の踏み切り(昇る風の三日月)
	DashStartEffect,//ダッシュの入りの風
	DashSparkleEffect,//ダッシュ中に肩の帯からこぼれる光の粒(ループ)
	CheckpointIdleEffect,//チェックポイントの待機(光の柱・鬼火・紋)
	CheckpointActivateEffect,//チェックポイントを踏んだ瞬間
	HealEffect,//回復したときに足元から昇る筆の螺旋
	ChargeChargeEffect,//溜め攻撃の溜め(赤黒の瘴気)
	ChargeSlash1Effect,//溜め攻撃の1段目
	ChargeSlash2Effect,//溜め攻撃の2段目
	ChargeChargingEffect,//溜め中(吸い込む)
	ChargeDoneEffect,//溜まった瞬間
	ChargeChargedEffect,//溜まった後
	//溜め中のエフェクトの案(F11 で切り替える)//並びは kChargeHoldNames と同じ
	ChargeHoldA2Effect,
	ChargeHoldA3Effect,
	ChargeHoldA4Effect,
	ChargeHoldA5Effect,
	ChargeHoldCEffect,
	ChargeHoldDEffect,
	ChargeHoldD2Effect,
	ChargeHoldD3Effect,
	ChargeHoldD4Effect,
	ChargeHoldD5Effect,
	ChargeHoldEEffect,
	ChargeHoldFEffect,
	ChargeHoldHEffect,
	ChargeHoldJEffect,
	ChargeHoldKEffect,
	ChargeHoldLEffect,
	Goal,
};

class System
{
private:
	//コンストラクタとデストラクタをプライベートにして、シングルトンパターンを実装
	System() = default;
	virtual ~System() = default;
	//コピーコンストラクタと代入演算子を削除して、シングルトンのインスタンスが複製されないようにする
	System(const System&) = delete;
	System& operator=(const System&) = delete;
public:
	//シングルトンインスタンスを取得
	static System& GetInstance()
	{
		static System instance;
		return instance;
	}

	/// <summary>
	/// 読み込んだモデル・エフェクトを解放する(DxLib_Endより前に呼ぶ)
	/// </summary>
	void Terminate();

	/// <summary>時間の流れを変える(変わったら、呼んだ場所を FrameProfiler に記録する)</summary>
	void SetTimeScale(float scale, std::source_location location = std::source_location::current());
	float GetTimeScale() const { return timeScale; }
	/// <summary>
	/// 時間の流れともとに戻るまでのフレーム数を設定する関数
	/// </summary>
	/// <param name="timescale">時間の流れ=通常時が1.0f</param>
	/// <param name="frames">通常時に戻るまでのframe数</param>
	void SetTimeScaleForFrames(float timescale, int frames, std::source_location location = std::source_location::current());

	/// <summary>
	/// どのステージでも使うもの(プレイヤー・エフェクト)を非同期で読み込む(起動時に1回)
	/// </summary>
	/// <note>戻った時点では読み込みが終わっていないので、IsLoading()がfalseになるまで待ってから使う</note>
	void LoadCommon();
	/// <summary>
	/// ステージのモデルと、そのステージの敵配置に出てくる敵を読み込む(前のステージの分は消す)
	/// </summary>
	/// <note>同じステージなら何もしない。同期で読むので終わるまで戻らない</note>
	void LoadStage(StageType type);
	/// <summary>
	/// LoadStage と同じものを読み始める(モデルは非同期、エフェクトは UpdateLoadStage で1つずつ同期)
	/// </summary>
	/// <note>同じステージなら何もしない(GetLoadStageRate は1)</note>
	void BeginLoadStage(StageType type, bool isAsync = true);
	/// <summary>
	/// BeginLoadStage の読み込みを進める。終わったら true
	/// </summary>
	/// <param name="budgetMs">この呼び出しで使ってよい時間(ミリ秒)</param>
	bool UpdateLoadStage(float budgetMs);
	//ステージの読み込みの進み具合(0〜1)
	float GetLoadStageRate() const;
	int GetHandle(AsyncData key) { return m_asyncHandles[key]; }

	//溜め中のエフェクトの種類//0 は A(赤黒の瘴気)
	static constexpr int kChargeHoldTypeNum = 17;
	int GetChargeHoldType() const { return m_chargeHoldType; }
	const char* GetChargeHoldName() const;
	AsyncData GetChargeHoldEffectKey() const;

	void Update();
	//バトルマネージャー
	void SetBattleMgr(std::weak_ptr<BattleManager> mgr) { m_battleMgr = mgr; }
	bool HasBattleMgr()const { return !m_battleMgr.expired(); }
	std::shared_ptr<BattleManager> GetBattleMgr();

	SoundManager& GetSoundManager() { return m_soundManager; }

	//カメラ設定(ポーズで変える)
	CameraOption& GetCameraOption() { return m_cameraOption; }

private:
	//時間の管理
	float timeScale = 1.0f;//時間のスケール//1.0fなら通常の時間の流れ//0.5fなら半分の速さ//2.0fなら2倍の速さ

	//いじった時間をもとに戻すためのフレーム
	int m_frameCount = -1;//フレームカウント//ゲームが開始してからのフレーム数//0から始まる

	std::weak_ptr<BattleManager> m_battleMgr;//バトルマネージャー

	std::unordered_map<AsyncData, int> m_asyncHandles; //非同期ロードのハンドルを保持するマップ

	int m_chargeHoldType = 0;//溜め中のエフェクトの案

	//ステージ用に読むもの(まだ読んでいなければ読み、ReleaseStage で消す)
	void LoadStageModel(AsyncData key, const std::string& path);
	void LoadStageEffect(AsyncData key, const std::string& path);
	void LoadEnemy(EnemyType type);
	void ReleaseStage();
	std::vector<AsyncData> m_stageModels;
	std::vector<AsyncData> m_stageEffects;
	int m_loadedStage = -1;//読み込んであるステージ(StageType)。-1は無し
	std::vector<std::pair<AsyncData, std::string>> m_pendingEffects;//これから読むエフェクト(UpdateLoadStage で1つずつ)
	int m_loadTotal = 0;//BeginLoadStage で読むものの数(モデル＋エフェクト)

	SoundManager m_soundManager;//サウンドマネージャー//GetSoundManager()経由でPlayBgm等を呼ぶ
	CameraOption m_cameraOption;//ゲームを閉じるまで覚えておく
};

