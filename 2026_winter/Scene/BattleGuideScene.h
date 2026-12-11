#pragma once
#include "Scene.h"
#include "UI/Menu/BattleGuideUI.h"
#include <string>
#include <vector>

/// <summary>
/// 操作指南(ポーズの上に積む。選んだチュートリアルを TutorialScene で開く)
/// </summary>
class BattleGuideScene :
	public Scene
{
public:
	BattleGuideScene(SceneController& controller, const PauseUI::Record& record);
	virtual ~BattleGuideScene();

	void Update() override;
	void FadeInUpdate() override;
	void NormalUpdate() override;
	void FadeOutUpdate() override;

	void Draw() override;
	void FadeInDraw() override;
	void NormalDraw() override;
	void FadeOutDraw() override;

private:
	struct Guide
	{
		std::string id;//Tutorial.csv の id
		std::string category;
		std::string text;
		std::vector<std::string> pageTitles;
	};
	std::vector<Guide> m_guides;
	int m_cursor = 0;
	BattleGuideUI m_ui;
	bool m_isChildOpen = false;//チュートリアルを上に積んでいる間は描かない
	//長押しで進める(↑↓の押している長さ)
	int m_holdUp = 0, m_holdDown = 0;

	//押した瞬間か、長押しで繰り返すフレームなら true(isFirst: 押した瞬間か)
	static bool IsRepeat(const char* name, int& holdFrame, bool& isFirst);

	//説明をカーソルの項目に合わせる
	void ApplyCursor();
};
