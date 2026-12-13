#pragma once
#include "PauseUI.h"
#include <string>
#include <vector>

//コンボトライアル(左に名前とその下のコマンド、右に動画。ポーズと同じ見た目)
class ComboTrialUI :
	public PauseUI
{
public:
	~ComboTrialUI() override;
	void Init() override;

	//項目ごとのコマンド(押すボタンの名前を順に。"X" / "Y" / "A")
	void SetCommands(const std::vector<std::vector<std::string>>& commands) { m_commands = commands; }
	//右に流す動画(-1 なら無し)
	void SetMovie(int handle) { m_movieHandle = handle; }

protected:
	void DrawItemText(int index, float x, float y, unsigned int color, unsigned int labelColor) override;
	bool IsTallItems() const override { return true; }
	//8項目が枠に収まるように詰める
	float ItemPitch() const override { return 56.0f; }
	float ItemHeight() const override { return 50.0f; }
	void DrawDescription() override;
	void DrawRecord() override;
	void DrawPauseGuide() override;

private:
	//透明な余白を切って読む(X・Y の画像は余白が大きい)
	int LoadCroppedGraph(const char* path);
	//ボタンを矢印でつないで並べる(左端から。iconSize は高さ)
	void DrawCommand(const std::vector<std::string>& command, float x, float centerY, float iconSize, unsigned int arrowColor, int alpha);

	std::vector<std::vector<std::string>> m_commands;
	int m_movieHandle = -1;
	int m_buttonXHandle = -1;
	int m_buttonYHandle = -1;
	int m_buttonAHandleCropped = -1;
	std::vector<int> m_buttonSources;//切る前の画像(消すときに使う)
};
