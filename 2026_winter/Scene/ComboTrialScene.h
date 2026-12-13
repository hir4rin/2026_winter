#pragma once
#include "Scene.h"
#include "UI/Menu/ComboTrialUI.h"
#include <string>
#include <vector>

/// <summary>
/// コンボトライアル(ポーズの上に積む。左にコンボとコマンド、右にその動画)
/// </summary>
class ComboTrialScene :
	public Scene
{
public:
	ComboTrialScene(SceneController& controller);
	virtual ~ComboTrialScene();

	void Update() override;
	void FadeInUpdate() override;
	void NormalUpdate() override;
	void FadeOutUpdate() override;

	void Draw() override;
	void FadeInDraw() override;
	void NormalDraw() override;
	void FadeOutDraw() override;

private:
	//コンボ1つ分
	struct Combo
	{
		std::string name;
		std::vector<std::string> command;//押すボタンを順に
		std::string movie;//data/Tutorial/ からのパス
		std::string text;
	};
	std::vector<Combo> m_combos;
	std::vector<int> m_movieHandles;
	int m_cursor = 0;
	int m_playingCursor = -1;//動画を流している項目
	ComboTrialUI m_ui;
	//長押しで進める(↑↓の押している長さ)
	int m_holdUp = 0, m_holdDown = 0;

	//押した瞬間か、長押しで繰り返すフレームなら true(isFirst: 押した瞬間か)
	static bool IsRepeat(const char* name, int& holdFrame, bool& isFirst);

	//説明・動画をカーソルの項目に合わせる
	void ApplyCursor();
};
