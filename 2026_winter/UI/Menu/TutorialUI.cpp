#include "TutorialUI.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "DxLib.h"
#include "Main/Game.h"

namespace
{
	//説明文の中で画像にするボタン(長い名前から先に調べる)
	struct ButtonDef
	{
		const char* name;
		const char* path;
	};
	constexpr int kButtonNum = 8;
	const ButtonDef kButtonDefs[kButtonNum] =
	{
		{ "RB", "data/UI/button/RB.png" },
		{ "LB", "data/UI/button/LB.png" },
		{ "RT", "data/UI/button/RT.png" },
		{ "LT", "data/UI/button/LT.png" },
		{ "X", "data/UI/button/X.png" },
		{ "Y", "data/UI/button/Y.png" },
		{ "A", "data/UI/button/A.png" },
		{ "B", "data/UI/button/B.png" },
	};
	constexpr int kCropAlpha = 16;//これより薄い所は余白

	//色(MenuUIと同じ)
	constexpr int kRedR = 230, kRedG = 45, kRedB = 70;
	constexpr int kShadeR = 8, kShadeG = 3, kShadeB = 8;

	//後ろ(白黒にして赤を掛け、暗くする)
	constexpr int kBackInFrame = 6;
	constexpr int kBackDarkAlpha = 115;
	constexpr float kGridTile = 64.0f;
	constexpr int kGridAlpha = 10;
	constexpr float kRainTile = 256.0f;
	constexpr float kRainSpeed = 0.004f;
	constexpr int kRainAlpha = 110;

	//真ん中の枠
	constexpr float kPanelX1 = 150.0f, kPanelY1 = 52.0f, kPanelX2 = 1130.0f, kPanelY2 = 648.0f;
	constexpr float kPanelFillInset = 4.0f;
	constexpr int kPanelFillAlpha = 200;
	const char* const kHeaderLabel = "チュートリアル";

	//動画
	constexpr float kMediaX1 = 210.0f, kMediaY1 = 110.0f, kMediaX2 = 1070.0f, kMediaY2 = 492.0f;
	constexpr float kMediaGap = 24.0f;
	constexpr float kCaptionHeight = 30.0f;
	constexpr float kMediaCorner = 14.0f;//角の鉤の長さ
	constexpr float kMediaCornerOut = 4.0f;

	//見出し・説明
	constexpr float kPageTitleY = 508.0f;
	constexpr float kTextLineY = 540.0f;
	constexpr float kTextLineHalfW = 200.0f;
	constexpr float kTextY = 554.0f;
	constexpr float kTextWidth = 840.0f;
	constexpr float kTextLineHeight = 30.0f;
	constexpr float kTextIconSize = 25.0f;
	constexpr float kTextIconPad = 3.0f;

	//送りの矢印・ページの菱形
	constexpr float kArrowY = 302.0f;
	constexpr float kArrowInset = 26.0f;
	constexpr float kArrowW = 12.0f, kArrowH = 14.0f;
	constexpr float kArrowSwing = 3.0f;
	constexpr float kArrowSwingSpeed = 0.12f;
	constexpr float kDiamondY = 626.0f;
	constexpr float kDiamondGap = 26.0f;
	constexpr float kDiamondOn = 7.0f, kDiamondOff = 5.0f;
	constexpr float kDiamondGlow = 18.0f;
	constexpr float kDiamondGlowSpeed = 0.1f;

	//下のボタン説明
	constexpr float kGuideY = 676.0f;
	constexpr float kGuideIconSize = 24.0f;
	constexpr float kGuideItemGap = 26.0f;
	constexpr int kGuidePlateAlpha = 217;

	//開く・閉じる
	constexpr int kOpenFrame = 10;
	constexpr int kOpenFlickerFrame = 5;
	constexpr float kOpenSlide = 24.0f;
	constexpr int kPanelDelay = 2;
	constexpr int kGuideDelay = 6;
	constexpr int kCloseFrame = 10;
	constexpr float kCloseSlide = 30.0f;
	constexpr int kCloseBackDelay = 4;
	constexpr int kCloseEndFrame = 14;

	//ページを替えたとき
	constexpr int kPageInFrame = 8;
	constexpr int kPageFlickerFrame = 4;
	constexpr float kPageSlide = 40.0f;
}

TutorialUI::~TutorialUI()
{
	DeleteGraph(m_backScreen);
	for (auto& button : m_buttons)
	{
		DeleteGraph(button.second);
	}
	for (int handle : m_buttonSources)
	{
		DeleteGraph(handle);
	}
}

void TutorialUI::Init()
{
	MenuUI::Init();
	m_backScreen = MakeScreen(Game::GetScreenWidth(), Game::GetScreenHeight(), FALSE);
	for (const auto& def : kButtonDefs)
	{
		const int handle = LoadCroppedGraph(def.path);
		if (handle >= 0)
		{
			m_buttons[def.name] = handle;
		}
	}
	m_openFrame = 0;
	m_closeFrame = -1;
}

int TutorialUI::LoadCroppedGraph(const char* path)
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

void TutorialUI::Update()
{
	MenuUI::Update();
	m_openFrame++;
	m_pageFrame++;
	if (m_closeFrame >= 0)
	{
		m_closeFrame++;
	}
}

void TutorialUI::SetPage(int index, int num, int dir)
{
	m_pageIndex = index;
	m_pageNum = num;
	if (dir != 0)
	{
		m_pageDir = dir;
		m_pageFrame = 0;
	}
}

void TutorialUI::SetContent(const std::string& title, const std::string& text, const std::vector<int>& media, const std::vector<std::string>& captions)
{
	m_pageTitle = title;
	m_pageText = text;
	m_media = media;
	m_captions = captions;
}

void TutorialUI::StartClose()
{
	if (m_closeFrame >= 0) return;
	m_closeFrame = 0;
}

bool TutorialUI::IsClosed() const
{
	return m_closeFrame >= kCloseEndFrame;
}

void TutorialUI::ApplyOpen(int delay, float dir)
{
	const int f = m_openFrame - delay;
	const float t = std::clamp(static_cast<float>(f) / kOpenFrame, 0.0f, 1.0f);
	const float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
	float flicker = 1.0f;
	if (f >= 0 && f < kOpenFlickerFrame && (f % 2) == 1)
	{
		flicker = 0.35f;
	}
	m_alpha = ease * flicker;
	m_offsetX = (1.0f - ease) * -kOpenSlide * dir;

	//閉じる: 右へ抜けながら消える
	if (m_closeFrame >= 0)
	{
		const float c = (std::min)(1.0f, static_cast<float>(m_closeFrame) / kCloseFrame);
		m_alpha *= 1.0f - c;
		m_offsetX += c * c * kCloseSlide;
	}
}

void TutorialUI::ApplyPageIn()
{
	const float t = (std::min)(1.0f, static_cast<float>(m_pageFrame) / kPageInFrame);
	const float ease = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
	float flicker = 1.0f;
	if (m_pageFrame < kPageFlickerFrame && (m_pageFrame % 2) == 1)
	{
		flicker = 0.4f;
	}
	m_alpha *= ease * flicker;
	m_offsetX += (1.0f - ease) * kPageSlide * m_pageDir;
}

void TutorialUI::Draw()
{
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	DrawBack();

	ApplyOpen(kPanelDelay, 1.0f);
	if (m_alpha > 0.0f)
	{
		DrawPanel();
	}

	ApplyOpen(kGuideDelay, 0.0f);
	if (m_alpha > 0.0f)
	{
		DrawTutorialGuide();
	}

	m_alpha = 1.0f;
	m_offsetX = 0.0f;
	SetDrawMode(DX_DRAWMODE_NEAREST);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetDrawBright(255, 255, 255);
}

void TutorialUI::DrawBack()
{
	float rate = (std::min)(1.0f, static_cast<float>(m_openFrame) / kBackInFrame);
	if (m_closeFrame >= 0)
	{
		rate *= 1.0f - std::clamp(static_cast<float>(m_closeFrame - kCloseBackDelay) / kCloseFrame, 0.0f, 1.0f);
	}
	if (rate <= 0.0f) return;

	//今の画面を写して白黒にし、赤を掛けて重ねる
	const int sw = Game::GetScreenWidth();
	const int sh = Game::GetScreenHeight();
	GetDrawScreenGraph(0, 0, sw, sh, m_backScreen);
	GraphFilter(m_backScreen, DX_GRAPH_FILTER_MONO, 0, 0);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * rate));
	SetDrawBright(kRedR, kRedG, kRedB);
	DrawGraph(0, 0, m_backScreen, FALSE);
	SetDrawBright(255, 255, 255);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kBackDarkAlpha * rate));
	DrawBox(0, 0, sw, sh, GetColor(0, 0, 0), TRUE);

	//格子とドットの雨(加算でうっすら)
	const float w = static_cast<float>(Game::kScreenWidth);
	const float h = static_cast<float>(Game::kScreenHeight);
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
	DrawTiled(m_gridHandle, 0, 0, w, h, kGridTile, 0.0f, 0.0f, kRedR, kRedG, kRedB, static_cast<int>(kGridAlpha * rate));
	DrawTiled(m_rainHandle, 0, 0, w, h, kRainTile, 0.0f, -m_frame * kRainSpeed, kRedR, kRedG, kRedB, static_cast<int>(kRainAlpha * rate));

	//周辺減光
	SetDrawBlendMode(DX_BLENDMODE_MUL, 255);
	DrawExtendGraph(0, 0, sw, sh, m_vignetteHandle, FALSE);
}

void TutorialUI::DrawPanel()
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(kPanelFillAlpha));
	DrawBox(ToScreenX(kPanelX1 + kPanelFillInset), ToScreenY(kPanelY1 + kPanelFillInset),
		ToScreenX(kPanelX2 - kPanelFillInset), ToScreenY(kPanelY2 - kPanelFillInset), GetColor(kShadeR, kShadeG, kShadeB), TRUE);
	DrawFrame(kPanelX1, kPanelY1, kPanelX2, kPanelY2, kRedR, kRedG, kRedB);
	DrawHeader(kPanelX1, kPanelY1, kPanelX2);

	//中身はページを替えたときに横から入る
	const float alphaBackup = m_alpha;
	const float offsetBackup = m_offsetX;
	ApplyPageIn();
	if (m_alpha > 0.0f)
	{
		DrawMedia();

		const unsigned int bright = GetColor(255, 236, 238);
		const float cx = Game::kScreenWidth * 0.5f;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
		const int titleW = GetDrawStringWidthToHandle(m_pageTitle.c_str(), static_cast<int>(m_pageTitle.size()), m_itemFont);
		DrawStringToHandle(ToScreenX(cx) - titleW / 2, ToScreenY(kPageTitleY), m_pageTitle.c_str(), bright, m_itemFont);
		DrawFadeLine(cx - kTextLineHalfW, kTextLineY, cx + kTextLineHalfW, kTextLineY + 2.0f);
		DrawRichTextCenter(cx, kTextY, kTextWidth, kTextLineHeight, m_pageText, GetColor(220, 150, 160), m_smallFont);
	}
	m_alpha = alphaBackup;
	m_offsetX = offsetBackup;

	DrawPageArrows();
	DrawPageDiamonds();
}

void TutorialUI::DrawHeader(float x1, float y1, float x2)
{
	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	const float hy1 = y1 + 8.0f, hy2 = y1 + 34.0f;
	const float ix1 = x1 + 8.0f, ix2 = x1 + 34.0f;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	//左のアイコン(小さい四角を並べる。MenuUIと同じ)
	DrawBox(ToScreenX(ix1), ToScreenY(hy1), ToScreenX(ix2), ToScreenY(hy2), red, FALSE);
	const float cell = (ix2 - ix1) / 4.0f;
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			if ((i * 3 + j * 5) % 3 == 0) continue;
			const float x = ix1 + cell * i + 2.0f;
			const float y = hy1 + cell * j + 2.0f;
			DrawBox(ToScreenX(x), ToScreenY(y), ToScreenX(x + cell - 3.0f), ToScreenY(y + cell - 3.0f), red, TRUE);
		}
	}
	//帯
	DrawBox(ToScreenX(x1 + 39.0f), ToScreenY(hy1), ToScreenX(x2 - 8.0f), ToScreenY(hy2), GetColor(205, 40, 62), TRUE);
	const unsigned int headColor = GetColor(255, 215, 220);
	DrawStringToHandle(ToScreenX(x1 + 53.0f), ToScreenY(hy1 + 4.0f), kHeaderLabel, headColor, m_smallFont);

	//右にページ数
	char pageText[16];
	snprintf(pageText, sizeof(pageText), "%d / %d", m_pageIndex + 1, m_pageNum);
	const int w = GetDrawStringWidthToHandle(pageText, static_cast<int>(strlen(pageText)), m_smallFont);
	DrawStringToHandle(ToScreenX(x2 - 20.0f) - w, ToScreenY(hy1 + 4.0f), pageText, headColor, m_smallFont);
}

void TutorialUI::DrawMedia()
{
	const int n = static_cast<int>(m_media.size());
	if (n == 0) return;

	//16:9 で1つか2つを横に並べて収める
	float gap = 0.0f;
	float captionH = 0.0f;
	if (n > 1)
	{
		gap = kMediaGap;
		if (!m_captions.empty())
		{
			captionH = kCaptionHeight;
		}
	}
	const float areaW = kMediaX2 - kMediaX1;
	const float areaH = kMediaY2 - kMediaY1 - captionH;
	float w = (areaW - gap * (n - 1)) / n;
	float h = w * 9.0f / 16.0f;
	if (h > areaH)
	{
		h = areaH;
		w = h * 16.0f / 9.0f;
	}
	const float total = w * n + gap * (n - 1);
	const float left = kMediaX1 + (areaW - total) * 0.5f;
	const float top = kMediaY1 + (areaH - h) * 0.5f;

	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	for (int i = 0; i < n; ++i)
	{
		const float x = left + (w + gap) * i;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
		DrawBox(ToScreenX(x), ToScreenY(top), ToScreenX(x + w), ToScreenY(top + h), GetColor(5, 2, 5), TRUE);
		DrawExtendGraph(ToScreenX(x), ToScreenY(top), ToScreenX(x + w), ToScreenY(top + h), m_media[i], TRUE);

		//細い枠と四隅の鉤
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(140));
		DrawBox(ToScreenX(x) - 1, ToScreenY(top) - 1, ToScreenX(x + w) + 1, ToScreenY(top + h) + 1, red, FALSE);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
		const float o = kMediaCornerOut;
		const float k = kMediaCorner;
		const float cxs[4] = { x - o, x + w + o, x - o, x + w + o };
		const float cys[4] = { top - o, top - o, top + h + o, top + h + o };
		const float sxs[4] = { 1.0f, -1.0f, 1.0f, -1.0f };
		const float sys[4] = { 1.0f, 1.0f, -1.0f, -1.0f };
		const float thick = 2.0f * Game::GetScale();
		for (int c = 0; c < 4; ++c)
		{
			const float px = static_cast<float>(ToScreenX(cxs[c]));
			const float py = static_cast<float>(ToScreenY(cys[c]));
			DrawLineAA(px, py, static_cast<float>(ToScreenX(cxs[c] + k * sxs[c])), py, red, thick);
			DrawLineAA(px, py, px, static_cast<float>(ToScreenY(cys[c] + k * sys[c])), red, thick);
		}

		//下に見出し
		if (captionH > 0.0f && i < static_cast<int>(m_captions.size()))
		{
			const float cy = top + h + 8.0f;
			SetDrawBright(kRedR, kRedG, kRedB);
			DrawExtendGraph(ToScreenX(x - 2.0f), ToScreenY(cy), ToScreenX(x + 6.0f), ToScreenY(cy + 22.0f), m_bracketHandle, TRUE);
			SetDrawBright(255, 255, 255);
			DrawStringToHandle(ToScreenX(x + 12.0f), ToScreenY(cy + 2.0f), m_captions[i].c_str(), GetColor(255, 236, 238), m_smallFont);
		}
	}
}

void TutorialUI::DrawPageArrows()
{
	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	const float swing = kArrowSwing * std::sin(m_frame * kArrowSwingSpeed);
	const float cy = static_cast<float>(ToScreenY(kArrowY));
	const float aw = kArrowW * Game::GetScale();
	const float ah = kArrowH * Game::GetScale();
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	if (m_pageIndex > 0)
	{
		const float x = static_cast<float>(ToScreenX(kPanelX1 + kArrowInset - swing));
		DrawTriangleAA(x, cy - ah, x - aw, cy, x, cy + ah, red, TRUE);
	}
	if (m_pageIndex + 1 < m_pageNum)
	{
		const float x = static_cast<float>(ToScreenX(kPanelX2 - kArrowInset + swing));
		DrawTriangleAA(x, cy - ah, x + aw, cy, x, cy + ah, red, TRUE);
	}
}

void TutorialUI::DrawPageDiamonds()
{
	if (m_pageNum <= 1) return;
	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	const float x0 = Game::kScreenWidth * 0.5f - kDiamondGap * (m_pageNum - 1) * 0.5f;
	const float cy = static_cast<float>(ToScreenY(kDiamondY));
	const float scale = Game::GetScale();
	for (int i = 0; i < m_pageNum; ++i)
	{
		const float cx = static_cast<float>(ToScreenX(x0 + kDiamondGap * i));
		if (i == m_pageIndex)
		{
			//光(加算)
			const float pulse = 0.5f + 0.5f * std::sin(m_frame * kDiamondGlowSpeed);
			const float g = kDiamondGlow * scale;
			SetDrawBlendMode(DX_BLENDMODE_ADD, Alpha(static_cast<int>(90 + 60 * pulse)));
			SetDrawBright(kRedR, kRedG, kRedB);
			DrawExtendGraph(static_cast<int>(cx - g), static_cast<int>(cy - g), static_cast<int>(cx + g), static_cast<int>(cy + g), m_glowHandle, TRUE);
			SetDrawBright(255, 255, 255);
			const float d = kDiamondOn * scale;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
			DrawQuadrangleAA(cx, cy - d, cx + d, cy, cx, cy + d, cx - d, cy, GetColor(255, 90, 110), TRUE);
		}
		else
		{
			const float d = kDiamondOff * scale;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(200));
			DrawQuadrangleAA(cx, cy - d, cx + d, cy, cx, cy + d, cx - d, cy, red, FALSE, 1.2f * scale);
		}
	}
}

void TutorialUI::DrawTutorialGuide()
{
	struct GuideItem
	{
		const char* button;
		const char* label;
	};
	std::vector<GuideItem> items;
	if (m_pageIndex + 1 < m_pageNum)
	{
		items = { { "A", "次へ" }, { nullptr, "←→ ページ" }, { "B", "閉じる" } };
	}
	else
	{
		items = { { "A", "閉じる" }, { nullptr, "← 前へ" } };
	}

	//全体の幅を出して真ん中にそろえる
	const float scale = Game::GetScale();
	std::vector<float> widths;
	float total = 0.0f;
	for (const auto& item : items)
	{
		float w = GetDrawStringWidthToHandle(item.label, static_cast<int>(strlen(item.label)), m_smallFont) / scale + kGuideItemGap;
		if (item.button != nullptr)
		{
			w += kGuideIconSize + 6.0f;
		}
		widths.push_back(w);
		total += w;
	}
	float x = Game::kScreenWidth * 0.5f - total * 0.5f;
	const float iconY = kGuideY - kGuideIconSize * 0.5f;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(kGuidePlateAlpha));
	DrawBox(ToScreenX(x - 12.0f), ToScreenY(iconY - 2.0f), ToScreenX(x + total - kGuideItemGap + 12.0f), ToScreenY(iconY + kGuideIconSize + 2.0f), GetColor(10, 4, 8), TRUE);

	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	for (int i = 0; i < static_cast<int>(items.size()); ++i)
	{
		float textX = x;
		if (items[i].button != nullptr)
		{
			const auto it = m_buttons.find(items[i].button);
			if (it != m_buttons.end())
			{
				DrawExtendGraph(ToScreenX(x), ToScreenY(iconY), ToScreenX(x + kGuideIconSize), ToScreenY(iconY + kGuideIconSize), it->second, TRUE);
			}
			textX += kGuideIconSize + 6.0f;
		}
		DrawStringToHandle(ToScreenX(textX), ToScreenY(iconY + 2.0f), items[i].label, red, m_smallFont);
		x += widths[i];
	}
}

std::vector<TutorialUI::Token> TutorialUI::Tokenize(const std::string& text) const
{
	std::vector<Token> tokens;
	size_t pos = 0;
	while (pos < text.size())
	{
		//Shift-JISの2バイト文字(2バイト目に英字が来るので先に分ける)
		const unsigned char c = static_cast<unsigned char>(text[pos]);
		if ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC))
		{
			const size_t len = (std::min)(static_cast<size_t>(2), text.size() - pos);
			tokens.push_back({ text.substr(pos, len), -1 });
			pos += len;
			continue;
		}
		//ボタンの名前
		bool isButton = false;
		for (const auto& def : kButtonDefs)
		{
			const size_t len = strlen(def.name);
			if (text.compare(pos, len, def.name) != 0) continue;
			const auto it = m_buttons.find(def.name);
			if (it == m_buttons.end()) continue;
			tokens.push_back({ "", it->second });
			pos += len;
			isButton = true;
			break;
		}
		if (isButton) continue;
		tokens.push_back({ text.substr(pos, 1), -1 });
		pos++;
	}
	return tokens;
}

float TutorialUI::TokenWidth(const Token& token, int font) const
{
	const float scale = Game::GetScale();
	if (token.buttonHandle < 0)
	{
		return static_cast<float>(GetDrawStringWidthToHandle(token.str.c_str(), static_cast<int>(token.str.size()), font));
	}
	int w = 0, h = 1;
	GetGraphSize(token.buttonHandle, &w, &h);
	return (kTextIconSize * w / h + kTextIconPad * 2.0f) * scale;
}

void TutorialUI::DrawRichTextCenter(float cx, float y, float width, float lineHeight, const std::string& text, unsigned int color, int font)
{
	const float scale = Game::GetScale();
	const float maxW = width * scale;

	//幅で行に分ける(画面のピクセルで測る)
	std::vector<std::vector<Token>> lines(1);
	std::vector<float> lineWidths(1, 0.0f);
	for (const auto& token : Tokenize(text))
	{
		const float w = TokenWidth(token, font);
		//句読点は行の頭にしない(前の行にはみ出させる)
		const bool isPunct = token.str == "。" || token.str == "、" || token.str == "」" || token.str == "）";
		if (lineWidths.back() + w > maxW && !lines.back().empty() && !isPunct)
		{
			lines.emplace_back();
			lineWidths.push_back(0.0f);
		}
		lines.back().push_back(token);
		lineWidths.back() += w;
	}

	const float iconH = kTextIconSize * scale;
	const float fontH = static_cast<float>(GetFontSizeToHandle(font));
	for (int i = 0; i < static_cast<int>(lines.size()); ++i)
	{
		float x = ToScreenX(cx) - lineWidths[i] * 0.5f;
		const int lineY = ToScreenY(y + lineHeight * i);
		for (const auto& token : lines[i])
		{
			const float w = TokenWidth(token, font);
			if (token.buttonHandle < 0)
			{
				DrawStringToHandle(static_cast<int>(x), lineY, token.str.c_str(), color, font);
			}
			else
			{
				const float pad = kTextIconPad * scale;
				const float iconY = lineY + (fontH - iconH) * 0.5f;
				DrawExtendGraphF(x + pad, iconY, x + w - pad, iconY + iconH, token.buttonHandle, TRUE);
			}
			x += w;
		}
	}
}
