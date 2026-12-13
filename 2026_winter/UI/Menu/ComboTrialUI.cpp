#include "ComboTrialUI.h"
#include <algorithm>
#include "DxLib.h"

namespace
{
	const char* const kButtonXPath = "data/UI/button/X.png";
	const char* const kButtonYPath = "data/UI/button/Y.png";
	const char* const kButtonAPath = "data/UI/button/A.png";
	constexpr int kCropAlpha = 16;//これより薄い所は余白

	//色(PauseUIと同じ)
	constexpr int kRedR = 230, kRedG = 45, kRedB = 70;
	constexpr int kShadeR = 10, kShadeG = 4, kShadeB = 8;
	constexpr int kFillAlpha = 210;
	constexpr float kFillInset = 4.0f;

	//一覧の項目(名前の下にコマンド)
	constexpr float kItemClipRight = 404.0f;
	constexpr float kItemCommandY = 38.0f;//名前の上からコマンドの真ん中まで
	constexpr float kItemIconSize = 22.0f;

	//コマンドの並び
	constexpr float kIconGapRate = 0.35f;//ボタンと矢印の間(アイコンの大きさに対して)
	constexpr float kArrowRate = 0.28f;//矢印の大きさ

	//右の箱
	constexpr float kBoxX1 = 450.0f, kBoxY1 = 40.0f, kBoxX2 = 1222.0f, kBoxY2 = 648.0f;
	constexpr float kBoxPad = 16.0f;
	//動画(16:9)
	constexpr float kMovieX1 = 466.0f, kMovieY1 = 74.0f, kMovieX2 = 1206.0f;
	constexpr float kMovieY2 = kMovieY1 + (kMovieX2 - kMovieX1) * 9.0f / 16.0f;
	//動画の下
	constexpr float kNameY = kMovieY2 + 14.0f;
	constexpr float kCommandY = kNameY + 46.0f;//コマンドの真ん中
	constexpr float kCommandIconSize = 34.0f;
	constexpr float kTextY = kCommandY + 30.0f;
	constexpr float kTextLineHeight = 26.0f;

	//下のボタン説明(PauseUIと同じ高さ)
	constexpr float kGuideY = 676.0f;
	constexpr float kGuideX = 62.0f;
	constexpr float kGuideIconSize = 24.0f;
	constexpr float kGuideSelectX = 162.0f;
}

ComboTrialUI::~ComboTrialUI()
{
	DeleteGraph(m_buttonXHandle);
	DeleteGraph(m_buttonYHandle);
	DeleteGraph(m_buttonAHandleCropped);
	for (int handle : m_buttonSources)
	{
		DeleteGraph(handle);
	}
}

void ComboTrialUI::Init()
{
	PauseUI::Init();
	m_buttonXHandle = LoadCroppedGraph(kButtonXPath);
	m_buttonYHandle = LoadCroppedGraph(kButtonYPath);
	m_buttonAHandleCropped = LoadCroppedGraph(kButtonAPath);
}

int ComboTrialUI::LoadCroppedGraph(const char* path)
{
	const int soft = LoadSoftImage(path);
	if (soft < 0) return -1;
	int w = 0, h = 0;
	GetSoftImageSize(soft, &w, &h);
	int x1 = w, y1 = h, x2 = -1, y2 = -1;
	for (int y = 0; y < h; ++y)
	{
		for (int x = 0; x < w; ++x)
		{
			int r, g, b, a;
			GetPixelSoftImage(soft, x, y, &r, &g, &b, &a);
			if (a <= kCropAlpha) continue;
			x1 = (std::min)(x1, x);
			y1 = (std::min)(y1, y);
			x2 = (std::max)(x2, x);
			y2 = (std::max)(y2, y);
		}
	}
	const int full = CreateGraphFromSoftImage(soft);
	DeleteSoftImage(soft);
	if (x2 < 0) return full;
	m_buttonSources.push_back(full);
	return DerivationGraph(x1, y1, x2 - x1 + 1, y2 - y1 + 1, full);
}

void ComboTrialUI::DrawCommand(const std::vector<std::string>& command, float x, float centerY, float iconSize, unsigned int arrowColor, int alpha)
{
	const float gap = iconSize * kIconGapRate;
	const float arrow = iconSize * kArrowRate;
	for (int i = 0; i < static_cast<int>(command.size()); ++i)
	{
		//前のボタンとの間に矢印
		if (i > 0)
		{
			x += gap;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
			DrawTriangleAA(static_cast<float>(ToScreenX(x)), static_cast<float>(ToScreenY(centerY - arrow)),
				static_cast<float>(ToScreenX(x + arrow)), static_cast<float>(ToScreenY(centerY)),
				static_cast<float>(ToScreenX(x)), static_cast<float>(ToScreenY(centerY + arrow)), arrowColor, TRUE);
			x += arrow + gap;
		}
		int handle = m_buttonXHandle;
		if (command[i] == "Y") handle = m_buttonYHandle;
		if (command[i] == "A") handle = m_buttonAHandleCropped;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawExtendGraph(ToScreenX(x), ToScreenY(centerY - iconSize * 0.5f), ToScreenX(x + iconSize), ToScreenY(centerY + iconSize * 0.5f), handle, TRUE);
		x += iconSize;
	}
}

void ComboTrialUI::DrawItemText(int index, float x, float y, unsigned int color, unsigned int labelColor)
{
	//枠からはみ出さないように切る
	RECT area;
	GetDrawArea(&area);
	SetDrawArea(area.left, area.top, (std::min)(static_cast<int>(area.right), ToScreenX(kItemClipRight)), area.bottom);

	DrawStringToHandle(ToScreenX(x), ToScreenY(y), m_items[index].c_str(), color, m_itemFont);
	if (index < static_cast<int>(m_commands.size()))
	{
		DrawCommand(m_commands[index], x, y + kItemCommandY, kItemIconSize, labelColor, Alpha(255));
	}

	SetDrawArea(area.left, area.top, area.right, area.bottom);
}

void ComboTrialUI::DrawDescription()
{
	//説明は右の動画の下に出す
}

void ComboTrialUI::DrawRecord()
{
	//箱
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(kFillAlpha));
	DrawBox(ToScreenX(kBoxX1 + kFillInset), ToScreenY(kBoxY1 + kFillInset),
		ToScreenX(kBoxX2 - kFillInset), ToScreenY(kBoxY2 - kFillInset), GetColor(kShadeR, kShadeG, kShadeB), TRUE);
	DrawFrame(kBoxX1, kBoxY1, kBoxX2, kBoxY2, kRedR, kRedG, kRedB);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawHeaderLine(kBoxX1 + kBoxPad, kBoxY1 + 10.0f, kBoxX2 - kBoxPad, "見本");

	//動画
	if (m_movieHandle >= 0)
	{
		DrawExtendGraph(ToScreenX(kMovieX1), ToScreenY(kMovieY1), ToScreenX(kMovieX2), ToScreenY(kMovieY2), m_movieHandle, FALSE);
	}
	else
	{
		DrawBox(ToScreenX(kMovieX1), ToScreenY(kMovieY1), ToScreenX(kMovieX2), ToScreenY(kMovieY2), GetColor(20, 8, 12), TRUE);
		DrawStringToHandle(ToScreenX(kMovieX1 + 20.0f), ToScreenY(kMovieY1 + 20.0f), "NO MOVIE", GetColor(120, 60, 70), m_smallFont);
	}
	DrawBox(ToScreenX(kMovieX1), ToScreenY(kMovieY1), ToScreenX(kMovieX2), ToScreenY(kMovieY2), GetColor(kRedR, kRedG, kRedB), FALSE);

	//名前・コマンド・説明
	const unsigned int labelColor = GetColor(220, 150, 160);
	const unsigned int valueColor = GetColor(255, 236, 238);
	const float x = kMovieX1;
	DrawStringToHandle(ToScreenX(x), ToScreenY(kNameY), m_detailName.c_str(), valueColor, m_titleFont);
	if (m_cursor < static_cast<int>(m_commands.size()))
	{
		DrawCommand(m_commands[m_cursor], x, kCommandY, kCommandIconSize, labelColor, Alpha(255));
	}
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawWrapText(x, kTextY, kMovieX2 - x, kTextLineHeight, m_detailText, labelColor, m_smallFont);
}

void ComboTrialUI::DrawPauseGuide()
{
	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	const float iconY = kGuideY - kGuideIconSize * 0.5f;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawExtendGraph(ToScreenX(kGuideX), ToScreenY(iconY), ToScreenX(kGuideX + kGuideIconSize), ToScreenY(iconY + kGuideIconSize), m_buttonBHandle, TRUE);
	DrawStringToHandle(ToScreenX(kGuideX + kGuideIconSize + 6.0f), ToScreenY(iconY + 2.0f), "戻る", red, m_smallFont);
	DrawStringToHandle(ToScreenX(kGuideSelectX), ToScreenY(iconY + 2.0f), "↑↓ 選択", red, m_smallFont);
}
