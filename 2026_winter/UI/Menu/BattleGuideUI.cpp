#include "BattleGuideUI.h"
#include "DxLib.h"

namespace
{
	//色(PauseUIと同じ)
	constexpr int kRedR = 230, kRedG = 45, kRedB = 70;
	constexpr int kShadeR = 10, kShadeG = 4, kShadeB = 8;
	constexpr int kFillAlpha = 210;
	constexpr float kFillInset = 4.0f;

	//右上の箱(PauseUIの記録と同じ位置・幅)
	constexpr float kBoxX1 = 900.0f, kBoxY1 = 40.0f, kBoxX2 = 1222.0f;
	constexpr float kBoxPad = 16.0f;
	constexpr float kCategoryY = 46.0f;
	constexpr float kPageStartY = 82.0f;
	constexpr float kPagePitch = 32.0f;
	constexpr float kTextGap = 14.0f;
	constexpr float kTextLineHeight = 28.0f;
	constexpr int kTextLineNum = 2;//説明は2行まで入る高さにする
	constexpr float kBottomPad = 14.0f;
}

void BattleGuideUI::SetGuide(const std::string& category, const std::vector<std::string>& pageTitles)
{
	m_category = category;
	m_pageTitles = pageTitles;
}

void BattleGuideUI::DrawDescription()
{
	//一覧が長いので、説明は右上の箱に出す
}

void BattleGuideUI::DrawRecord()
{
	const float textY = kPageStartY + kPagePitch * static_cast<float>(m_pageTitles.size()) + kTextGap;
	const float y2 = kBoxY1 + textY + kTextLineHeight * kTextLineNum + kBottomPad;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(kFillAlpha));
	DrawBox(ToScreenX(kBoxX1 + kFillInset), ToScreenY(kBoxY1 + kFillInset),
		ToScreenX(kBoxX2 - kFillInset), ToScreenY(y2 - kFillInset), GetColor(kShadeR, kShadeG, kShadeB), TRUE);
	DrawFrame(kBoxX1, kBoxY1, kBoxX2, y2, kRedR, kRedG, kRedB);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawHeaderLine(kBoxX1 + kBoxPad, kBoxY1 + 10.0f, kBoxX2 - kBoxPad, "内容");

	const unsigned int labelColor = GetColor(220, 150, 160);
	const unsigned int valueColor = GetColor(255, 236, 238);
	const float x = kBoxX1 + kBoxPad + 8.0f;
	DrawStringToHandle(ToScreenX(x), ToScreenY(kBoxY1 + kCategoryY), ("【" + m_category + "】").c_str(), labelColor, m_smallFont);
	for (int i = 0; i < static_cast<int>(m_pageTitles.size()); ++i)
	{
		const float y = kBoxY1 + kPageStartY + kPagePitch * i;
		DrawStringToHandle(ToScreenX(x), ToScreenY(y), ("◆ " + m_pageTitles[i]).c_str(), valueColor, m_smallFont);
	}
	DrawFadeLine(x, kBoxY1 + textY - kTextGap * 0.5f, kBoxX2 - kBoxPad, kBoxY1 + textY - kTextGap * 0.5f + 2.0f);
	DrawWrapText(x, kBoxY1 + textY, kBoxX2 - kBoxPad - x, kTextLineHeight, m_detailText, labelColor, m_smallFont);
}
