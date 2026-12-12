#include "LoadingScene.h"
#include "SceneController.h"
#include "SceneMain.h"
#include "DxLib.h"
#include "Main/Game.h"
#include "Main/System.h"
#include <algorithm>

namespace
{
	constexpr float kLoadBudgetMs = 10.0f;//1フレームに読み込みに使う時間(残りで描く)

	constexpr int kFadeInFrame = 20;//黒から出てくる
	constexpr float kRateSpeed = 1.0f / 45.0f;//見せる進み具合が1フレームに進む最大(一瞬で終わっても墨が広がるのを見せる)
	constexpr int kDoneFrame = 24;//読み終わってから SceneMain へ移るまで
	constexpr int kDoneHoldFrame = 14;//読み終わってから暗くし始めるまで(朱印を見せる)
}

LoadingScene::LoadingScene(SceneController& controller, StageType stageType) :
	Scene(controller),
	m_stageType(stageType)
{
	System::GetInstance().BeginLoadStage(m_stageType);
	m_ui.Init(m_stageType);
	m_updateFunc = static_cast<UpdateFunc_t>(&LoadingScene::NormalUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&LoadingScene::NormalDraw);
}

LoadingScene::~LoadingScene()
{
}

void LoadingScene::Update()
{
	(this->*m_updateFunc)();
	m_ui.Update(m_frame - kFadeInFrame, m_showRate, m_doneFrame);
}

void LoadingScene::FadeInUpdate()
{
}

void LoadingScene::NormalUpdate()
{
	m_frame++;
	if (!m_isLoaded)
	{
		m_isLoaded = System::GetInstance().UpdateLoadStage(kLoadBudgetMs);
	}
	const float rate = System::GetInstance().GetLoadStageRate();
	m_showRate = (std::min)(rate, m_showRate + kRateSpeed);
	if (!m_isLoaded || m_showRate < 1.0f) return;
	m_doneFrame = 0;
	m_updateFunc = static_cast<UpdateFunc_t>(&LoadingScene::FadeOutUpdate);
}

void LoadingScene::FadeOutUpdate()
{
	m_frame++;
	m_doneFrame++;
	if (m_doneFrame < kDoneFrame) return;
	//このシーンはここで破棄されるので、呼んだ後は何もしない
	m_controller.ResetScene<SceneMain>(m_stageType);
}

void LoadingScene::Draw()
{
	(this->*m_drawFunc)();
}

void LoadingScene::FadeInDraw()
{
}

void LoadingScene::NormalDraw()
{
	const int w = Game::GetScreenWidth();
	const int h = Game::GetScreenHeight();
	DrawBox(0, 0, w, h, GetColor(0, 0, 0), TRUE);
	m_ui.Draw();

	//出てくるときと、読み終わって次へ移るときは黒を重ねる
	float black = 1.0f - static_cast<float>(m_frame) / kFadeInFrame;
	if (m_doneFrame >= 0)
	{
		black = (std::max)(black, static_cast<float>(m_doneFrame - kDoneHoldFrame) / (kDoneFrame - kDoneHoldFrame));
	}
	black = (std::clamp)(black, 0.0f, 1.0f);
	if (black > 0.0f)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(black * 255.0f));
		DrawBox(0, 0, w, h, GetColor(0, 0, 0), TRUE);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void LoadingScene::FadeOutDraw()
{
}
