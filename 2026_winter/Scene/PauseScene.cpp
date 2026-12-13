#include "PauseScene.h"
#include "SceneController.h"
#include "DxLib.h"
#include "Main/Input.h"
#include "Main/System.h"
#include "Battle/BattleManager.h"
#include "StageSelectScene.h"
#include "CameraOptionScene.h"
#include "SoundOptionScene.h"
#include "BattleGuideScene.h"
#include "ComboTrialScene.h"
#include "Main/Application.h"
#include <iterator>

namespace
{
	constexpr int kDecideWaitFrame = 14;//決定の演出(白く光って右へ抜ける)を見せる長さ
	//長押しで繰り返す(TrainingMenuSceneと同じ)
	constexpr int kRepeatDelay = 20;
	constexpr int kRepeatInterval = 6;
}

bool PauseScene::s_isDebugItemOpen = false;

PauseScene::PauseScene(SceneController& controller, const PauseUI::Record& record) :Scene(controller), m_record(record)
{
	m_updateFunc = static_cast<UpdateFunc_t>(&PauseScene::NormalUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&PauseScene::NormalDraw);

	m_ui.Init();
	m_ui.SetTitle("ポーズ");
	m_ui.SetListHeader("メニュー");
	m_ui.SetRecord(record);
	RebuildItems();
	System::GetInstance().GetSoundManager().PlaySE("PauseOpen");
}

PauseScene::~PauseScene()
{
}

bool PauseScene::IsRepeat(const char* name, int& holdFrame, bool& isFirst)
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

void PauseScene::RebuildItems()
{
	const char* const names[] = { "ゲームに戻る", "カメラ設定", "サウンド設定", "ウィンドウ", "操作指南", "コンボトライアル", "フォトモード", "ステージ編集", "ステージセレクトへ" };
	static_assert(std::size(names) == static_cast<size_t>(MenuItem::Num), "項目名の数をMenuItemと合わせる");

	const MenuItem current = m_items.empty() ? MenuItem::ReturnGame : m_items[m_cursor];
	m_items.clear();
	std::vector<std::string> itemNames;
	for (int i = 0; i < static_cast<int>(MenuItem::Num); ++i)
	{
		const MenuItem item = static_cast<MenuItem>(i);
		const bool isDebugItem = (item == MenuItem::PhotoMode || item == MenuItem::StageEdit);
		if (isDebugItem && !s_isDebugItemOpen) continue;
		if (item == current) m_cursor = static_cast<int>(m_items.size());
		m_items.push_back(item);
		itemNames.push_back(names[i]);
	}
	m_ui.SetItems(itemNames);
	ApplyCursor();
}

void PauseScene::ApplyCursor()
{
	const char* const texts[] =
	{
		"任務に戻る。Start・B ボタンでもすぐに戻れる。",
		"カメラの感度と、左右・上下の反転を変える。",
		"BGM と SE の音量を変える。",
		"←→ で、フル(モニターいっぱい)か 1280×720 にする。",
		"これまでに教わった操作を、動画で見直す。",
		"コンボの出し方を、コマンドと動画で確かめる。",
		"カメラを自由に動かして撮影する。(開発用・カメラデバッグ)",
		"壁キック・壁走りのゾーンを置き直す。(開発用)",
		"任務を中断してステージセレクトに戻る。ここまでの進み具合は残らない。",
	};
	static_assert(std::size(texts) == static_cast<size_t>(MenuItem::Num), "説明の数をMenuItemと合わせる");
	m_ui.SetCursor(m_cursor);
	m_ui.SetDetail("", "", texts[static_cast<int>(m_items[m_cursor])]);

	//ウィンドウサイズは項目の右に今の値
	std::vector<std::string> values(m_items.size());
	for (int i = 0; i < static_cast<int>(m_items.size()); ++i)
	{
		if (m_items[i] != MenuItem::WindowMode)continue;
		if (Application::GetInstance().IsFullScreen())
		{
			values[i] = "フル";
		}
		else
		{
			values[i] = "1280";
		}
	}
	m_ui.SetItemValues(values);
}

void PauseScene::Update()
{
	m_ui.Update();
	(this->*m_updateFunc)();
}

void PauseScene::FadeInUpdate()
{
}

void PauseScene::NormalUpdate()
{
	//下のSceneMainはUpdateされないので、ここで入力を更新する
	auto& input = Input::GetInstance();
	input.Update();
	//ここが呼ばれたら上に積んだ画面は閉じている。開く演出をやり直す
	if (m_isChildOpen)
	{
		m_isChildOpen = false;
		m_ui.RestartOpen();
		m_ui.SetShadeFull(true);
	}

	//裏コマンド: L3+R3の同時押しで開発用の項目を出す
	const bool isDebugCommand = input.IsPressed("L3") && input.IsPressed("R3") &&
		(input.IsTriggered("L3") || input.IsTriggered("R3"));
	if (isDebugCommand && !s_isDebugItemOpen)
	{
		s_isDebugItemOpen = true;
		RebuildItems();
	}

	//↑↓は長押しで進む。端で回るのは押した瞬間だけ
	const int itemNum = static_cast<int>(m_items.size());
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
	//ウィンドウサイズは←→でフル・1280×720を切り替える(選択肢が2つなので押した瞬間だけ)
	if (m_items[m_cursor] == MenuItem::WindowMode)
	{
		int dir = 0;
		if (input.IsTriggered("Left")) dir = -1;
		if (input.IsTriggered("Right")) dir = 1;
		if (dir != 0)
		{
			System::GetInstance().GetSoundManager().PlaySE("ValueChange");
			Application::GetInstance().SetFullScreen(!Application::GetInstance().IsFullScreen());
			m_ui.StartItemValueChange(dir);
		}
	}
	ApplyCursor();

	//Aで決定(演出を見せてから実行する)
	if (input.IsTriggered("A"))
	{
		//カメラ設定はポーズを残したまま上に積む(決定の演出は無し)
		if (m_items[m_cursor] == MenuItem::CameraOption)
		{
			m_isChildOpen = true;
			m_controller.PushScene(std::make_shared<CameraOptionScene>(m_controller));
			return;
		}
		//サウンド設定もカメラ設定と同じく上に積む
		if (m_items[m_cursor] == MenuItem::SoundOption)
		{
			m_isChildOpen = true;
			m_controller.PushScene(std::make_shared<SoundOptionScene>(m_controller));
			return;
		}
		//ウィンドウサイズは←→で選ぶので、Aでは何もしない
		if (m_items[m_cursor] == MenuItem::WindowMode)
		{
			return;
		}
		//操作指南も同じく上に積む
		if (m_items[m_cursor] == MenuItem::BattleGuide)
		{
			System::GetInstance().GetSoundManager().PlaySE("Decide");
			m_isChildOpen = true;
			m_controller.PushScene(std::make_shared<BattleGuideScene>(m_controller, m_record));
			return;
		}
		//コンボトライアルも上に積む
		if (m_items[m_cursor] == MenuItem::ComboTrial)
		{
			System::GetInstance().GetSoundManager().PlaySE("Decide");
			m_isChildOpen = true;
			m_controller.PushScene(std::make_shared<ComboTrialScene>(m_controller));
			return;
		}
		m_decideItem = m_items[m_cursor];
		m_decideFrame = 0;
		m_ui.StartDecide();
		m_updateFunc = static_cast<UpdateFunc_t>(&PauseScene::FadeOutUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&PauseScene::FadeOutDraw);
		return;
	}

	//Start・Bはいつでもゲームに戻る(閉じる演出を見せてから)
	if (input.IsTriggered("Start") || input.IsTriggered("B"))
	{
		m_decideItem = MenuItem::ReturnGame;
		m_decideFrame = kDecideWaitFrame;
		m_updateFunc = static_cast<UpdateFunc_t>(&PauseScene::FadeOutUpdate);
		m_drawFunc = static_cast<DrawFunc_t>(&PauseScene::FadeOutDraw);
		return;
	}
}

void PauseScene::Decide(MenuItem item)
{
	auto battleMgr = System::GetInstance().GetBattleMgr();

	switch (item)
	{
	case MenuItem::ReturnGame:
		//フォトモード・ステージ編集を解除してSceneMainに戻る
		battleMgr->SetPhotoMode(false);
		battleMgr->SetStageEditMode(false);
		break;
	case MenuItem::PhotoMode:
		battleMgr->SetPhotoMode(true);
		battleMgr->SetStageEditMode(false);
		break;
	case MenuItem::StageEdit:
		battleMgr->SetPhotoMode(false);
		battleMgr->SetStageEditMode(true);
		break;
	case MenuItem::StageSelect:
		battleMgr->SetPhotoMode(false);
		battleMgr->SetStageEditMode(false);
		//下のSceneMainごと破棄してステージセレクトに戻る(このシーンも破棄されるので、呼んだ後は何もしない)
		m_controller.ResetScene<StageSelectScene>();
		return;
	default:
		return;
	}
	m_controller.PopScene();
}

void PauseScene::FadeOutUpdate()
{
	//決定の演出を待つ
	m_decideFrame++;
	if (m_decideFrame < kDecideWaitFrame) return;
	//ステージセレクトは画面ごと替わるのでそのまま
	if (m_decideItem == MenuItem::StageSelect)
	{
		Decide(m_decideItem);
		return;
	}
	//閉じる演出(幕も消す)を見せてからゲームに戻る
	if (!m_ui.IsClosing())
	{
		if (m_decideItem == MenuItem::ReturnGame)
		{
			System::GetInstance().GetSoundManager().PlaySE("PauseClose");
		}
		m_ui.StartClose(true);
	}
	if (m_ui.IsCloseEnd())
	{
		Decide(m_decideItem);
	}
}

void PauseScene::Draw()
{
	(this->*m_drawFunc)();
}

void PauseScene::FadeInDraw()
{
}

void PauseScene::NormalDraw()
{
	//下に積まれたSceneMainはSceneController::Drawで先に描画される
	if (m_isChildOpen)
	{
		//上の画面が閉じたフレームは、開き直す前に幕だけ描く(一瞬明るくならないように)
		if (m_controller.IsTopScene(this))
		{
			m_ui.DrawShadeOnly();
		}
		return;
	}
	m_ui.Draw();
}

void PauseScene::FadeOutDraw()
{
	m_ui.Draw();
}
