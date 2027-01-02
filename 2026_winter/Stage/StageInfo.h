#pragma once
#include "Main/System.h"
#include <array>

/// <summary>
/// 遊べるステージの種類(StageSelectSceneで選んで、SceneMainに渡す)
/// ステージを増やす場合は、ここに追加してkStageInfosにも1行足す
/// </summary>
enum class StageType : int
{
	Test,//今までのテストステージ
	Demo,//NINJA GAIDEN 4 Chapter0〜2を参考にしたデモステージ(UnityのDemoStageBuilderで生成)
	Train,//NINJA GAIDEN 4 Chapter0 0-1 DDO列車(6両)の上で戦うステージ(tools/TrainStage で生成)
	Cyber,//ステージ1。NINJA GAIDEN 4 Chapter1 を参考にしたサイバーパンクの街(UnityのCyberStageToolで生成)
	Tutorial,//列車とステージ1の間。壁キック・壁走り・暗殺を教える(UnityのTutorialStageToolで生成)
	Training,//トレーニングルーム。四角い部屋で壁走り・壁キックと広場(UnityのTrainingRoomToolで生成)
	BossKingmech,//強敵挑戦。屋上でKingmechと1対1(UnityのBossArenaToolで生成)
	BossButcher,//強敵挑戦。屋上で中ボスと1対1(ステージはBossKingmechと同じ)
	Num
};

/// <summary>
/// ステージ1つ分の情報
/// </summary>
struct StageInfo
{
	const char* name;//ステージセレクトに出す名前
	const char* description;//ステージセレクトに出す説明
	AsyncData model;//ステージのモデル(System::LoadAllで読み込んだもの)
	AsyncData colModel;//当たり判定に使うモデル(見た目と同じでよければmodelと同じものを入れる)
	bool useTrainTunnel;//列車ステージのトンネルを流し続けるか
	int wallZoneNumber;//壁ゾーンのCSV番号(data/Stage/WallZones/Stage001.csv など)
	int enemySpawnNumber;//敵配置のCSV番号(data/Stage/Enemies/Enemies003.csv など)//ファイルが無ければ今まで通りテスト用の敵を1体出す
	                     //フェーズ進行(data/Stage/PhaseFlow/PhaseStage003.csv)とエリア(data/Stage/PhaseAreas/Stage003.csv)の番号も兼ねる(SceneMain::Init で読む)
	bool useNightFog = false;//遠くを夜の色(暗い青)にするか(ステージ1)
	const char* skyDir = nullptr;//空の画像のフォルダ(無ければ空を描かない)
	int targetClearSec = 300;//リザルトのタイムが満点になる秒数(仮)
	StageType nextStage = StageType::Num;//リザルトの「次へ」で進むステージ(Numならステージセレクトへ)
	const char* bgm = nullptr;//ステージのBGM(SoundManagerの名前)
	const char* chapter = nullptr;//チャプター番号の表示(無ければチャプターではない)
	const char* highlight = nullptr;//ステージセレクトの備考に出す見どころ(無ければ出さない)
	const char* chapterLabel = nullptr;//ステージセレクトの一覧で名前の左に小さく出す札
	bool isBossChallenge = false;//強敵挑戦か(撃破タイムを競う・遠くの街を描く)
};


//stageのデータをもらってそれに合うものを表示、保持
namespace StageData
{
	inline constexpr std::array<StageInfo, static_cast<size_t>(StageType::Num)> kStageInfos =
	{ {
		{ "テストステージ", "今までの動作確認用ステージ", AsyncData::TitleStageModel, AsyncData::TitleStageModel, false, 1, 1, false, nullptr, 300, StageType::Num, "Stage_Test" },
		{ "デモステージ", "屋上 → 通り → 高架道路 → ボス広場(壁走り・壁キックで進む)", AsyncData::DemoStageModel, AsyncData::DemoStageModel, false, 3, 3, false, nullptr, 300, StageType::Num, "Stage_Demo" },
		{ "闇路の鉄棺", "闇のトンネルを疾走する装甲列車。\n車両に潜む刺客を斬り伏せ、最後尾まで駆け抜けろ。", AsyncData::TrainStageModel, AsyncData::TrainStageColModel, true, 4, 4, false, nullptr, 300, StageType::Tutorial, "Stage_Train", "チャプター0", "基本的な戦闘", "CHAPTER 0" },
		{ "紅雨の機巧都市", "紅い雨が降りしきる夜の機巧都市。\n摩天楼の奥で、鋼の王が目を覚ます。", AsyncData::CyberStageModel, AsyncData::CyberStageColModel, false, 5, 5, true, "data/Stage/CyberStage/Sky", 300, StageType::Num, "Stage_Cyber", "チャプター2", "強敵 キングメカ", "CHAPTER 2" },
		{ "影渡りの操車場", "操車場に響くのは、己の足音だけ。\n影を渡り、気づかれる前に斬れ。", AsyncData::TutorialStageModel, AsyncData::TutorialStageColModel, false, 6, 6, true, "data/Stage/CyberStage/Sky", 180, StageType::Cyber, "Stage_Tutorial", "チャプター1", "壁キック・壁走り・暗殺", "CHAPTER 1" },
		{ "トレーニング", "思うままに技を試せる鍛錬の間。\n敵の数や動きを変えて、腕を磨け。", AsyncData::TrainingRoomModel, AsyncData::TrainingRoomColModel, false, 7, 7, false, nullptr, 300, StageType::Num, "Stage_Training", nullptr, "敵や設定を変えて練習" },
		{ "鋼の王", "摩天楼の頂で、鋼の王が待つ。\n一対一。何秒で斬り伏せられるか。", AsyncData::BossArenaModel, AsyncData::BossArenaColModel, false, 8, 8, true, "data/Stage/CyberStage/Sky", 120, StageType::Num, nullptr, "ボスチャレンジ", "キングメカと一騎打ち", "CHALLENGE", true },
		{ "石槌の鬼", "石槌を振るう鬼が、夜の屋上に立つ。\n黒く染まった一撃を、力でねじ伏せろ。", AsyncData::BossArenaModel, AsyncData::BossArenaColModel, false, 9, 9, true, "data/Stage/CyberStage/Sky", 90, StageType::Num, nullptr, "ボスチャレンジ", "石槌の鬼と一騎打ち", "CHALLENGE", true },
	} };

	inline const StageInfo& GetInfo(StageType type)
	{
		return kStageInfos[static_cast<size_t>(type)];
	}
}
