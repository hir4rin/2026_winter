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

	//ステージセレクトに出すステージ(テスト・デモは出さない)
	constexpr StageType kSelectStages[] =
	{
		StageType::Train,
		StageType::Tutorial,
		StageType::Cyber,
		StageType::Training,
	};
	constexpr int kSelectStageNum = static_cast<int>(std::size(kSelectStages));
}

int StageSelectScene::s_cursor = 0;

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
	}
	m_menu.SetTitle("ステージセレクト");
	m_menu.SetListHeader("ステージ一覧");
	std::vector<std::string> items;
	std::vector<std::string> labels;
	for (StageType type : kSelectStages)
	{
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
	m_menu.SetItems(items);
	m_menu.SetItemLabels(labels);
	if (s_cursor < 0 || s_cursor >= kSelectStageNum)
	{
		s_cursor = 0;
	}
	ApplyCursor();
}

StageType StageSelectScene::GetCursorStage() const
{
	return kSelectStages[s_cursor];
}

void StageSelectScene::ApplyCursor()
{
	const int stageNo = static_cast<int>(GetCursorStage());
	const StageInfo& info = StageData::GetInfo(GetCursorStage());
	m_menu.SetCursor(s_cursor);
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
	const int best = m_bestScores[stageNo];
	std::string bestText = "―";
	if (best > 0)
	{
		bestText = std::to_string(best);
	}
	notes.push_back({ "自己ベスト", bestText });
	m_menu.SetDetailNotes(notes);
}

StageSelectScene::~StageSelectScene()
{
	for (int handle : m_stageImages) DeleteGraph(handle);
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
	const int stageNum = kSelectStageNum;
	bool isFirst = false;
	if (IsRepeat("Up", m_holdUp, isFirst))
	{
		if (s_cursor > 0) s_cursor--;
		else if (isFirst) s_cursor = stageNum - 1;
	}
	if (IsRepeat("Down", m_holdDown, isFirst))
	{
		if (s_cursor < stageNum - 1) s_cursor++;
		else if (isFirst) s_cursor = 0;
	}
	ApplyCursor();

	//Yでチュートリアルを上に積む
	if (input.IsTriggered("Y"))
	{
		m_controller.PushScene(std::make_shared<TutorialScene>(m_controller, "Move"));
		return;
	}

	//Aで決定してフェードアウト
	if (input.IsTriggered("A"))
	{
		m_menu.StartDecide();
		System::GetInstance().GetSoundManager().FadeOutBgm(kFadeFrame);
		m_fadeFrame = 0;
		m_updateFunc = static_cast<UpdateFunc_t>(&StageSelectScene::FadeOutUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&StageSelectScene::FadeOutDraw);
	}
	//Bでタイトル画面に行く
	if (input.IsTriggered("B"))
	{
		System::GetInstance().GetSoundManager().PlaySE("Cancel");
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
