#include "ComboTrialScene.h"
#include "SceneController.h"
#include "DxLib.h"
#include "Main/Input.h"
#include "Main/System.h"

namespace
{
	const std::string kMovieDir = "data/Tutorial/";
	//長押しで繰り返す(TrainingMenuSceneと同じ)
	constexpr int kRepeatDelay = 20;
	constexpr int kRepeatInterval = 6;
}

ComboTrialScene::ComboTrialScene(SceneController& controller) :Scene(controller)
{
	m_updateFunc = static_cast<UpdateFunc_t>(&ComboTrialScene::NormalUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&ComboTrialScene::NormalDraw);

	//コンボの一覧(動画はトレーニングルームで撮ったもの)
	m_combos =
	{
		{ "切り上げ1", { "X", "Y" }, "combo_rise1.mp4", "地上攻撃の1段目から Y で斬り上げ、敵を宙に打ち上げる。" },
		{ "切り上げ2", { "X", "X", "Y" }, "combo_rise2.mp4", "地上攻撃の2段目から Y で蹴り上げ、自分だけ宙へ上がる。そのまま空中攻撃につなげられる。" },
		{ "切り上げ3", { "X", "X", "X", "Y" }, "combo_rise3.mp4", "地上攻撃の3段目から Y で回りながら斬り上げ、敵を宙に打ち上げる。" },
		{ "弱4", { "X", "X", "X", "X" }, "combo_weak4.mp4", "X を4回。地上の弱攻撃を最後まで出しきる。" },
		{ "強3", { "Y", "Y", "Y" }, "combo_heavy3.mp4", "Y を3回。地上の強攻撃を最後まで出しきる。" },
		{ "空中弱5", { "X", "Y", "X", "X", "X", "X", "X" }, "combo_airweak5.mp4", "切り上げ1で敵を打ち上げ、空中で X を5回。5段目は斬り刻みながら地上へ突進して着地する。" },
		{ "切り下し攻撃", { "A", "X" }, "combo_downslash.mp4", "空中で X。敵が空中にいれば空中弱のコンボになり、いなければ地上の敵へ向かって斬り刻みながら突進する。" },
		{ "空中強", { "A", "Y" }, "combo_airheavy.mp4", "ジャンプして Y。真下へ斬り下ろして着地する。" },
	};

	std::vector<std::string> names;
	std::vector<std::vector<std::string>> commands;
	for (const auto& combo : m_combos)
	{
		names.push_back(combo.name);
		commands.push_back(combo.command);
		m_movieHandles.push_back(LoadGraph((kMovieDir + combo.movie).c_str()));
	}

	m_ui.Init();
	m_ui.SetShadeFull(true);//ポーズの幕の続き
	m_ui.SetTitle("コンボトライアル");
	m_ui.SetListHeader("コンボ");
	m_ui.SetItems(names);
	m_ui.SetCommands(commands);
	ApplyCursor();
}

ComboTrialScene::~ComboTrialScene()
{
	for (int handle : m_movieHandles)
	{
		if (handle < 0) continue;
		PauseMovieToGraph(handle);
		DeleteGraph(handle);
	}
}

bool ComboTrialScene::IsRepeat(const char* name, int& holdFrame, bool& isFirst)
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

void ComboTrialScene::ApplyCursor()
{
	m_ui.SetCursor(m_cursor);
	const Combo& combo = m_combos[m_cursor];
	m_ui.SetDetail("", combo.name, combo.text);

	//項目が変わったら前の動画を止めて、新しい動画を頭から流す
	if (m_playingCursor == m_cursor) return;
	if (m_playingCursor >= 0 && m_movieHandles[m_playingCursor] >= 0)
	{
		PauseMovieToGraph(m_movieHandles[m_playingCursor]);
	}
	m_playingCursor = m_cursor;
	const int movie = m_movieHandles[m_cursor];
	m_ui.SetMovie(movie);
	if (movie < 0) return;
	SeekMovieToGraph(movie, 0);
	PlayMovieToGraph(movie, DX_PLAYTYPE_LOOP);
}

void ComboTrialScene::Update()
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

void ComboTrialScene::FadeInUpdate()
{
}

void ComboTrialScene::NormalUpdate()
{
	//下のシーンはUpdateされないので、ここで入力を更新する
	auto& input = Input::GetInstance();
	input.Update();

	//↑↓は長押しで進む。端で回るのは押した瞬間だけ
	const int itemNum = static_cast<int>(m_combos.size());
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

	if (input.IsTriggered("B"))
	{
		System::GetInstance().GetSoundManager().PlaySE("Cancel");
		m_ui.StartClose();
		return;
	}
}

void ComboTrialScene::FadeOutUpdate()
{
}

void ComboTrialScene::Draw()
{
	(this->*m_drawFunc)();
}

void ComboTrialScene::FadeInDraw()
{
}

void ComboTrialScene::NormalDraw()
{
	m_ui.Draw();
}

void ComboTrialScene::FadeOutDraw()
{
}
