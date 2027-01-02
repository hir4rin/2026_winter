#include "SoundManager.h"
#include "DxLib.h"
#include <cassert>
#include <algorithm>


namespace
{
    //音量変換
    constexpr int kVolumeMax = 255;
    constexpr int kDisplayMax = 100;

    //BGM音量倍率(マスター音量に対する倍率。バランス調整はここを変更する)
    constexpr float kTitleBGMVolumeRate = 1.0f;
    constexpr float kStageSelectBGMVolumeRate = 1.0f;
    constexpr float kStageBGMVolumeRate = 1.0f;
    constexpr float kBossBGMVolumeRate = 1.0f;
    constexpr float kResultBGMVolumeRate = 1.0f;
    constexpr float kGameOverBGMVolumeRate = 1.0f;
    constexpr float kEndingBGMVolumeRate = 1.0f;
    constexpr int kEndingBgmStartMs = 75000;//列車のエンディングは盛り上がり(79秒)の4秒前から//霧が半分晴れる所で盛り上がる

    //プレイヤーのSEの音量倍率(マスター音量に対する倍率)
    constexpr float kSwingSEVolumeRate = 1.5f;
    constexpr float kHitSEVolumeRate = 1.5f;
    constexpr float kHeavyHitSEVolumeRate = 1.5f;
    constexpr float kSkillHitSEVolumeRate = 1.5f;
    constexpr float kSkillStartSEVolumeRate = 1.5f;
    constexpr float kKickUpSEVolumeRate = 1.5f;
    constexpr float kHeavyLandingSEVolumeRate = 1.5f;
    constexpr float kChargeSwingSEVolumeRate = 1.5f;
    constexpr float kChargeWaveSEVolumeRate = 1.5f;
    constexpr float kFootstepSEVolumeRate = 1.0f;
    constexpr float kJumpSEVolumeRate = 1.3f;
    constexpr float kLandSEVolumeRate = 1.2f;
    constexpr float kWallKickSEVolumeRate = 1.5f;
    constexpr float kDieSEVolumeRate = 1.5f;
    constexpr float kHeartBeatSEVolumeRate = 1.0f;
    constexpr float kHealSEVolumeRate = 1.5f;
    constexpr float kGuardSEVolumeRate = 1.5f;
    constexpr float kPartBrokenSEVolumeRate = 1.5f;//確殺

    //UIのSEの音量倍率
    constexpr float kMenuSEVolumeRate = 1.0f;
    constexpr float kCheckpointSEVolumeRate = 1.5f;
    constexpr float kTitleSEVolumeRate = 1.5f;
    constexpr float kTitleFireSEVolumeRate = 0.8f;
    constexpr float kTitleWindSEVolumeRate = 0.7f;
    constexpr float kFallWindSEVolumeRate = 0.8f;//登場・エンディングの風
    constexpr float kFallRushSEVolumeRate = 0.7f;//落下中
    constexpr float kFinisherSEVolumeRate = 1.0f;//Kingmech のトドメ
    constexpr float kBossSEVolumeRate = 1.0f;//Kingmech の技など
    constexpr float kGunSEVolumeRate = 1.0f;//銃兵
    constexpr float kGunHitWallSEVolumeRate = 0.6f;//弾が壁に当たる//3発続くので小さめ
    constexpr float kResultSEVolumeRate = 1.2f;
    constexpr float kRankSEVolumeRate = 1.5f;

    //SE音量倍率(マスター音量に対する倍率。バランス調整はここを変更する)
    constexpr float kCameraSyatterSEVolumeRate = 1.5f;
    constexpr float kMascotHitSEVolumeRate = 1.5f;
    constexpr float kAwayMascotSEVolumeRate = 1.5f;
    constexpr float kWallBreakSEVolumeRate = 1.5f;
    constexpr float kGameClearSEVolumeRate = 1.5f;

    constexpr float kPlayerVoiceVolumeRate = 2.0f;
    constexpr int kExecuteVoiceNum = 5;//暗殺・確殺のボイス(Execute0〜4.wav)
    constexpr int kExecuteVoiceRate = 50;//流す確率(%)
    constexpr int kAttackVoiceNum = 2;//攻撃のボイス(Attack0〜1.wav)
    constexpr float kAttackVoiceVolumeRate = 2.0f;//攻撃・被弾のボイスはほかのボイスより大きく
    constexpr int kAttackVoiceRate = 40;//流す確率(%)
    constexpr int kVoiceCoolFrame = 27;//ボイスを鳴らしてから次の攻撃ボイスまであけるフレーム

    //敵(雑魚)のボイス
    constexpr float kEnemyVoiceVolumeRate = 1.5f;
    constexpr int kEnemyVoiceCoolFrame = 40;//ボイスを鳴らしてから次までのフレーム(敵全体で共通)
    constexpr int kEnemyVoiceBufferNum = 2;//同じ声を重ねて鳴らせる数

    constexpr float kButcherVoiceVolumeRate = 1.5f;//中ボス

    //ボスのボイス
    constexpr float kBossHadouVoiceVolumeRate = 1.5f;
    constexpr float kBossFireToarchVoiceVolumeRate = 1.5f;
    constexpr float kBossSummonVoiceVolumeRate = 1.5f;
    constexpr float kBossLastVoiceVolumeRate = 1.5f;

    //同じSEを重ねて鳴らせる数
    constexpr int kSEBufferNum = 3;
}

//敵(雑魚)のボイス
const SoundManager::EnemyVoiceInfo SoundManager::kEnemyVoiceInfos[static_cast<int>(EnemyVoice::Num)] = {//EnemyVoiceの順
    { "EnemyDie", 2, 70, 1 },
    { "EnemyBlow", 1, 50, 2 },
    { "EnemyFind", 2, 100, 3 },
    { "EnemyAttack", 2, 50, 3 },
    { "EnemyDamage", 2, 25, 4 },
};

void SoundManager::Init()
{
	//BGM(as_〜=audiostock、maou_〜=魔王魂)。メモリに展開せずファイルから流す
	struct BgmEntry
	{
		const char* name;
		const char* file;
		float rate;
		bool isLoop;
		int startMs = 0;//流し始める位置(ループもここに戻る)
	};
	const BgmEntry bgms[] = {
		{ "Title", "as_title_piano_1083450.ogg", kTitleBGMVolumeRate, true },//ロゴを斬るまで
		{ "TitleAfter", "as_title_taiko_1285588.ogg", kTitleBGMVolumeRate, true },//斬った後
		{ "StageSelect", "as_select_1134207.ogg", kStageSelectBGMVolumeRate, true },
		{ "Stage_Cyber", "as_stage_cyber_1572206.ogg", kStageBGMVolumeRate, true },
		{ "Stage_Train", "as_stage_train_1191122.ogg", kStageBGMVolumeRate, true },
		{ "Stage_Tutorial", "as_stage_tutorial_849928.ogg", kStageBGMVolumeRate, true },
		{ "Stage_Demo", "maou_bgm_neorock50.mp3", kStageBGMVolumeRate, true },
		{ "Stage_Test", "maou_loop_bgm_cyber39.mp3", kStageBGMVolumeRate, true },
		{ "Stage_Training", "as_select_1134207.ogg", kStageBGMVolumeRate, true },
		{ "Boss", "as_boss_kingmech_152401.ogg", kBossBGMVolumeRate, true },
		{ "MidBossMovie", "as_midboss_movie_1198157.ogg", kBossBGMVolumeRate, true },//中ボスの登場ムービー(鬼が吠えるまで)
		{ "MidBoss", "as_midboss_909596.ogg", kBossBGMVolumeRate, true },//中ボス戦
		{ "GameOver", "as_gameover_832333.ogg", kGameOverBGMVolumeRate, false },//ジングル
		{ "Result", "as_result_174765.ogg", kResultBGMVolumeRate, true },
		{ "SadPiano", "maou_bgm_piano12.mp3", kGameOverBGMVolumeRate, true },//使う場面は未定
		{ "Ending", "as_ending_1654703.ogg", kEndingBGMVolumeRate, true, kEndingBgmStartMs },//列車のエンディング
	};
	SetCreateSoundDataType(DX_SOUNDDATATYPE_FILE);
	for (const auto& bgm : bgms)
	{
		const std::string path = std::string("data/Sound/BGM/") + bgm.file;
		const int handle = LoadSoundMem(path.c_str());//無ければ-1(鳴らさないだけ)
		m_sounds[bgm.name] = handle;
		m_soundVolumes[bgm.name] = static_cast<int>(m_masterVolume * bgm.rate);
		m_bgmRates[bgm.name] = bgm.rate;
		m_bgmLoops[bgm.name] = bgm.isLoop;
		m_bgmStartMs[bgm.name] = bgm.startMs;
		if (handle >= 0) ChangeVolumeSoundMem(m_soundVolumes[bgm.name], handle);
	}
	SetCreateSoundDataType(DX_SOUNDDATATYPE_MEMNOPRESS);

	//SEの読み込み(プレイヤー)。名前はComboChain01.csvのseNameなどで使う
	struct SeEntry
	{
		const char* name;
		const char* file;
		float rate;
	};
	const SeEntry playerSes[] = {
		{ "AttackSwordAirSE", "sword_air.mp3", kSwingSEVolumeRate },//振り
		{ "SkillStart", "SkillStart.wav", kSkillStartSEVolumeRate },//スキルを出した瞬間
		{ "KickAirSE", "KickUp.wav", kKickUpSEVolumeRate },//蹴りの振り
		{ "HitSlash", "HitSlash.wav", kHitSEVolumeRate },
		{ "KessatsuHit", "KessatsuHit.wav", kHitSEVolumeRate },//血殺・真血殺が当たった
		{ "HitBlood", "HitBlood.wav", kHeavyHitSEVolumeRate },
		{ "HitSkill", "HitSkill.wav", kSkillHitSEVolumeRate },//スキル攻撃のヒット//無ければHitSlash
		{ "HeavyLanding", "HeavyLanding.wav", kHeavyLandingSEVolumeRate },
		{ "ChargeSwing", "ChargeSwing.wav", kChargeSwingSEVolumeRate },
		{ "ChargeWave", "ChargeWave.wav", kChargeWaveSEVolumeRate },
		{ "Footstep", "Footstep.wav", kFootstepSEVolumeRate },
		{ "FootstepFast", "FootstepFast.wav", kFootstepSEVolumeRate },
		{ "Jump", "Jump.wav", kJumpSEVolumeRate },
		{ "Land", "Land.wav", kLandSEVolumeRate },
		{ "WallKick", "WallKick.wav", kWallKickSEVolumeRate },
		{ "Die", "Die.wav", kDieSEVolumeRate },
		{ "HeartBeat", "HeartBeat.wav", kHeartBeatSEVolumeRate },
		{ "Heal", "Heal.wav", kHealSEVolumeRate },
		{ "GuardHit", "ガードヒットse.mp3", kGuardSEVolumeRate },//敵にガードされた(2つを交互に)
		{ "GuardHit2", "ガードヒットse (2).mp3", kGuardSEVolumeRate },
		{ "GuardParry", "ガード弾きse.mp3", kGuardSEVolumeRate },//敵に弾かれた・ガードを割った
		{ "PartBrokenReady", "PartBrokenReady.wav", kPartBrokenSEVolumeRate },//確殺に入った瞬間
		{ "ExecutePress", "ExecutePress.wav", kPartBrokenSEVolumeRate },//暗殺・確殺で Y を押した瞬間
		{ "AirAssasinLeap", "AirAssasinLeap.wav", kPartBrokenSEVolumeRate },//空中暗殺 敵へ飛びつく
		{ "AirAssasinGrab", "AirAssasinGrab.wav", kPartBrokenSEVolumeRate },//空中暗殺 敵に取りつく
		{ "AirAssasinKill", "AirAssasinKill.wav", kPartBrokenSEVolumeRate },//空中暗殺 首を落とす
		{ "PartBreak", "PartBreak.wav", kHeavyHitSEVolumeRate },//部位破壊
		{ "UltAbsorb", "UltAbsorb.wav", kSkillStartSEVolumeRate },//必殺技の発動 血を吸い込む(0.67秒で落ちる)
		{ "UltBurst", "UltBurst.wav", kSkillStartSEVolumeRate },//必殺技の発動 弾ける(音が大きくなるまで約0.2秒)
		{ "UltWing", "UltWing.wav", kSkillStartSEVolumeRate },//必殺技の発動 翼が出る
		{ "UltChargeAbsorb", "UltChargeAbsorb.wav", kSkillStartSEVolumeRate },//真血殺の溜め
		{ "UltChargeBlade", "UltChargeBlade.wav", kSkillStartSEVolumeRate },//真血殺 刀が伸びる
		{ "PartBrokenStab", "PartBrokenStab.wav", kPartBrokenSEVolumeRate },//確殺A 突き刺す
		{ "PartBrokenDash", "PartBrokenDash.wav", kPartBrokenSEVolumeRate },//確殺B 駆け抜ける
		{ "PartBrokenHead", "PartBrokenHead.wav", kPartBrokenSEVolumeRate },//確殺 首が飛ぶ
		{ "PartBrokenEndSwing", "PartBrokenEndSwing.wav", kPartBrokenSEVolumeRate },//確殺B 最後の振り直し
		{ "FallRush", "FallRush.wav", kFallRushSEVolumeRate },//登場・エンディングの落下中(tools/SePrep/MakeFallSe.sh)
		{ "FinisherPowerDown", "FinisherPowerDown.wav", kFinisherSEVolumeRate },//トドメ 膝をつく
		{ "FinisherCharge", "FinisherCharge.wav", kFinisherSEVolumeRate },//トドメ 構えて溜める
		{ "FinisherJump", "FinisherJump.wav", kFinisherSEVolumeRate },//トドメ 跳ぶ
		{ "FinisherSplit", "FinisherSplit.wav", kFinisherSEVolumeRate },//トドメ 左右に分かれる
		{ "FinisherSlash", "FinisherSlash.wav", kFinisherSEVolumeRate },//トドメ 着地して斬る
	};
	for (const auto& se : playerSes)
	{
		const std::string path = std::string("data/Sound/SE/Player/") + se.file;
		m_sounds[se.name] = LoadSoundMem(path.c_str(), kSEBufferNum);//無ければ-1(鳴らさないだけ)
		m_seRates[se.name] = se.rate;
	}

	//SEの読み込み(UI)。tools/SePrep/PrepUiSe.sh で作る
	const SeEntry uiSes[] = {
		{ "Cursor", "Cursor.wav", kMenuSEVolumeRate },//カーソル移動
		{ "Decide", "Decide.wav", kMenuSEVolumeRate },//決定
		{ "Cancel", "Cancel.wav", kMenuSEVolumeRate },//戻る
		{ "PauseOpen", "PauseOpen.wav", kMenuSEVolumeRate },
		{ "PauseClose", "PauseClose.wav", kMenuSEVolumeRate },
		{ "ValueChange", "ValueChange.wav", kMenuSEVolumeRate },//値を左右で変える
		{ "Buzzer", "Buzzer.wav", kMenuSEVolumeRate },//選べない
		{ "ImageSwitch", "ImageSwitch.wav", kMenuSEVolumeRate },//ステージセレクトの画像
		{ "PageTurn", "PageTurn.wav", kMenuSEVolumeRate },//チュートリアル
		{ "GaugeFull", "GaugeFull.wav", kMenuSEVolumeRate },//スキル・必殺技がたまった
		{ "Checkpoint", "Checkpoint.wav", kCheckpointSEVolumeRate },//チェックポイントを踏んだ
		{ "TitleSlash", "TitleSlash.wav", kTitleSEVolumeRate },//ロゴを斬る
		{ "TitlePress", "TitlePress.wav", kTitleSEVolumeRate },
		{ "ResultBrush", "ResultBrush.wav", kResultSEVolumeRate },//総合が出る
		{ "ResultWrite", "ResultWrite.wav", kResultSEVolumeRate },//項目が出る
		{ "ResultCount", "ResultCount.wav", kResultSEVolumeRate },//数字が止まる
		{ "RankDrum", "RankDrum.wav", kRankSEVolumeRate },//ランクの紋章
		{ "RankS", "RankS.wav", kRankSEVolumeRate },//S以上で重ねる
		{ "GameOver", "GameOver.wav", kMenuSEVolumeRate },
	};
	for (const auto& se : uiSes)
	{
		const std::string path = std::string("data/Sound/SE/UI/") + se.file;
		m_sounds[se.name] = LoadSoundMem(path.c_str(), kSEBufferNum);//無ければ-1(鳴らさないだけ)
		m_seRates[se.name] = se.rate;
	}

	//SEの読み込み(ボス Kingmech)。候補は tools/AudiostockSearch/boss_se.html
	const SeEntry bossSes[] = {
		{ "BossBoot", "BossBoot.wav", kBossSEVolumeRate },//登場 目が光る
		{ "BossRoar", "BossRoar.wav", kBossSEVolumeRate },//登場の咆哮・技6
		{ "BossStep", "BossStep.wav", kBossSEVolumeRate },//中ボスの足音
		{ "BossSwing", "BossSwing.wav", kBossSEVolumeRate },//技0 横なぎ(攻撃CSV)
		{ "BossStomp", "BossStomp.wav", kBossSEVolumeRate },//技2 踏みつけ(攻撃CSV)
		{ "BossPunch", "BossPunch.wav", kBossSEVolumeRate },//技3 地面パンチ(攻撃CSV)
		{ "BossDash", "BossDash.wav", kBossSEVolumeRate },//技4 走り出しの噴射
		{ "BossDashHit", "BossDashHit.wav", kBossSEVolumeRate },//技4 ぶつかる(攻撃CSV)
		{ "BossMissileLaunch", "BossMissileLaunch.wav", kBossSEVolumeRate },//ミサイルを撃つ
		{ "BossMissileWarn", "BossMissileWarn.wav", kBossSEVolumeRate },//予告の円
		{ "BossMissileFall", "BossMissileFall.wav", kBossSEVolumeRate },//落ちてくる
		{ "BossExplode", "BossExplode.wav", kBossSEVolumeRate },//ミサイルの着弾
		{ "BossGatlingExplode", "BossGatlingExplode.wav", kBossSEVolumeRate },//投げ返したガトリングの爆発
		{ "BossGatlingSupply", "BossGatlingSupply.wav", kBossSEVolumeRate },//ガトリングが付く
	};
	for (const auto& se : bossSes)
	{
		const std::string path = std::string("data/Sound/SE/Boss/") + se.file;
		m_sounds[se.name] = LoadSoundMem(path.c_str(), kSEBufferNum);//無ければ-1(鳴らさないだけ)
		m_seRates[se.name] = se.rate;
	}
	//SEの読み込み(銃兵)。候補は tools/AudiostockSearch/gunner_se.html
	const SeEntry gunnerSes[] = {
		{ "GunReady", "GunReady.wav", kGunSEVolumeRate },//構えて狙い始める
		{ "GunLock", "GunLock.wav", kGunSEVolumeRate },//狙いが固定された(避ける合図)
		{ "GunShot", "GunShot.wav", kGunSEVolumeRate },//撃つ
		{ "GunReload", "GunReload.wav", kGunSEVolumeRate },//リロード(攻撃CSV)
		{ "GunHitWall", "GunHitWall.wav", kGunHitWallSEVolumeRate },//弾が壁に当たる
		{ "GunPunch", "GunPunch.wav", kGunSEVolumeRate },//銃床打ちの振り(攻撃CSV)
	};
	for (const auto& se : gunnerSes)
	{
		const std::string path = std::string("data/Sound/SE/Enemy/") + se.file;
		m_sounds[se.name] = LoadSoundMem(path.c_str(), kSEBufferNum);//無ければ-1(鳴らさないだけ)
		m_seRates[se.name] = se.rate;
	}
	//プレイヤーのボイス
	m_sounds["VoiceMissionContinue"] = LoadSoundMem("data/Sound/SE/Voice/MissionContinue.wav", 1);
	m_seRates["VoiceMissionContinue"] = kPlayerVoiceVolumeRate;
	m_sounds["VoiceMissionStart"] = LoadSoundMem("data/Sound/SE/Voice/MissionStart.wav", 1);//チャプター0の始まり
	m_seRates["VoiceMissionStart"] = kPlayerVoiceVolumeRate;
	m_sounds["VoiceUltStart"] = LoadSoundMem("data/Sound/SE/Voice/UltStart.wav", 1);//真血殺(「ぜんぶ　きる」)
	m_seRates["VoiceUltStart"] = kPlayerVoiceVolumeRate;
	//暗殺・確殺(うつくしい / きれいだ / さくら、ちる / 終わりだ / ちれ)
	for (int i = 0; i < kExecuteVoiceNum; ++i)
	{
		const std::string name = "VoiceExecute" + std::to_string(i);
		m_sounds[name] = LoadSoundMem(("data/Sound/SE/Voice/Execute" + std::to_string(i) + ".wav").c_str(), 1);
		m_seRates[name] = kPlayerVoiceVolumeRate;
	}
	//攻撃(ふっ / はっ)
	for (int i = 0; i < kAttackVoiceNum; ++i)
	{
		const std::string name = "VoiceAttack" + std::to_string(i);
		m_sounds[name] = LoadSoundMem(("data/Sound/SE/Voice/Attack" + std::to_string(i) + ".wav").c_str(), 1);
		m_seRates[name] = kAttackVoiceVolumeRate;
	}
	//被弾
	m_sounds["VoiceDamage"] = LoadSoundMem("data/Sound/SE/Voice/Damage.wav", 1);
	m_seRates["VoiceDamage"] = kAttackVoiceVolumeRate;
	//敵(雑魚)
	for (const auto& info : kEnemyVoiceInfos)
	{
		for (int i = 0; i < info.num; ++i)
		{
			const std::string file = info.name + std::to_string(i);
			m_sounds["Voice" + file] = LoadSoundMem(("data/Sound/SE/Voice/" + file + ".wav").c_str(), kEnemyVoiceBufferNum);
			m_seRates["Voice" + file] = kEnemyVoiceVolumeRate;
		}
	}
	//中ボス(BossEnemyButcher)
	const std::vector<std::string> butcherVoices = { "ButcherRoar", "ButcherGrowl", "ButcherDie" };
	for (const auto& file : butcherVoices)
	{
		m_sounds["Voice" + file] = LoadSoundMem(("data/Sound/SE/Voice/" + file + ".wav").c_str(), 1);
		m_seRates["Voice" + file] = kButcherVoiceVolumeRate;
	}
	//ウミの無線(列車のエンディング)
	m_sounds["VoiceUmiAmbush"] = LoadSoundMem("data/Sound/SE/Voice/UmiAmbush.wav", 1);
	m_seRates["VoiceUmiAmbush"] = kPlayerVoiceVolumeRate;
	m_sounds["VoiceUmiBeat"] = LoadSoundMem("data/Sound/SE/Voice/UmiBeat.wav", 1);
	m_seRates["VoiceUmiBeat"] = kPlayerVoiceVolumeRate;

	//焚き火・風は長いので1つだけ
	m_sounds["TitleFire"] = LoadSoundMem("data/Sound/SE/UI/TitleFire.wav", 1);
	m_seRates["TitleFire"] = kTitleFireSEVolumeRate;
	m_sounds["TitleWind"] = LoadSoundMem("data/Sound/SE/UI/TitleWind.wav", 1);
	m_seRates["TitleWind"] = kTitleWindSEVolumeRate;
	//登場・エンディングの風(タイトルと同じ音。タイトルの止める処理とぶつからないように別に読む)
	m_sounds["FallWind"] = LoadSoundMem("data/Sound/SE/UI/TitleWind.wav", 1);
	m_seRates["FallWind"] = kFallWindSEVolumeRate;

	//SEの読み込み(システム)
	m_sounds["CameraSyatterSE"] = LoadSoundMem("data/Sound/SE/System/CameraSyatterSE.mp3");
	m_sounds["MascotHitSE"] = LoadSoundMem("data/Sound/SE/System/MascotHitSE.mp3");
	m_sounds["AwayMascotSE"] = LoadSoundMem("data/Sound/SE/System/AwayMascotSE.mp3");
	m_sounds["WallBreakSE"] = LoadSoundMem("data/Sound/SE/System/WallBreakSE.mp3");
	m_sounds["GameClearSE"] = LoadSoundMem("data/Sound/SE/System/GameClearSE.mp3");

	//SEの読み込み(ボスのボイス)
	m_sounds["BossHadouVoice"] = LoadSoundMem("data/Sound/SE/BossEnemy/BossHadouVoice.mp3");
	m_sounds["BossFireToarchVoice"] = LoadSoundMem("data/Sound/SE/BossEnemy/BossFireToarchVoice.mp3");
	m_sounds["BossSummonVoice"] = LoadSoundMem("data/Sound/SE/BossEnemy/BossSummon.mp3");
	m_sounds["BossLastVoice"] = LoadSoundMem("data/Sound/SE/BossEnemy/BossLastVoice.mp3");

	//音量の設定
	m_seRates["CameraSyatterSE"] = kCameraSyatterSEVolumeRate;
	m_seRates["MascotHitSE"] = kMascotHitSEVolumeRate;
	m_seRates["AwayMascotSE"] = kAwayMascotSEVolumeRate;
	m_seRates["WallBreakSE"] = kWallBreakSEVolumeRate;
	m_seRates["GameClearSE"] = kGameClearSEVolumeRate;
	m_seRates["BossHadouVoice"] = kBossHadouVoiceVolumeRate;
	m_seRates["BossFireToarchVoice"] = kBossFireToarchVoiceVolumeRate;
	m_seRates["BossSummonVoice"] = kBossSummonVoiceVolumeRate;
	m_seRates["BossLastVoice"] = kBossLastVoiceVolumeRate;

	//SEのリスト
	const std::vector<std::string> seNames = {
		"CameraSyatterSE",
		"MascotHitSE",
		"AwayMascotSE",
		"WallBreakSE",
		"GameClearSE",
		"BossHadouVoice",
		"BossFireToarchVoice",
		"BossSummonVoice",
		"BossLastVoice"
	};

	//SEの音量設定
	for (const auto& key : seNames)
	{
		ChangeVolumeSoundMem(CalcSeVolume(key), m_sounds[key]);
	}
}

void SoundManager::PlaySE(const std::string& name)
{
    auto it = m_sounds.find(name);
    if (it == m_sounds.end() || it->second < 0) return;

    //バッファが複数あるので、鳴っている途中でも重ねて鳴る
    ChangeVolumeSoundMem(ApplyMute(CalcSeVolume(name)), it->second);
    PlaySoundMem(it->second, DX_PLAYTYPE_BACK);


 
}

void SoundManager::PlayExecuteVoice()
{
	if (GetRand(99) >= kExecuteVoiceRate)return;
	PlaySE("VoiceExecute" + std::to_string(GetRand(kExecuteVoiceNum - 1)));
	m_voiceCoolFrame = kVoiceCoolFrame;
}

void SoundManager::PlayAttackVoice()
{
	if (m_voiceCoolFrame > 0)return;
	if (GetRand(99) >= kAttackVoiceRate)return;
	PlaySE("VoiceAttack" + std::to_string(GetRand(kAttackVoiceNum - 1)));
	m_voiceCoolFrame = kVoiceCoolFrame;
}

void SoundManager::PlayDamageVoice()
{
	PlaySE("VoiceDamage");
	m_voiceCoolFrame = kVoiceCoolFrame;
}

void SoundManager::PlayEnemyVoice(EnemyVoice voice)
{
	const auto& info = kEnemyVoiceInfos[static_cast<int>(voice)];
	//間隔中は、前の声より優先が上のときだけ
	if (m_enemyVoiceCoolFrame > 0 && info.priority >= m_enemyVoicePriority)return;
	if (GetRand(99) >= info.rate)return;
	PlaySE("Voice" + (info.name + std::to_string(GetRand(info.num - 1))));
	m_enemyVoiceCoolFrame = kEnemyVoiceCoolFrame;
	m_enemyVoicePriority = info.priority;
}

bool SoundManager::HasSE(const std::string& name)const
{
	auto it = m_sounds.find(name);
	if (it == m_sounds.end())return false;
	return it->second >= 0;
}

void SoundManager::PlayBgm(const std::string& name)
{
    //同じ曲が鳴っていれば鳴らし直さない(シーンを作り直しても続けて流れる)
    if (name == m_currentBgmName && m_currentBgm != -1 && CheckSoundMem(m_currentBgm) == 1) return;

    StopBgm();
    auto it = m_sounds.find(name);
    if (it == m_sounds.end() || it->second < 0) return;//ファイルが無ければ無音

    m_currentBgm = it->second;
    m_currentBgmName = name;
    //フェードアウト中の同じ曲は、フェードをやめて鳴らし直す
    std::erase_if(m_seFades, [this](const SeFade& f) { return f.handle == m_currentBgm; });
    ChangeVolumeSoundMem(ApplyMute(CalcBgmVolume(name)), m_currentBgm);
    //途中から流す曲は位置を決めてから鳴らす(頭に戻さない)
    const int startMs = m_bgmStartMs[name];
    SetSoundCurrentTime(startMs, m_currentBgm);
    if (m_bgmLoops[name])
    {
        if (startMs > 0)
        {
            SetLoopPosSoundMem(startMs, m_currentBgm);
        }
        PlaySoundMem(m_currentBgm, DX_PLAYTYPE_LOOP, FALSE);
    }
    else
    {
        PlaySoundMem(m_currentBgm, DX_PLAYTYPE_BACK, FALSE);
    }
}

void SoundManager::ChangeBgm(const std::string& name, int fadeFrames)
{
    if (name == m_currentBgmName && m_currentBgm != -1 && CheckSoundMem(m_currentBgm) == 1) return;
    FadeOutBgm(fadeFrames);
    PlayBgm(name);
}
void SoundManager::PlaySELoop(const std::string& name)
{
	auto it = m_sounds.find(name);
	if (it == m_sounds.end() || it->second < 0) return;
	//すでに再生中なら、再生しない
	if (CheckSoundMem(it->second) == 1)return;
	ChangeVolumeSoundMem(ApplyMute(CalcSeVolume(name)), it->second);
	PlaySoundMem(it->second, DX_PLAYTYPE_LOOP);
}

void SoundManager::StopBgm()
{
    if (m_currentBgm != -1)
    {
        StopSoundMem(m_currentBgm);
        m_currentBgm = -1;
    }
    m_currentBgmName.clear();
}

void SoundManager::FadeOutBgm(int frames)
{
	if (m_currentBgm == -1)return;
	if (CheckSoundMem(m_currentBgm) == 0)return;//鳴っていないなら何もしない

	SeFade fade;
	fade.handle = m_currentBgm;
	fade.startVolume = ApplyMute(CalcBgmVolume(m_currentBgmName));
	fade.elapsedFrame = 0;
	fade.totalFrame = frames > 0 ? frames : 1;
	m_seFades.push_back(fade);

	//フェード側の管理に移すので、現在のBGMハンドルとしては扱わない(直後にPlayBgmで別のBGMを重ねて再生できる)
	m_currentBgm = -1;
	m_currentBgmName.clear();
}

void SoundManager::StopSE(const std::string& name)
{
    auto it = m_sounds.find(name);
    if (it == m_sounds.end()) return;
    StopSoundMem(it->second);
}

void SoundManager::FadeOutSE(const std::string& name, int frames)
{
	auto it = m_sounds.find(name);
	if (it == m_sounds.end()) return;
	int handle = it->second;
	if (CheckSoundMem(handle) == 0)return;//鳴っていないなら何もしない

	SeFade fade;
	fade.handle = handle;
	fade.startVolume = ApplyMute(CalcSeVolume(name));//現在設定されている音量から下げていく
	fade.elapsedFrame = 0;
	fade.totalFrame = frames > 0 ? frames : 1;
	m_seFades.push_back(fade);
}

void SoundManager::Update()
{
	if (m_voiceCoolFrame > 0)--m_voiceCoolFrame;
	if (m_enemyVoiceCoolFrame > 0)--m_enemyVoiceCoolFrame;

	//フェードアウト中のSEの音量を毎フレーム下げていく
	for (auto it = m_seFades.begin(); it != m_seFades.end();)
	{
		it->elapsedFrame++;
		float t = static_cast<float>(it->elapsedFrame) / it->totalFrame;
		if (t >= 1.0f)
		{
			StopSoundMem(it->handle);
			it = m_seFades.erase(it);
		}
		else
		{
			int volume = static_cast<int>(it->startVolume * (1.0f - t));
			ChangeVolumeSoundMem(ApplyMute(volume), it->handle);
			++it;
		}
	}
}

void SoundManager::SetBgmLevel(int level)
{
    m_bgmLevel = std::clamp(level, 0, kVolumeLevelMax);
    m_masterVolume = CalcMasterVolume(kDefaultBgmVolume, m_bgmLevel);
    if (m_currentBgm != -1) ChangeVolumeSoundMem(ApplyMute(CalcBgmVolume(m_currentBgmName)), m_currentBgm);
}

void SoundManager::SetSELevel(int level)
{
    m_seLevel = std::clamp(level, 0, kVolumeLevelMax);
    m_masterVolume2 = CalcMasterVolume(kDefaultSEVolume, m_seLevel);
    ApplyPlayingSeVolume();
}

void SoundManager::SetVoiceLevel(int level)
{
    m_voiceLevel = std::clamp(level, 0, kVolumeLevelMax);
    m_voiceVolume = CalcMasterVolume(kDefaultSEVolume, m_voiceLevel);
    ApplyPlayingSeVolume();
}

void SoundManager::ApplyPlayingSeVolume()
{
    //鳴っているSE(ループの足音など)にもすぐ反映
    for (const auto& [name, rate] : m_seRates)
    {
        const int handle = m_sounds[name];
        if (handle < 0 || CheckSoundMem(handle) != 1) continue;
        ChangeVolumeSoundMem(ApplyMute(CalcSeVolume(name)), handle);
    }
}

int SoundManager::CalcMasterVolume(int defaultVolume, int level)
{
    return defaultVolume * level / kVolumeLevelDefault;
}

void SoundManager::ToggleMute()
{
	m_isMuted = !m_isMuted;

	//再生中のBGMは、切り替えた瞬間に音量を反映させる
	//(SEは1回鳴らして終わる短い音がほとんどなので、次に再生されたときに自然とミュート状態が反映される)
	if (m_currentBgm != -1)
	{
		ChangeVolumeSoundMem(ApplyMute(CalcBgmVolume(m_currentBgmName)), m_currentBgm);
	}
}

int SoundManager::CalcBgmVolume(const std::string& name) const
{
	auto it = m_bgmRates.find(name);
	const float rate = it != m_bgmRates.end() ? it->second : 1.0f;
	return (std::min)(static_cast<int>(m_masterVolume * rate), kVolumeMax);
}

int SoundManager::CalcSeVolume(const std::string& name) const
{
	auto it = m_seRates.find(name);
	float rate = 1.0f;
	if (it != m_seRates.end())
	{
		rate = it->second;
	}
	const int master = name.rfind("Voice", 0) == 0 ? m_voiceVolume : m_masterVolume2;
	return (std::min)(static_cast<int>(master * rate), kVolumeMax);
}
