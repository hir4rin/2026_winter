#include "SoundOptionScene.h"
#include "SceneController.h"
#include "Main/Input.h"
#include "Main/System.h"
#include <iterator>
#include <string>
#include <vector>

namespace
{
	constexpr int kDecideWaitFrame = 14;//決定の演出を見せる長さ(PauseSceneと同じ)
	//長押しで繰り返す(TrainingMenuSceneと同じ)
	constexpr int kRepeatDelay = 20;
	constexpr int kRepeatInterval = 6;

	const char* const kBarSlot = "　　　　　　";//値の枠の幅(全角の空白6個分)
	const char* const kItemNames[] = { "BGM", "SE", "ボイス", "戻る" };
	const char* const kHelps[] =
	{
		"音楽の大きさ。7 が標準。",
		"効果音の大きさ。7 が標準。",
		"声の大きさ。7 が標準。",
		"ポーズに戻る。",
	};
}

SoundOptionScene::SoundOptionScene(SceneController& controller) :Scene(controller)
{
	static_assert(std::size(kItemNames) == static_cast<size_t>(MenuItem::Num), "項目名の数をMenuItemと合わせる");
	static_assert(std::size(kHelps) == static_cast<size_t>(MenuItem::Num), "説明の数をMenuItemと合わせる");
	m_updateFunc = static_cast<UpdateFunc_t>(&SoundOptionScene::NormalUpdate);
	m_drawFunc = static_cast<DrawFunc_t>(&SoundOptionScene::NormalDraw);

	m_ui.Init();
	m_ui.SetShadeFull(true);//ポーズの幕の続き
	m_ui.SetTitle("サウンド設定");
	m_ui.SetListHeader("音量");
	m_ui.SetItems(std::vector<std::string>(std::begin(kItemNames), std::end(kItemNames)));
	ApplyToUI();
}

SoundOptionScene::~SoundOptionScene()
{
}

bool SoundOptionScene::IsRepeat(const char* name, int& holdFrame, bool& isFirst)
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

void SoundOptionScene::ChangeValue(int d)
{
	auto& sound = System::GetInstance().GetSoundManager();
	switch (static_cast<MenuItem>(m_cursor))
	{
	case MenuItem::Bgm:
	{
		const int now = sound.GetBgmLevel();
		sound.SetBgmLevel(now + d);
		if (sound.GetBgmLevel() == now)return;//端で止める
		m_ui.StartValueChange(m_cursor, d);
		break;
	}
	case MenuItem::Se:
	{
		const int now = sound.GetSELevel();
		sound.SetSELevel(now + d);
		if (sound.GetSELevel() == now)return;
		//先に音量を変えてから鳴らすので、変えた大きさで聞こえる
		m_ui.StartValueChange(m_cursor, d);
		break;
	}
	case MenuItem::Voice:
	{
		const int now = sound.GetVoiceLevel();
		sound.SetVoiceLevel(now + d);
		if (sound.GetVoiceLevel() == now)return;
		m_ui.StartValueChange(m_cursor, d);
		sound.PlaySE("VoiceAttack0");//変えた大きさで聞かせる
		break;
	}
	default:
		break;
	}
}

void SoundOptionScene::ApplyToUI()
{
	const auto& sound = System::GetInstance().GetSoundManager();
	std::vector<TrainingMenuUI::ValueRow> values(static_cast<size_t>(MenuItem::Num));

	const auto setLevel = [](TrainingMenuUI::ValueRow& row, int level)
		{
			row.text = std::to_string(level);
			row.index = level;
			row.num = SoundManager::kVolumeLevelMax + 1;
		};
	setLevel(values[static_cast<int>(MenuItem::Bgm)], sound.GetBgmLevel());
	setLevel(values[static_cast<int>(MenuItem::Se)], sound.GetSELevel());
	setLevel(values[static_cast<int>(MenuItem::Voice)], sound.GetVoiceLevel());

	m_ui.SetValueSlot(kBarSlot);//バーは枠の幅で描くので広くとる
	m_ui.SetValues(values);
	m_ui.SetCursor(m_cursor);
	m_ui.SetDetail("", "", kHelps[m_cursor]);
}

void SoundOptionScene::Update()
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

void SoundOptionScene::FadeInUpdate()
{
}

void SoundOptionScene::NormalUpdate()
{
	//下のシーンはUpdateされないので、ここで入力を更新する
	auto& input = Input::GetInstance();
	input.Update();

	//↑↓は長押しで進む。端で回るのは押した瞬間だけ
	const int itemNum = static_cast<int>(MenuItem::Num);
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
	if (IsRepeat("Left", m_holdLeft, isFirst)) ChangeValue(-1);
	if (IsRepeat("Right", m_holdRight, isFirst)) ChangeValue(1);

	//A: 戻るは演出を見せてから戻る
	if (input.IsTriggered("A"))
	{
		if (static_cast<MenuItem>(m_cursor) == MenuItem::Back)
		{
			m_decideFrame = 0;
			m_ui.StartDecide();
			m_updateFunc = static_cast<UpdateFunc_t>(&SoundOptionScene::FadeOutUpdate);
			m_drawFunc = static_cast<DrawFunc_t>(&SoundOptionScene::FadeOutDraw);
			ApplyToUI();
			return;
		}
	}
	ApplyToUI();

	//Start・Bでポーズに戻る
	if (input.IsTriggered("Start") || input.IsTriggered("B"))
	{
		System::GetInstance().GetSoundManager().PlaySE("Cancel");
		m_ui.StartClose();
		return;
	}
}

void SoundOptionScene::FadeOutUpdate()
{
	//決定の演出を待つ
	m_decideFrame++;
	if (m_decideFrame >= kDecideWaitFrame)
	{
		m_ui.StartClose();
	}
}

void SoundOptionScene::Draw()
{
	(this->*m_drawFunc)();
}

void SoundOptionScene::FadeInDraw()
{
}

void SoundOptionScene::NormalDraw()
{
	m_ui.Draw();
}

void SoundOptionScene::FadeOutDraw()
{
	m_ui.Draw();
}
