#include "TitlePressUI.h"
#include "DxLib.h"
#include "UI/UIFont.h"
#include "Main/Game.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
	const char* const kText = "PRESS  A  BUTTON";
	const char* const kGlowPath = "data/UI/Menu/glow.png";
	constexpr float kX = 530.0f;//ロゴの下
	constexpr float kY = 660.0f;
	constexpr int kFontSize = 22;
	constexpr int kSpace = 8;
	constexpr float kBlinkSpeed = 0.06f;

	//押したとき(メニューの決定と同じ白く光って抜ける)
	constexpr int kOutFrame = 16;//大きくなりながら消える
	constexpr int kFlashFrame = 6;//最初の強い光
	constexpr float kOutScale = 0.22f;//大きくなる量
	constexpr float kGlowRadius = 3.0f;//文字のにじみ
	constexpr float kStreakWidth = 260.0f;//横に伸びる光(半分の幅)
	constexpr float kStreakGrow = 300.0f;
	constexpr float kStreakHeight = 22.0f;
}

TitlePressUI::~TitlePressUI()
{
	DeleteFontToHandle(m_font);
	DeleteGraph(m_glowHandle);
}

void TitlePressUI::Init()
{
	const float scale = Game::GetScale();
	m_font = UIFont::Create(static_cast<int>(kFontSize * scale), 3, DX_FONTTYPE_ANTIALIASING_4X4);
	SetFontSpaceToHandle(static_cast<int>(kSpace * scale), m_font);
	m_glowHandle = LoadGraph(kGlowPath);
	m_isVisible = false;
}

void TitlePressUI::Update()
{
	if (!m_isVisible)return;
	m_frame++;
	if (m_isDecided)m_decideFrame++;
}

void TitlePressUI::Draw()
{
	if (!m_isVisible)return;
	if (m_isDecided)
	{
		DrawDecide();
	}
	else
	{
		DrawBlink();
	}
	SetDrawMode(DX_DRAWMODE_NEAREST);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void TitlePressUI::DrawBlink()
{
	//ゆっくり明滅
	const float wave = 0.5f - 0.5f * std::cos(m_frame * kBlinkSpeed);
	const int alpha = static_cast<int>(40 + 215 * wave);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawPressText(1.0f, GetColor(225, 222, 218), 0.0f, 0.0f);
}

void TitlePressUI::DrawDecide()
{
	const float scale = Game::GetScale();
	float t = static_cast<float>(m_decideFrame) / kOutFrame;
	t = std::clamp(t, 0.0f, 1.0f);
	const float out = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
	const float fade = 1.0f - (1.0f - (1.0f - t) * (1.0f - t));
	float flash = 1.0f - static_cast<float>(m_decideFrame) / kFlashFrame;
	flash = std::clamp(flash, 0.0f, 1.0f);
	const float textScale = 1.0f + kOutScale * out;
	const unsigned int white = GetColor(255, 255, 255);

	SetDrawMode(DX_DRAWMODE_BILINEAR);

	//横に伸びる光
	const float centerX = Game::ScaleX(kX);
	const float centerY = Game::ScaleY(kY);
	const float streakW = (kStreakWidth + kStreakGrow * out) * scale;
	const float streakH = kStreakHeight * scale;
	SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(255 * (0.6f * flash + 0.25f * fade)));
	DrawExtendGraphF(centerX - streakW, centerY - streakH, centerX + streakW, centerY + streakH, m_glowHandle, TRUE);

	//文字
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * fade));
	DrawPressText(textScale, white, 0.0f, 0.0f);

	//にじむ光(まわりにずらして加算)
	const float r = kGlowRadius * scale * (1.0f + flash);
	const int glowAlpha = static_cast<int>(255 * (0.15f + 0.3f * flash) * fade);
	SetDrawBlendMode(DX_BLENDMODE_ADD, glowAlpha);
	for (int i = 0; i < 8; i++)
	{
		const float angle = DX_PI_F * 0.25f * i;
		DrawPressText(textScale, white, std::cos(angle) * r, std::sin(angle) * r);
	}
}

void TitlePressUI::DrawPressText(float scale, unsigned int color, float offsetX, float offsetY)
{
	const int width = GetDrawStringWidthToHandle(kText, static_cast<int>(strlen(kText)), m_font);
	const int size = GetFontSizeToHandle(m_font);
	const float x = Game::ScaleX(kX) + offsetX - width * scale * 0.5f;
	const float y = Game::ScaleY(kY) + offsetY - size * scale * 0.5f;
	DrawExtendStringFToHandle(x, y, scale, scale, kText, color, m_font);
}

void TitlePressUI::Show()
{
	if (m_isVisible)return;
	m_frame = 0;
	m_isVisible = true;
}

void TitlePressUI::Decide()
{
	if (m_isDecided)return;
	m_isDecided = true;
	m_decideFrame = 0;
}
