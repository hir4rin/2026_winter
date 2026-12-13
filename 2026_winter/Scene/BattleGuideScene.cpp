#include "BattleGuideScene.h"
#include "SceneController.h"
#include "TutorialScene.h"
#include "Main/Input.h"
#include "Main/System.h"
#include "DataLoader/DataManager.h"
#include <cassert>
#include <cstdio>

namespace
{
	//長押しで繰り返す(TrainingMenuSceneと同じ)
	constexpr int kRepeatDelay = 20;
	constexpr int kRepeatInterval = 6;
}

BattleGuideScene::BattleGuideScene(SceneController& controller, const PauseUI::Record& record) :Scene(controller)
{
	m_updateFunc = static_cast<UpdateFunc_t>(&BattleGuideScene::NormalUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&BattleGuideScene::NormalDraw);

	auto& data = DataManager::GetInstance();
	std::vector<std::string> names;
	for (const auto& guideData : data.GetBattleGuides())
	{
		Guide guide{ guideData.id, guideData.category, guideData.text };
		for (const auto& page : data.GetTutorialPages(guideData.id))
		{
			guide.pageTitles.push_back(page.title);
		}
		if (guide.pageTitles.empty()) continue;//Tutorial.csv に無い id は出さない
		m_guides.push_back(guide);
		//出た順の番号を頭に付ける
		char number[8];
		snprintf(number, sizeof(number), "%02d  ", static_cast<int>(m_guides.size()));
		names.push_back(number + guideData.name);
	}
	assert(!m_guides.empty() && "BattleGuide.csvに出せる項目がありません");

	m_ui.Init();
	m_ui.SetShadeFull(true);//ポーズの幕の続き
	m_ui.SetTitle("操作指南");
	m_ui.SetListHeader("ガイド");
	m_ui.SetItems(names);
	m_ui.SetRecord(record);
	ApplyCursor();
}

BattleGuideScene::~BattleGuideScene()
{
}

bool BattleGuideScene::IsRepeat(const char* name, int& holdFrame, bool& isFirst)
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

void BattleGuideScene::ApplyCursor()
{
	const Guide& guide = m_guides[m_cursor];
	m_ui.SetCursor(m_cursor);
	m_ui.SetDetail("", "", guide.text);
	m_ui.SetGuide(guide.category, guide.pageTitles);
}

void BattleGuideScene::Update()
{
	m_ui.Update();
	//閉じる演出が終わったらポーズに戻る
	if (m_ui.IsClosing())
	{
		if (m_ui.IsCloseEnd())
		{
			m_controller.PopScene();
		}
		return;
	}
	(this->*m_updateFunc)();
}

void BattleGuideScene::FadeInUpdate()
{
}

void BattleGuideScene::NormalUpdate()
{
	//下のシーンはUpdateされないので、ここで入力を更新する
	auto& input = Input::GetInstance();
	input.Update();
	//ここが呼ばれたらチュートリアルは閉じている。開く演出をやり直す
	if (m_isChildOpen)
	{
		m_isChildOpen = false;
		m_ui.RestartOpen();
	}

	//↑↓は長押しで進む。端で回るのは押した瞬間だけ
	const int itemNum = static_cast<int>(m_guides.size());
	bool isFirst = false;
	if (IsRepeat("Up", m_holdUp, isFirst))
	{
		if (m_cursor > 0) m_cursor--;
		else if (isFirst) m_cursor = itemNum - 1;
	}
	if (IsRepeat("Down", m_holdDown, isFirst))
	{
		if (m_cursor < itemNum - 1) m_cursor++;
		else if (isFirst) m_cursor = 0;
	}
	ApplyCursor();

	if (input.IsTriggered("A"))
	{
		System::GetInstance().GetSoundManager().PlaySE("Decide");
		m_isChildOpen = true;
		m_controller.PushScene(std::make_shared<TutorialScene>(m_controller, m_guides[m_cursor].id));
		return;
	}

	if (input.IsTriggered("B"))
	{
		System::GetInstance().GetSoundManager().PlaySE("Cancel");
		m_ui.StartClose();
		return;
	}
}

void BattleGuideScene::FadeOutUpdate()
{
}

void BattleGuideScene::Draw()
{
	(this->*m_drawFunc)();
}

void BattleGuideScene::FadeInDraw()
{
}

void BattleGuideScene::NormalDraw()
{
	//チュートリアルは後ろの画面を写して敷くので、その間はゲームの画面だけにする
	if (m_isChildOpen)
	{
		//チュートリアルが閉じたフレームは、開き直す前に幕だけ描く
		if (m_controller.IsTopScene(this))
		{
			m_ui.DrawShadeOnly();
		}
		return;
	}
	m_ui.Draw();
}

void BattleGuideScene::FadeOutDraw()
{
}
