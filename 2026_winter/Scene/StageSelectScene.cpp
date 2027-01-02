#include "StageSelectScene.h"
#include "SceneController.h"
#include "DxLib.h"
#include "SceneMain.h"
#include "LoadingScene.h"
#include "TitleScene.h"
#include "TutorialScene.h"
#include "ResultScene.h"
#include <format>
#include "Main/Input.h"
#include "Main/Game.h"
#include "Main/System.h"
#include "../Stage/StageInfo.h"

namespace
{
	constexpr int kFadeFrame = 30;//フェードにかけるフレーム数
	//長押しで繰り返す(TrainingMenuSceneと同じ)
	constexpr int kRepeatDelay = 20;
	constexpr int kRepeatInterval = 6;

	constexpr int kLoadingTextOffsetX = 200;//「Now Loading...」の位置(画面の右下から)
	constexpr int kLoadingTextOffsetY = 50;

	const char* const kStageImagePath = "data/UI/StageSelect/stage{}.jpg";
	const char* const kBossGroupImagePath = "data/UI/StageSelect/boss.jpg";

	//「ボスチャレンジ」の項目(ステージではないのでNumで表す)
	constexpr StageType kBossGroup = StageType::Num;
	const char* const kBossGroupName = "ボスチャレンジ";
	const char* const kBossGroupLabel = "CHALLENGE";
	const char* const kBossGroupText = "摩天楼の屋上で、強敵と一対一。\n狙うは、最速の撃破。";

	//ステージセレクトに出すステージ(テスト・デモは出さない)
	constexpr StageType kSelectStages[] =
	{
		StageType::Train,
		StageType::Tutorial,
		StageType::Cyber,
		kBossGroup,
		StageType::Training,
	};
	constexpr int kSelectStageNum = static_cast<int>(std::size(kSelectStages));

	//「ボスチャレンジ」の中(弱い順)
	constexpr StageType kBossStages[] =
	{
		StageType::BossButcher,
		StageType::BossKingmech,
	};
	constexpr int kBossStageNum = static_cast<int>(std::size(kBossStages));
}

int StageSelectScene::s_cursor = 0;
bool StageSelectScene::s_isBossList = false;
int StageSelectScene::s_bossCursor = 0;

StageSelectScene::StageSelectScene(SceneController& controller) :Scene(controller)
{
	//最初のシーンなので、ここで入力を使えるようにしておく(SceneMainでもInitする)
	Input::GetInstance().Init();
	//ゲーム中にヒットストップなどで時間が止まったまま戻ってきても大丈夫なように戻しておく
	System::GetInstance().SetTimeScale(1.0f);
	System::GetInstance().GetSoundManager().ChangeBgm("StageSelect", kFadeFrame);

	m_updateFunc = static_cast<UpdateFunc_t>(&StageSelectScene::FadeInUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&StageSelectScene::FadeInDraw);

	m_menu.Init();
	m_menu.SetDetailImageMode(true);
	for (int i = 0; i < static_cast<int>(StageType::Num); ++i)
	{
		m_stageImages[i] = LoadGraph(std::format(kStageImagePath, i).c_str());
		m_bestScores[i] = ResultScene::LoadBestScore(i);
		m_bestTimes[i] = ResultScene::LoadBestTime(i);
	}
	m_bossGroupImage = LoadGraph(kBossGroupImagePath);
	m_menu.SetTitle("ステージセレクト");
	if (s_cursor < 0 || s_cursor >= kSelectStageNum)
	{
		s_cursor = 0;
	}
	if (s_bossCursor < 0 || s_bossCursor >= kBossStageNum)
	{
		s_bossCursor = 0;
	}
	std::vector<std::string> items;
	std::vector<std::string> labels;
	MakeList(items, labels);
	m_menu.SetItems(items);
	m_menu.SetItemLabels(labels);
	ApplyListHeader();
	ApplyCursor();
}

StageType StageSelectScene::GetCursorStage() const
{
	if (s_isBossList)
	{
		return kBossStages[s_bossCursor];
	}
	return kSelectStages[s_cursor];
}

int& StageSelectScene::GetCursor()
{
	if (s_isBossList)
	{
		return s_bossCursor;
	}
	return s_cursor;
}

int StageSelectScene::GetItemNum() const
{
	if (s_isBossList)
	{
		return kBossStageNum;
	}
	return kSelectStageNum;
}

void StageSelectScene::MakeList(std::vector<std::string>& items, std::vector<std::string>& labels) const
{
	std::vector<StageType> stages(std::begin(kSelectStages), std::end(kSelectStages));
	if (s_isBossList)
	{
		stages.assign(std::begin(kBossStages), std::end(kBossStages));
	}
	for (StageType type : stages)
	{
		if (type == kBossGroup)
		{
			items.push_back(kBossGroupName);
			labels.push_back(kBossGroupLabel);
			continue;
		}
		const StageInfo& info = StageData::GetInfo(type);
		items.push_back(info.name);
		if (info.chapterLabel == nullptr)
		{
			labels.push_back("");
		}
		else
		{
			labels.push_back(info.chapterLabel);
		}
	}
}

void StageSelectScene::ChangeBossList(bool isBossList)
{
	s_isBossList = isBossList;
	std::vector<std::string> items;
	std::vector<std::string> labels;
	MakeList(items, labels);
	m_menu.ChangeList(items, labels, GetCursor(), isBossList);
	ApplyListHeader();
	ApplyCursor();
}

void StageSelectScene::ApplyListHeader()
{
	if (s_isBossList)
	{
		m_menu.SetListHeader(kBossGroupName);
	}
	else
	{
		m_menu.SetListHeader("ステージ一覧");
	}
	m_menu.SetShowBackGuide(s_isBossList);
}

void StageSelectScene::ApplyBossGroup()
{
	m_menu.SetDetail("詳細", kBossGroupName, kBossGroupText, m_bossGroupImage);
	//備考: 相手と倒した数
	std::string names;
	int defeatNum = 0;
	for (StageType type : kBossStages)
	{
		if (!names.empty())
		{
			names += "・";
		}
		names += StageData::GetInfo(type).name;
		if (m_bestTimes[static_cast<int>(type)] > 0)
		{
			defeatNum++;
		}
	}
	m_menu.SetDetailNotes({ { "相手", names }, { "撃破", std::format("{} / {}", defeatNum, kBossStageNum) } });
}

void StageSelectScene::ApplyCursor()
{
	m_menu.SetCursor(GetCursor());
	if (GetCursorStage() == kBossGroup)
	{
		ApplyBossGroup();
		return;
	}
	const int stageNo = static_cast<int>(GetCursorStage());
	const StageInfo& info = StageData::GetInfo(GetCursorStage());
	//見出しはチャプター番号(チャプターでなければ「詳細」)
	std::string header = "詳細";
	if (info.chapter != nullptr)
	{
		header = info.chapter;
	}
	m_menu.SetDetail(header, info.name, info.description, m_stageImages[stageNo]);

	//備考: 見どころと自己ベスト
	std::vector<std::pair<std::string, std::string>> notes;
	if (info.highlight != nullptr)
	{
		notes.push_back({ "見どころ", info.highlight });
	}
	std::string bestName = "自己ベスト";
	std::string bestText = "―";
	if (info.isBossChallenge)
	{
		bestName = "最速撃破";
		if (m_bestTimes[stageNo] > 0)
		{
			bestText = ResultUI::FormatTime(m_bestTimes[stageNo]);
		}
	}
	else if (m_bestScores[stageNo] > 0)
	{
		bestText = std::to_string(m_bestScores[stageNo]);
	}
	notes.push_back({ bestName, bestText });
	m_menu.SetDetailNotes(notes);
}

StageSelectScene::~StageSelectScene()
{
	for (int handle : m_stageImages) DeleteGraph(handle);
	DeleteGraph(m_bossGroupImage);
}

void StageSelectScene::Update()
{
	m_menu.Update();
	(this->*m_updateFunc)();
}

void StageSelectScene::FadeInUpdate()
{
	m_fadeFrame++;
	if (m_fadeFrame >= kFadeFrame)
	{
		m_fadeFrame = 0;
		m_updateFunc = static_cast<UpdateFunc_t>(&StageSelectScene::NormalUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&StageSelectScene::NormalDraw);
	}
}

bool StageSelectScene::IsRepeat(const char* name, int& holdFrame, bool& isFirst)
{
	auto& input = Input::GetInstance();
	isFirst = input.IsTriggered(name);
	if (isFirst)
	{
		holdFrame = 0;
		return true;
	}
	if (!input.IsPressed(name))
	{
		holdFrame = 0;
		return false;
	}
	holdFrame++;
	return holdFrame >= kRepeatDelay && (holdFrame - kRepeatDelay) % kRepeatInterval == 0;
}

void StageSelectScene::NormalUpdate()
{
	auto& input = Input::GetInstance();
	input.Update();

	//↑↓は長押しで進む。端で回るのは押した瞬間だけ
	const int stageNum = GetItemNum();
	int& cursor = GetCursor();
	bool isFirst = false;
	if (IsRepeat("Up", m_holdUp, isFirst))
	{
		if (cursor > 0) cursor--;
		else if (isFirst) cursor = stageNum - 1;
	}
	if (IsRepeat("Down", m_holdDown, isFirst))
	{
		if (cursor < stageNum - 1) cursor++;
		else if (isFirst) cursor = 0;
	}
	ApplyCursor();

	//Yでチュートリアルを上に積む
	if (input.IsTriggered("Y"))
	{
		m_controller.PushScene(std::make_shared<TutorialScene>(m_controller, "Move"));
		return;
	}

	//Aで決定してフェードアウト(「ボスチャレンジ」なら中の一覧へ)
	if (input.IsTriggered("A"))
	{
		if (GetCursorStage() == kBossGroup)
		{
			System::GetInstance().GetSoundManager().PlaySE("Decide");
			ChangeBossList(true);
			return;
		}
		m_menu.StartDecide();
		System::GetInstance().GetSoundManager().FadeOutBgm(kFadeFrame);
		m_fadeFrame = 0;
		m_updateFunc = static_cast<UpdateFunc_t>(&StageSelectScene::FadeOutUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&StageSelectScene::FadeOutDraw);
		return;
	}
	//Bでタイトル画面に行く(ボスの一覧からはステージの一覧へ)
	if (input.IsTriggered("B"))
	{
		System::GetInstance().GetSoundManager().PlaySE("Cancel");
		if (s_isBossList)
		{
			ChangeBossList(false);
			return;
		}
		m_controller.ResetScene<TitleScene>();
	}
}


void StageSelectScene::FadeOutUpdate()
{
	m_fadeFrame++;
	if (m_fadeFrame >= kFadeFrame)
	{
		//真っ黒になったら「Now Loading」を1回出す(読み込みは次の LoadingScene で行う)
		m_updateFunc = static_cast<UpdateFunc_t>(&StageSelectScene::LoadingUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&StageSelectScene::LoadingDraw);
	}
}

void StageSelectScene::LoadingUpdate()
{
	//このシーンはここで破棄されるので、呼んだ後は何もしない
	m_controller.ResetScene<LoadingScene>(GetCursorStage());
}

void StageSelectScene::LoadingDraw()
{
	DrawBox(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), GetColor(0, 0, 0), TRUE);
	DrawFormatString(Game::GetScreenWidth() - kLoadingTextOffsetX, Game::GetScreenHeight() - kLoadingTextOffsetY, GetColor(255, 255, 255), "Now Loading...");
}

void StageSelectScene::Draw()
{
	(this->*m_drawFunc)();
}

void StageSelectScene::FadeInDraw()
{
	NormalDraw();
	DrawFade();
}

void StageSelectScene::NormalDraw()
{
	m_menu.Draw();
}

void StageSelectScene::FadeOutDraw()
{
	NormalDraw();
	DrawFade();
}

void StageSelectScene::DrawFade()
{
	//フェードイン中は黒→透明、フェードアウト中は透明→黒
	float rate = static_cast<float>(m_fadeFrame) / static_cast<float>(kFadeFrame);
	if (m_updateFunc == static_cast<UpdateFunc_t>(&StageSelectScene::FadeInUpdate))
	{
		rate = 1.0f - rate;
	}
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	DrawBox(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), GetColor(0, 0, 0), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}
