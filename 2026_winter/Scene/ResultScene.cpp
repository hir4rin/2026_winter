#include "ResultScene.h"
#include <fstream>
#include <map>
#include <filesystem>
#include "SceneController.h"
#include "DxLib.h"
#include "StageSelectScene.h"
#include "SceneMain.h"
#include "LoadingScene.h"
#include "Main/Input.h"
#include "Main/Game.h"
#include "Main/System.h"

namespace
{
	constexpr int kFadeFrame = 30;//フェードにかけるフレーム数
	const char* const kSaveDir = "Save";
	const char* const kBestScorePath = "Save/BestScore.txt";
	const char* const kBestTimePath = "Save/BestTime.txt";
	constexpr int kLoadingTextOffsetX = 200;//「Now Loading...」の位置(画面の右下から)
	constexpr int kLoadingTextOffsetY = 50;
}

ResultScene::ResultScene(SceneController& controller, StageType stageType, const ResultData& data, bool isSaveRecord) :
	Scene(controller),
	m_stageType(stageType)
{
	//スローのまま来ても戻す
	System::GetInstance().SetTimeScale(1.0f);
	System::GetInstance().GetSoundManager().ChangeBgm("Result", kFadeFrame);
	//-result で直接開いたときのため
	Input::GetInstance().Init();
	Input::GetInstance().SetInputBlocked(false);

	bool isNewRecord = false;
	if (StageData::GetInfo(stageType).isBossChallenge)
	{
		//強敵挑戦は撃破タイムで比べる
		const int bestTime = LoadBestTime(data.stageType);
		isNewRecord = bestTime <= 0 || data.clearFrame < bestTime;
		if (isNewRecord && isSaveRecord) SaveBestTime(data.stageType, data.clearFrame);
	}
	else
	{
		const int total = data.CalcTotalScore();
		isNewRecord = total > LoadBestScore(data.stageType);
		if (isNewRecord && isSaveRecord) SaveBestScore(data.stageType, total);
	}

	m_ui.Init(data, StageData::GetInfo(stageType).name, isNewRecord);

	m_updateFunc = static_cast<UpdateFunc_t>(&ResultScene::FadeInUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&ResultScene::FadeInDraw);
}

ResultScene::~ResultScene()
{
}

void ResultScene::Update()
{
	(this->*m_updateFunc)();
}

void ResultScene::FadeInUpdate()
{
	m_fadeFrame++;
	if (m_fadeFrame >= kFadeFrame / 2)
	{
		m_fadeFrame = 0;
		m_updateFunc = static_cast<UpdateFunc_t>(&ResultScene::NormalUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&ResultScene::NormalDraw);
	}
}

void ResultScene::NormalUpdate()
{
	auto& input = Input::GetInstance();
	input.Update();
	m_ui.Update();

	//演出中はAで飛ばす
	if (!m_ui.IsFinished())
	{
		if (input.IsTriggered("A")) m_ui.Skip();
		return;
	}

	const bool isNext = input.IsTriggered("A");
	m_isRetry = input.IsTriggered("Y");
	if (isNext || m_isRetry)
	{
		m_fadeFrame = 0;
		m_updateFunc = static_cast<UpdateFunc_t>(&ResultScene::FadeOutUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&ResultScene::FadeOutDraw);
	}
}

void ResultScene::FadeOutUpdate()
{
	m_ui.Update();
	m_fadeFrame++;
	if (m_fadeFrame < kFadeFrame) return;
	//次のステージがあれば、リトライでなければそこへ進む(列車 → チュートリアル → ステージ1)
	const StageType next = StageData::GetInfo(m_stageType).nextStage;
	if (!m_isRetry && next != StageType::Num) m_stageType = next;
	if (m_isRetry || next != StageType::Num)
	{
		//真っ黒の「Now Loading」を1回出してから読む
		m_updateFunc = static_cast<UpdateFunc_t>(&ResultScene::LoadingUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&ResultScene::LoadingDraw);
		return;
	}
	//このシーンはここで破棄されるので、呼んだ後は何もしない
	m_controller.ResetScene<StageSelectScene>();
}

void ResultScene::LoadingUpdate()
{
	m_controller.ResetScene<LoadingScene>(m_stageType);
}

void ResultScene::LoadingDraw()
{
	DrawBox(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), GetColor(0, 0, 0), TRUE);
	DrawFormatString(Game::GetScreenWidth() - kLoadingTextOffsetX, Game::GetScreenHeight() - kLoadingTextOffsetY, GetColor(255, 255, 255), "Now Loading...");
}

void ResultScene::Draw()
{
	(this->*m_drawFunc)();
}

void ResultScene::FadeInDraw()
{
	NormalDraw();
	DrawFade();
}

void ResultScene::NormalDraw()
{
	m_ui.Draw();
}

void ResultScene::FadeOutDraw()
{
	NormalDraw();
	DrawFade();
}

void ResultScene::DrawFade()
{
	//フェードイン中は黒→透明、フェードアウト中は透明→黒
	const bool isFadeIn = m_updateFunc == static_cast<UpdateFunc_t>(&ResultScene::FadeInUpdate);
	const int frame = isFadeIn ? kFadeFrame / 2 : kFadeFrame;
	float rate = static_cast<float>(m_fadeFrame) / static_cast<float>(frame);
	if (isFadeIn) rate = 1.0f - rate;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	DrawBox(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), GetColor(0, 0, 0), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

int ResultScene::LoadBestScore(int stage)
{
	return LoadRecord(kBestScorePath, stage);
}

int ResultScene::LoadBestTime(int stage)
{
	return LoadRecord(kBestTimePath, stage);
}

void ResultScene::SaveBestScore(int stage, int score)
{
	SaveRecord(kBestScorePath, stage, score);
}

void ResultScene::SaveBestTime(int stage, int frame)
{
	SaveRecord(kBestTimePath, stage, frame);
}

int ResultScene::LoadRecord(const char* path, int stage)
{
	std::ifstream file(path);
	int s = 0;
	int value = 0;
	while (file >> s >> value)
	{
		if (s == stage) return value;
	}
	return 0;
}

void ResultScene::SaveRecord(const char* path, int stage, int value)
{
	std::map<int, int> records;
	{
		std::ifstream file(path);
		int s = 0;
		int v = 0;
		while (file >> s >> v) records[s] = v;
	}
	records[stage] = value;
	std::filesystem::create_directories(kSaveDir);
	std::ofstream file(path);
	for (const auto& [s, v] : records) file << s << " " << v << "\n";
}
