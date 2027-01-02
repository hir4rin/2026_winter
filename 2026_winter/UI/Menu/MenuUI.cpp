#include "MenuUI.h"
#include <cmath>
#include <cstring>
#include <algorithm>
#include "DxLib.h"
#include "Main/Game.h"
#include "UI/UIFont.h"
#include "Main/System.h"

namespace
{
	const char* const kFramePath = "data/UI/Menu/frame9.png";
	const char* const kSelectBasePath = "data/UI/Menu/select_base.png";
	const char* const kHalftonePath = "data/UI/Menu/halftone.png";
	const char* const kGlowPath = "data/UI/Menu/glow.png";
	const char* const kBracketPath = "data/UI/Menu/bracket.png";
	const char* const kLineFadePath = "data/UI/Menu/line_fade.png";
	const char* const kGridPath = "data/UI/Menu/grid.png";
	const char* const kRainPath = "data/UI/Menu/rain.png";
	const char* const kVignettePath = "data/UI/Menu/vignette.png";
	const char* const kButtonAPath = "data/UI/button/A.png";
	const char* const kButtonBPath = "data/UI/button/B.png";

	constexpr int kTitleFontSize = 22;
	constexpr int kItemFontSize = 22;
	constexpr int kSmallFontSize = 17;
	constexpr int kFontThick = 6;

	//色
	constexpr int kRedR = 230, kRedG = 45, kRedB = 70;
	constexpr int kBgR = 14, kBgG = 8, kBgB = 16;

	//枠(9スライス)
	constexpr int kFrameSize = 48;
	constexpr int kFrameCorner = 16;

	//背景
	constexpr float kGridTile = 64.0f;
	constexpr int kGridAlpha = 14;
	constexpr float kRainTile = 256.0f;
	constexpr float kRainSpeed = 0.004f;//1フレームに流れる量(タイル単位)
	constexpr int kRainAlpha = 170;

	//タイトル
	constexpr float kTitleLineY = 40.0f;
	constexpr float kTitleLineX1 = 70.0f;
	constexpr float kTitleLineX2 = 1210.0f;
	constexpr float kTitleTextY = 50.0f;
	constexpr int kTitleSpace = 6;

	//左のパネル
	constexpr float kListX1 = 57.0f, kListY1 = 117.0f, kListX2 = 417.0f, kListY2 = 623.0f;
	constexpr float kListHeaderY1 = 125.0f, kListHeaderY2 = 151.0f;
	constexpr float kListIconX1 = 65.0f, kListIconX2 = 91.0f;
	constexpr float kListHeaderX1 = 96.0f, kListHeaderX2 = 409.0f;
	constexpr float kItemX = 92.0f;
	constexpr float kItemBracketX = 64.0f;
	constexpr float kItemStartY = 172.0f;
	constexpr float kItemPitch = 44.0f;
	constexpr float kItemHeight = 36.0f;
	constexpr float kSelectX1 = 66.0f, kSelectX2 = 412.0f;
	constexpr float kItemPitchLabeled = 66.0f;//札があるときの項目の間隔
	constexpr float kItemHeightLabeled = 58.0f;
	constexpr float kItemNameOffsetY = 22.0f;//札の下の名前のずれ
	constexpr float kItemLabelOffsetY = -3.0f;//札を少し上へ
	constexpr float kItemClipRight = 404.0f;//これより右は描かない

	//右のパネル
	constexpr float kDetailX1 = 460.0f, kDetailY1 = 117.0f, kDetailX2 = 1037.0f, kDetailY2 = 493.0f;
	constexpr float kDetailPad = 16.0f;
	constexpr float kDetailNameY = 168.0f;
	constexpr float kDetailTextY = 222.0f;
	constexpr float kDetailLineHeight = 30.0f;

	//右のパネル(画像モード)
	constexpr float kImageX1 = 460.0f, kImageY1 = 117.0f, kImageX2 = 1210.0f, kImageY2 = 623.0f;
	constexpr float kImageInset = 6.0f;
	constexpr int kBigFontSize = 32;
	constexpr int kShadeR = 10, kShadeG = 4, kShadeB = 8;
	constexpr float kImageTextX = kImageX1 + 30.0f;
	constexpr float kImageNameY = kImageY2 - 216.0f;
	constexpr float kImageLineY = kImageY2 - 172.0f;
	constexpr float kImageTextY = kImageY2 - 158.0f;
	constexpr float kImageTextWidth = 640.0f;
	constexpr float kImageTextLineHeight = 27.0f;
	constexpr float kImageNoteY = kImageY2 - 62.0f;
	//画像の切り替え(斜めに斬って替わる)
	constexpr int kSlashFrame = 10;
	constexpr int kSlashFlashFrame = 12;
	constexpr float kSlashSlantRate = 0.5f;//高さに対する斜めの幅
	//文字が右から入る
	constexpr int kTextInFrame = 10;
	constexpr float kTextInX = 16.0f;

	//下のボタン説明
	constexpr float kGuideY = 676.0f;
	constexpr float kGuideLineX1 = 380.0f, kGuideLineX2 = 900.0f;
	constexpr float kGuideIconSize = 24.0f;

	//選択帯のアニメ
	constexpr float kGlowPulseSpeed = 0.08f;
	//前の項目から滑ってくる
	constexpr int kSlideFrame = 7;
	//文字が飛び出す
	constexpr float kTextPopX = 8.0f;
	constexpr int kTextPopFrame = 10;
	constexpr int kTextBackFrame = 8;
	constexpr float kTextPopBack = 2.2f;//イーズアウトバックの戻りの強さ
	//バーを横切る光の帯
	constexpr int kSheenPeriod = 90;
	constexpr int kSheenFrame = 24;
	constexpr int kSheenPhase = 60;//選んでから最初に流れるまでを短くする
	constexpr float kSheenHalfWidth = 30.0f;
	constexpr float kSheenSlant = 12.0f;
	constexpr float kSheenOut = 60.0f;//バーの外から入って外へ抜ける
	constexpr int kSheenAlpha = 140;
	//決定
	constexpr int kDecideFlashFrame = 4;
	//一覧の入れ替え(上の項目から順に入ってくる)
	constexpr float kListInX = 120.0f;
	constexpr int kListInFrame = 10;
	constexpr int kListInStep = 3;
	constexpr int kDecideOutStart = 5;
	constexpr int kDecideOutFrame = 14;
	constexpr float kDecideOutX = 260.0f;
	constexpr int kDecideDimFrame = 10;
	constexpr float kDecideDimRate = 0.75f;
}

MenuUI::~MenuUI()
{
	DeleteGraph(m_frameHandle);
	DeleteGraph(m_selectBaseHandle);
	DeleteGraph(m_halftoneHandle);
	DeleteGraph(m_glowHandle);
	DeleteGraph(m_bracketHandle);
	DeleteGraph(m_lineFadeHandle);
	DeleteGraph(m_gridHandle);
	DeleteGraph(m_rainHandle);
	DeleteGraph(m_vignetteHandle);
	DeleteGraph(m_buttonAHandle);
	DeleteGraph(m_buttonBHandle);
	DeleteFontToHandle(m_titleFont);
	DeleteFontToHandle(m_itemFont);
	DeleteFontToHandle(m_smallFont);
	if (m_bigFont >= 0) DeleteFontToHandle(m_bigFont);
}

void MenuUI::Init()
{
	m_frameHandle = LoadGraph(kFramePath);
	m_selectBaseHandle = LoadGraph(kSelectBasePath);
	m_halftoneHandle = LoadGraph(kHalftonePath);
	m_glowHandle = LoadGraph(kGlowPath);
	m_bracketHandle = LoadGraph(kBracketPath);
	m_lineFadeHandle = LoadGraph(kLineFadePath);
	m_gridHandle = LoadGraph(kGridPath);
	m_rainHandle = LoadGraph(kRainPath);
	m_vignetteHandle = LoadGraph(kVignettePath);
	m_buttonAHandle = LoadGraph(kButtonAPath);
	m_buttonBHandle = LoadGraph(kButtonBPath);

	const float scale = Game::GetScale();
	m_titleFont = UIFont::Create(static_cast<int>(kTitleFontSize * scale), kFontThick, DX_FONTTYPE_ANTIALIASING_4X4);
	m_itemFont = UIFont::Create(static_cast<int>(kItemFontSize * scale), kFontThick, DX_FONTTYPE_ANTIALIASING_4X4);
	m_smallFont = UIFont::Create(static_cast<int>(kSmallFontSize * scale), kFontThick, DX_FONTTYPE_ANTIALIASING_4X4);
	SetFontSpaceToHandle(static_cast<int>(kTitleSpace * scale), m_titleFont);
	SetFontSpaceToHandle(static_cast<int>(3 * scale), m_itemFont);
	SetFontSpaceToHandle(static_cast<int>(1 * scale), m_smallFont);
}

void MenuUI::Update()
{
	m_frame++;
	m_selectFrame++;
	if (m_decideFrame >= 0) m_decideFrame++;
	m_detailFrame++;
	m_listFrame++;
}

void MenuUI::ChangeList(const std::vector<std::string>& items, const std::vector<std::string>& labels, int cursor, bool isForward)
{
	m_items = items;
	m_itemLabels = labels;
	m_cursor = cursor;
	m_prevCursor = -1;
	m_selectFrame = 0;
	m_listFrame = 0;
	m_listInDir = -1.0f;
	if (isForward)
	{
		m_listInDir = 1.0f;
	}
}

float MenuUI::ItemInRate(int index) const
{
	const float t = std::clamp(static_cast<float>(m_listFrame - kListInStep * index) / kListInFrame, 0.0f, 1.0f);
	const float inv = 1.0f - t;
	return 1.0f - inv * inv * inv;
}

void MenuUI::SetDetailImageMode(bool isEnable)
{
	m_isDetailImageMode = isEnable;
	if (isEnable && m_bigFont < 0)
	{
		const float scale = Game::GetScale();
		m_bigFont = UIFont::Create(static_cast<int>(kBigFontSize * scale), kFontThick, DX_FONTTYPE_ANTIALIASING_4X4);
		SetFontSpaceToHandle(static_cast<int>(4 * scale), m_bigFont);
	}
}

void MenuUI::SetCursor(int cursor)
{
	if (cursor == m_cursor) return;
	m_prevCursor = m_cursor;
	m_cursor = cursor;
	m_selectFrame = 0;

	//開いた直後に合わせるときは鳴らさない
	if (m_frame <= 0) return;
	//画像モードは画像の切り替えの音
	if (m_isDetailImageMode)
	{
		System::GetInstance().GetSoundManager().PlaySE("ImageSwitch");
	}
	else
	{
		System::GetInstance().GetSoundManager().PlaySE("Cursor");
	}
}

void MenuUI::StartDecide()
{
	if (m_decideFrame >= 0) return;
	m_decideFrame = 0;
	System::GetInstance().GetSoundManager().PlaySE("Decide");
}

float MenuUI::ItemTextOffsetX(int index) const
{
	if (index == m_cursor)
	{
		const float t = (std::min)(1.0f, static_cast<float>(m_selectFrame) / kTextPopFrame) - 1.0f;
		return kTextPopX * (1.0f + (kTextPopBack + 1.0f) * t * t * t + kTextPopBack * t * t);
	}
	if (index == m_prevCursor)
	{
		const float t = (std::min)(1.0f, static_cast<float>(m_selectFrame) / kTextBackFrame);
		const float inv = 1.0f - t;
		return kTextPopX * inv * inv * inv;
	}
	return 0.0f;
}

float MenuUI::SelectBarY() const
{
	const float y = kItemStartY + ItemPitch() * m_cursor;
	if (m_prevCursor < 0) return y;
	const float prevY = kItemStartY + ItemPitch() * m_prevCursor;
	const float t = (std::min)(1.0f, static_cast<float>(m_selectFrame) / kSlideFrame);
	const float inv = 1.0f - t;
	return y + (prevY - y) * inv * inv * inv;
}

void MenuUI::SetDetail(const std::string& header, const std::string& name, const std::string& text, int image)
{
	if (name != m_detailName && !m_detailName.empty())
	{
		m_prevDetailName = m_detailName;
		m_prevDetailImage = m_detailImage;
		m_detailFrame = 0;
	}
	m_detailImage = image;
	m_detailHeader = header;
	m_detailName = name;
	m_detailText = text;
}

void MenuUI::Draw()
{
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	DrawBackground();
	DrawTitle(kTitleLineX1, kTitleLineX2);
	DrawListPanel();
	DrawDetailPanel();
	DrawGuide();
	SetDrawMode(DX_DRAWMODE_NEAREST);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetDrawBright(255, 255, 255);
}

void MenuUI::DrawBackground()
{
	const float w = static_cast<float>(Game::kScreenWidth);
	const float h = static_cast<float>(Game::kScreenHeight);
	DrawBox(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), GetColor(kBgR, kBgG, kBgB), TRUE);

	//斜めの格子(加算でうっすら)
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
	DrawTiled(m_gridHandle, 0, 0, w, h, kGridTile, 0.0f, 0.0f, kRedR, kRedG, kRedB, kGridAlpha);
	//流れるドット
	DrawTiled(m_rainHandle, 0, 0, w, h, kRainTile, 0.0f, -m_frame * kRainSpeed, kRedR, kRedG, kRedB, kRainAlpha);

	//周辺減光(乗算)
	SetDrawBlendMode(DX_BLENDMODE_MUL, 255);
	DrawExtendGraph(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), m_vignetteHandle, FALSE);
}

void MenuUI::DrawTitle(float x1, float x2)
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawFadeLine(x1, kTitleLineY - 2, x2, kTitleLineY + 2);

	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	//両端の丸と中央の菱形
	DrawCircleAA(static_cast<float>(ToScreenX(x1)), static_cast<float>(ToScreenY(kTitleLineY)), 4.0f * Game::GetScale(), 16, red, FALSE);
	DrawCircleAA(static_cast<float>(ToScreenX(x2)), static_cast<float>(ToScreenY(kTitleLineY)), 4.0f * Game::GetScale(), 16, red, FALSE);
	const float cx = static_cast<float>(ToScreenX((x1 + x2) * 0.5f));
	const float cy = static_cast<float>(ToScreenY(kTitleLineY));
	const float d = 5.0f * Game::GetScale();
	DrawQuadrangleAA(cx, cy - d * 1.6f, cx + d, cy, cx, cy + d * 1.6f, cx - d, cy, red, TRUE);

	const int width = GetDrawStringWidthToHandle(m_title.c_str(), static_cast<int>(m_title.size()), m_titleFont);
	DrawStringToHandle(static_cast<int>(cx) - width / 2, ToScreenY(kTitleTextY), m_title.c_str(), red, m_titleFont);
}

void MenuUI::DrawListPanel()
{
	DrawFrame(kListX1, kListY1, kListX2, kListY2, kRedR, kRedG, kRedB);

	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	//見出しの左のアイコン(仮で小さい四角を並べる)
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawBox(ToScreenX(kListIconX1), ToScreenY(kListHeaderY1), ToScreenX(kListIconX2), ToScreenY(kListHeaderY2), red, FALSE);
	const float cell = (kListIconX2 - kListIconX1) / 4.0f;
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j)
		{
			if ((i * 3 + j * 5) % 3 == 0) continue;
			const float x = kListIconX1 + cell * i + 2.0f;
			const float y = kListHeaderY1 + cell * j + 2.0f;
			DrawBox(ToScreenX(x), ToScreenY(y), ToScreenX(x + cell - 3.0f), ToScreenY(y + cell - 3.0f), red, TRUE);
		}
	}
	//見出しの帯
	DrawBox(ToScreenX(kListHeaderX1), ToScreenY(kListHeaderY1), ToScreenX(kListHeaderX2), ToScreenY(kListHeaderY2), GetColor(205, 40, 62), TRUE);
	DrawStringToHandle(ToScreenX(kListHeaderX1 + 14.0f), ToScreenY(kListHeaderY1 + 4.0f), m_listHeader.c_str(), GetColor(255, 215, 220), m_smallFont);

	//決定したら選んでいない項目を暗くする
	float dim = 1.0f;
	if (m_decideFrame >= 0)
	{
		const float t = (std::min)(1.0f, static_cast<float>(m_decideFrame) / kDecideDimFrame);
		dim = 1.0f - kDecideDimRate * (1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t));
	}

	const float alphaBackup = m_alpha;
	for (int i = 0; i < static_cast<int>(m_items.size()); ++i)
	{
		if (i == m_cursor) continue;
		const float y = kItemStartY + ItemPitch() * i;
		const float inRate = ItemInRate(i);
		const float inX = kListInX * m_listInDir * (1.0f - inRate);
		m_alpha = alphaBackup * inRate;
		SetDrawArea(ToScreenX(kListX1 + 4.0f), ToScreenY(kListY1), ToScreenX(kListX2 - 4.0f), ToScreenY(kListY2));
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(static_cast<int>(200 * dim)));
		SetDrawBright(kRedR, kRedG, kRedB);
		DrawExtendGraph(ToScreenX(kItemBracketX + inX), ToScreenY(y), ToScreenX(kItemBracketX + inX + 12.0f), ToScreenY(y + ItemHeight()), m_bracketHandle, TRUE);
		SetDrawBright(255, 255, 255);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(static_cast<int>(255 * dim)));
		DrawItemText(i, kItemX + ItemTextOffsetX(i) + inX, y + 6.0f, red, GetColor(170, 40, 58));
		SetDrawAreaFull();
	}
	m_alpha = alphaBackup;

	if (m_cursor < 0 || m_cursor >= static_cast<int>(m_items.size())) return;

	//決定: 白く光ってから右へ抜ける
	float flash = 0.0f;
	const float cursorInRate = ItemInRate(m_cursor);
	float outX = kListInX * m_listInDir * (1.0f - cursorInRate);
	m_alpha *= cursorInRate;
	//パネルの外へ出た分は描かない
	const bool isClip = m_decideFrame >= 0 || cursorInRate < 1.0f;
	if (isClip)
	{
		SetDrawArea(ToScreenX(kListX1 + 4.0f), ToScreenY(kListY1), ToScreenX(kListX2 - 4.0f), ToScreenY(kListY2));
	}
	if (m_decideFrame >= 0)
	{
		flash = (m_decideFrame < kDecideFlashFrame)
			? 1.0f - static_cast<float>(m_decideFrame) / 6.0f
			: (std::max)(0.0f, 0.35f - static_cast<float>(m_decideFrame - kDecideFlashFrame) / 20.0f);
		const float t = std::clamp(static_cast<float>(m_decideFrame - kDecideOutStart) / kDecideOutFrame, 0.0f, 1.0f);
		const float out = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
		outX += kDecideOutX * out;
		m_alpha *= 1.0f - out;
	}

	const float barY = SelectBarY();
	DrawSelectBar(kSelectX1 + outX, barY, kSelectX2 - kSelectX1, ItemHeight());
	if (flash > 0.0f)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, Alpha(static_cast<int>(255 * flash)));
		DrawBox(ToScreenX(kSelectX1 + outX), ToScreenY(barY), ToScreenX(kSelectX2 + outX), ToScreenY(barY + ItemHeight()), GetColor(255, 220, 228), TRUE);
	}
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawItemText(m_cursor, kItemX + ItemTextOffsetX(m_cursor) + outX, barY + 6.0f, GetColor(255, 236, 238), GetColor(255, 180, 190));

	m_alpha = alphaBackup;
	if (isClip)
	{
		SetDrawAreaFull();
	}
}

bool MenuUI::HasItemLabels() const
{
	for (const std::string& label : m_itemLabels)
	{
		if (!label.empty()) return true;
	}
	return false;
}

float MenuUI::ItemPitch() const
{
	if (IsTallItems())
	{
		return kItemPitchLabeled;
	}
	return kItemPitch;
}

float MenuUI::ItemHeight() const
{
	if (IsTallItems())
	{
		return kItemHeightLabeled;
	}
	return kItemHeight;
}

void MenuUI::DrawItemText(int index, float x, float y, unsigned int color, unsigned int labelColor)
{
	//枠からはみ出さないように切る
	RECT area;
	GetDrawArea(&area);
	SetDrawArea(area.left, area.top, (std::min)(static_cast<int>(area.right), ToScreenX(kItemClipRight)), area.bottom);

	//札があるときは上に札、下に名前
	float nameY = y;
	if (HasItemLabels())
	{
		nameY += kItemNameOffsetY;
	}
	if (index < static_cast<int>(m_itemLabels.size()) && !m_itemLabels[index].empty())
	{
		DrawStringToHandle(ToScreenX(x), ToScreenY(y + kItemLabelOffsetY), m_itemLabels[index].c_str(), labelColor, m_smallFont);
	}
	DrawStringToHandle(ToScreenX(x), ToScreenY(nameY), m_items[index].c_str(), color, m_itemFont);

	SetDrawArea(area.left, area.top, area.right, area.bottom);
}

void MenuUI::DrawSelectBar(float x, float y, float w, float h)
{
	//光(加算)
	const float pulse = 0.5f + 0.5f * std::sin(m_frame * kGlowPulseSpeed);
	SetDrawBlendMode(DX_BLENDMODE_ADD, Alpha(static_cast<int>(35 + 30 * pulse)));
	SetDrawBright(kRedR, kRedG / 2, kRedB / 2);
	DrawExtendGraph(ToScreenX(x - 10.0f), ToScreenY(y - 8.0f), ToScreenX(x + w + 10.0f), ToScreenY(y + h + 8.0f), m_glowHandle, TRUE);

	//ベース(左が濃い向きに反転して描く)
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(220));
	SetDrawBright(kRedR, kRedG, kRedB);
	const float sx1 = static_cast<float>(ToScreenX(x));
	const float sx2 = static_cast<float>(ToScreenX(x + w));
	const float sy1 = static_cast<float>(ToScreenY(y));
	const float sy2 = static_cast<float>(ToScreenY(y + h));
	DrawModiGraphF(sx2, sy1, sx1, sy1, sx1, sy2, sx2, sy2, m_selectBaseHandle, TRUE);
	SetDrawBright(255, 255, 255);

	//網点を暗く重ねる
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawTiled(m_halftoneHandle, x, y, x + w, y + h, 6.0f, 0.0f, 0.0f, 40, 0, 10, 90);

	//左端の明るい縦線
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawBox(ToScreenX(x), ToScreenY(y), ToScreenX(x + 3.0f), ToScreenY(y + h), GetColor(255, 90, 110), TRUE);

	//斜めの光の帯が左から右へ横切る
	const int sheenF = (m_frame + kSheenPhase) % kSheenPeriod;
	if (sheenF < kSheenFrame)
	{
		const float p = static_cast<float>(sheenF) / kSheenFrame;
		const float cx = x - kSheenOut + (w + kSheenOut * 2.0f) * p;
		RECT area;
		GetDrawArea(&area);
		SetDrawArea((std::max)(static_cast<int>(area.left), ToScreenX(x)), (std::max)(static_cast<int>(area.top), ToScreenY(y)),
			(std::min)(static_cast<int>(area.right), ToScreenX(x + w)), (std::min)(static_cast<int>(area.bottom), ToScreenY(y + h)));
		SetDrawBlendMode(DX_BLENDMODE_ADD, Alpha(kSheenAlpha));
		SetDrawBright(255, 190, 200);
		const float x1 = cx - kSheenHalfWidth, x2 = cx + kSheenHalfWidth;
		DrawModiGraphF(
			static_cast<float>(ToScreenX(x1 + kSheenSlant)), static_cast<float>(ToScreenY(y)),
			static_cast<float>(ToScreenX(x2 + kSheenSlant)), static_cast<float>(ToScreenY(y)),
			static_cast<float>(ToScreenX(x2 - kSheenSlant)), static_cast<float>(ToScreenY(y + h)),
			static_cast<float>(ToScreenX(x1 - kSheenSlant)), static_cast<float>(ToScreenY(y + h)),
			m_glowHandle, TRUE);
		SetDrawBright(255, 255, 255);
		SetDrawArea(area.left, area.top, area.right, area.bottom);
	}
}

void MenuUI::DrawDetailPanel()
{
	if (m_isDetailImageMode)
	{
		DrawDetailImagePanel();
		return;
	}
	DrawFrame(kDetailX1, kDetailY1, kDetailX2, kDetailY2, kRedR, kRedG, kRedB);

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	const float hx = kDetailX1 + kDetailPad;
	DrawHeaderLine(hx, kDetailY1 + 10.0f, kDetailX2 - kDetailPad, m_detailHeader);

	DrawStringToHandle(ToScreenX(hx + 8.0f), ToScreenY(kDetailNameY), m_detailName.c_str(), GetColor(255, 236, 238), m_itemFont);
	DrawFadeLine(hx, kDetailNameY + 36.0f, kDetailX2 - kDetailPad, kDetailNameY + 39.0f);

	DrawWrapText(hx + 8.0f, kDetailTextY, kDetailX2 - kDetailX1 - kDetailPad * 2 - 16.0f, kDetailLineHeight, m_detailText, GetColor(220, 150, 160), m_smallFont);
}

void MenuUI::DrawDetailImagePanel()
{
	const float ix = kImageX1 + kImageInset;
	const float iy = kImageY1 + kImageInset;
	const float iw = kImageX2 - kImageX1 - kImageInset * 2.0f;
	const float ih = kImageY2 - kImageY1 - kImageInset * 2.0f;
	const bool hasPrev = !m_prevDetailName.empty();

	//画像(前の画像を斜めに斬って替わる)
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	if (!hasPrev || m_detailFrame >= kSlashFrame)
	{
		DrawDetailImage(m_detailImage, m_detailName, ix, iy, iw, ih);
	}
	else
	{
		DrawDetailImage(m_prevDetailImage, m_prevDetailName, ix, iy, iw, ih);
		const float t = static_cast<float>(m_detailFrame) / kSlashFrame;
		const float e = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
		const float slant = ih * kSlashSlantRate;
		const float p = ix - slant + (iw + slant * 2.0f) * e;
		SetDrawArea(ToScreenX(ix), ToScreenY(iy), ToScreenX(ix + iw), ToScreenY(iy + ih));
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
		if (m_detailImage >= 0)
		{
			DrawDetailImageSlashed(m_detailImage, ix, iy, iw, ih, p + slant, p - slant);
		}
		else
		{
			SetDrawArea(ToScreenX(ix), ToScreenY(iy), (std::max)(ToScreenX(ix), ToScreenX(p)), ToScreenY(iy + ih));
			DrawNoImage(m_detailName, ix, iy, iw, ih);
		}
		//斬った線
		SetDrawBlendMode(DX_BLENDMODE_ADD, Alpha(120));
		DrawLineAA(static_cast<float>(ToScreenX(p + slant)), static_cast<float>(ToScreenY(iy)),
			static_cast<float>(ToScreenX(p - slant)), static_cast<float>(ToScreenY(iy + ih)), GetColor(kRedR, kRedG, kRedB), 10.0f * Game::GetScale());
		SetDrawBlendMode(DX_BLENDMODE_ADD, Alpha(240));
		DrawLineAA(static_cast<float>(ToScreenX(p + slant)), static_cast<float>(ToScreenY(iy)),
			static_cast<float>(ToScreenX(p - slant)), static_cast<float>(ToScreenY(iy + ih)), GetColor(255, 220, 225), 3.0f * Game::GetScale());
		SetDrawAreaFull();
	}
	//替わった直後は少し白く光る
	if (hasPrev && m_detailFrame < kSlashFlashFrame)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(static_cast<int>(46.0f * (1.0f - static_cast<float>(m_detailFrame) / kSlashFlashFrame))));
		DrawBox(ToScreenX(ix), ToScreenY(iy), ToScreenX(ix + iw), ToScreenY(iy + ih), GetColor(255, 200, 210), TRUE);
	}

	//文字が読めるように下・左・上を暗くする
	const float shadeY1 = iy + ih * 0.35f;
	const float shadeY2 = shadeY1 + (iy + ih - shadeY1) * 0.55f;
	DrawShade(ix, shadeY1, ix + iw, shadeY2, 0, 209, true);
	DrawShade(ix, shadeY2, ix + iw, iy + ih, 209, 242, true);
	DrawShade(ix, iy, ix + iw * 0.6f, iy + ih, 140, 0, false);
	DrawShade(ix, iy, ix + iw, iy + 60.0f, 217, 0, true);

	DrawFrame(kImageX1, kImageY1, kImageX2, kImageY2, kRedR, kRedG, kRedB);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawHeaderLine(kImageX1 + kDetailPad, kImageY1 + 10.0f, kImageX2 - kDetailPad, m_detailHeader);

	//名前・説明・備考(替わったら右から入る)
	const float t = (std::min)(1.0f, static_cast<float>(m_detailFrame) / kTextInFrame);
	const float e = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
	const float alphaBackup = m_alpha;
	const float offsetBackup = m_offsetX;
	m_alpha *= e;
	m_offsetX += kTextInX * (1.0f - e);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));

	const unsigned int bright = GetColor(255, 236, 238);
	DrawStringToHandle(ToScreenX(kImageTextX), ToScreenY(kImageNameY), m_detailName.c_str(), bright, m_bigFont);
	DrawFadeLine(kImageTextX - 8.0f, kImageLineY, kImageX1 + 560.0f, kImageLineY + 3.0f);
	DrawWrapText(kImageTextX, kImageTextY, kImageTextWidth, kImageTextLineHeight, m_detailText, GetColor(235, 175, 184), m_smallFont);

	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	const float scale = Game::GetScale();
	float x = kImageTextX;
	for (size_t i = 0; i < m_detailNotes.size(); ++i)
	{
		const auto& [label, value] = m_detailNotes[i];
		if (i > 0)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(150));
			DrawBox(ToScreenX(x - 10.0f), ToScreenY(kImageNoteY + 2.0f), ToScreenX(x - 9.0f), ToScreenY(kImageNoteY + 20.0f), red, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
		}
		DrawStringToHandle(ToScreenX(x), ToScreenY(kImageNoteY), label.c_str(), red, m_smallFont);
		x += GetDrawStringWidthToHandle(label.c_str(), static_cast<int>(label.size()), m_smallFont) / scale + 12.0f;
		DrawStringToHandle(ToScreenX(x), ToScreenY(kImageNoteY), value.c_str(), bright, m_smallFont);
		x += GetDrawStringWidthToHandle(value.c_str(), static_cast<int>(value.size()), m_smallFont) / scale + 22.0f;
	}
	m_alpha = alphaBackup;
	m_offsetX = offsetBackup;
}

void MenuUI::DrawDetailImage(int image, const std::string& name, float x, float y, float w, float h)
{
	if (image < 0)
	{
		DrawNoImage(name, x, y, w, h);
		return;
	}
	int gw = 0, gh = 0;
	GetGraphSize(image, &gw, &gh);
	const float s = (std::max)(w / gw, h / gh);
	const float sw = w / s, sh = h / s;
	DrawRectExtendGraph(ToScreenX(x), ToScreenY(y), ToScreenX(x + w), ToScreenY(y + h),
		static_cast<int>((gw - sw) * 0.5f), static_cast<int>((gh - sh) * 0.5f), static_cast<int>(sw), static_cast<int>(sh), image, FALSE);
}

void MenuUI::DrawDetailImageSlashed(int image, float x, float y, float w, float h, float slashTop, float slashBottom)
{
	int gw = 0, gh = 0;
	GetGraphSize(image, &gw, &gh);
	const float s = (std::max)(w / gw, h / gh);
	const float sw = w / s, sh = h / s;
	const float srcX = (gw - sw) * 0.5f, srcY = (gh - sh) * 0.5f;
	//パネルの座標 → 画像の UV
	auto toU = [&](float px) { return (srcX + (px - x) / w * sw) / gw; };
	const float v1 = srcY / gh, v2 = (srcY + sh) / gh;
	const float left = (std::min)({ x, slashTop, slashBottom });

	const float px[4] = { left, slashTop, slashBottom, left };
	const float py[4] = { y, y, y + h, y + h };
	const float pv[4] = { v1, v1, v2, v2 };
	const COLOR_U8 dif = GetColorU8(255, 255, 255, 255);
	VERTEX2D vtx[4];
	for (int i = 0; i < 4; ++i)
	{
		vtx[i].pos = VGet(static_cast<float>(ToScreenX(px[i])), static_cast<float>(ToScreenY(py[i])), 0.0f);
		vtx[i].rhw = 1.0f;
		vtx[i].dif = dif;
		vtx[i].u = toU(px[i]);
		vtx[i].v = pv[i];
	}
	const unsigned short index[6] = { 0, 1, 2, 0, 2, 3 };
	DrawPolygonIndexed2D(vtx, 4, index, 2, image, FALSE);
}

void MenuUI::DrawNoImage(const std::string& name, float x, float y, float w, float h)
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawBox(ToScreenX(x), ToScreenY(y), ToScreenX(x + w), ToScreenY(y + h), GetColor(22, 10, 16), TRUE);
	DrawTiled(m_halftoneHandle, x, y, x + w, y + h, 8.0f, 0.0f, m_frame * 0.002f, 120, 20, 36, 120);
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);
	DrawTiled(m_gridHandle, x, y, x + w, y + h, 48.0f, 0.0f, 0.0f, kRedR, kRedG, kRedB, 30);

	//大きな薄い名前と NO IMAGE
	const float scale = Game::GetScale();
	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	const double rate = 3.2;
	const int nameW = static_cast<int>(GetDrawStringWidthToHandle(name.c_str(), static_cast<int>(name.size()), m_bigFont) * rate);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(30));
	DrawExtendStringToHandle(ToScreenX(x + w * 0.5f) - nameW / 2, ToScreenY(y + h * 0.37f) - static_cast<int>(kBigFontSize * scale * rate * 0.5),
		rate, rate, name.c_str(), red, m_bigFont);
	const char* const noImage = "NO IMAGE";
	const int noW = GetDrawStringWidthToHandle(noImage, static_cast<int>(strlen(noImage)), m_smallFont);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(190));
	DrawStringToHandle(ToScreenX(x + w * 0.5f) - noW / 2, ToScreenY(y + h * 0.62f), noImage, red, m_smallFont);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
}

void MenuUI::DrawShade(float x1, float y1, float x2, float y2, int a1, int a2, bool isVertical)
{
	const float sx1 = static_cast<float>(ToScreenX(x1));
	const float sx2 = static_cast<float>(ToScreenX(x2));
	const float sy1 = static_cast<float>(ToScreenY(y1));
	const float sy2 = static_cast<float>(ToScreenY(y2));
	const COLOR_U8 c1 = GetColorU8(kShadeR, kShadeG, kShadeB, a1);
	const COLOR_U8 c2 = GetColorU8(kShadeR, kShadeG, kShadeB, a2);
	const float px[4] = { sx1, sx2, sx2, sx1 };
	const float py[4] = { sy1, sy1, sy2, sy2 };
	const COLOR_U8 col[4] = { c1, isVertical ? c1 : c2, c2, isVertical ? c2 : c1 };
	VERTEX2D vtx[4];
	for (int i = 0; i < 4; ++i)
	{
		vtx[i].pos = VGet(px[i], py[i], 0.0f);
		vtx[i].rhw = 1.0f;
		vtx[i].dif = col[i];
		vtx[i].u = 0.0f;
		vtx[i].v = 0.0f;
	}
	const unsigned short index[6] = { 0, 1, 2, 0, 2, 3 };
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	DrawPolygonIndexed2D(vtx, 4, index, 2, DX_NONE_GRAPH, TRUE);
}

void MenuUI::DrawHeaderLine(float x1, float y, float x2, const std::string& label)
{
	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	DrawStringToHandle(ToScreenX(x1), ToScreenY(y), label.c_str(), red, m_smallFont);
	const int labelW = GetDrawStringWidthToHandle(label.c_str(), static_cast<int>(label.size()), m_smallFont);
	const int lineY = ToScreenY(y + 10.0f);
	const int lineX2 = ToScreenX(x2);
	DrawLine(ToScreenX(x1) + labelW + static_cast<int>(8.0f * Game::GetScale()), lineY, lineX2, lineY, red);
	DrawCircleAA(static_cast<float>(lineX2), static_cast<float>(lineY), 3.5f * Game::GetScale(), 12, red, FALSE);
}

void MenuUI::DrawFadeLine(float x1, float y1, float x2, float y2)
{
	SetDrawBright(kRedR, kRedG, kRedB);
	DrawExtendGraph(ToScreenX(x1), ToScreenY(y1), ToScreenX(x2), ToScreenY(y2), m_lineFadeHandle, TRUE);
	SetDrawBright(255, 255, 255);
}

int MenuUI::Alpha(int a) const
{
	return static_cast<int>(a * m_alpha);
}

void MenuUI::DrawGuide()
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	SetDrawBright(kRedR, kRedG, kRedB);
	DrawExtendGraph(ToScreenX(kGuideLineX1), ToScreenY(kGuideY - 1), ToScreenX(kGuideLineX2), ToScreenY(kGuideY + 2), m_lineFadeHandle, TRUE);
	SetDrawBright(255, 255, 255);

	const unsigned int red = GetColor(kRedR, kRedG, kRedB);
	float cx = Game::kScreenWidth * 0.5f;
	//「戻る」の分だけ左へ寄せて全体を真ん中に
	if (m_isShowBackGuide)
	{
		cx -= 54.0f;
	}
	const float iconX = cx - 110.0f;
	const float iconY = kGuideY - kGuideIconSize * 0.5f;
	//背景を消すので先に暗い板
	float boardRight = cx + 120.0f;
	if (m_isShowBackGuide)
	{
		boardRight = cx + 228.0f;
	}
	DrawBox(ToScreenX(iconX - 12.0f), ToScreenY(iconY - 2.0f), ToScreenX(boardRight), ToScreenY(iconY + kGuideIconSize + 2.0f), GetColor(kBgR, kBgG, kBgB), TRUE);
	DrawExtendGraph(ToScreenX(iconX), ToScreenY(iconY), ToScreenX(iconX + kGuideIconSize), ToScreenY(iconY + kGuideIconSize), m_buttonAHandle, TRUE);
	DrawStringToHandle(ToScreenX(iconX + kGuideIconSize + 6.0f), ToScreenY(iconY + 2.0f), "決定", red, m_smallFont);
	DrawStringToHandle(ToScreenX(cx + 10.0f), ToScreenY(iconY + 2.0f), "↑↓ 選択", red, m_smallFont);
	if (m_isShowBackGuide)
	{
		const float backX = cx + 138.0f;
		DrawExtendGraph(ToScreenX(backX), ToScreenY(iconY), ToScreenX(backX + kGuideIconSize), ToScreenY(iconY + kGuideIconSize), m_buttonBHandle, TRUE);
		DrawStringToHandle(ToScreenX(backX + kGuideIconSize + 6.0f), ToScreenY(iconY + 2.0f), "戻る", red, m_smallFont);
	}
}

void MenuUI::DrawFrame(float x1, float y1, float x2, float y2, int r, int g, int b)
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, Alpha(255));
	SetDrawBright(r, g, b);
	const float c = static_cast<float>(kFrameCorner);
	const int mid = kFrameSize - kFrameCorner * 2;
	const float xs[4] = { x1, x1 + c, x2 - c, x2 };
	const float ys[4] = { y1, y1 + c, y2 - c, y2 };
	const int srcPos[3] = { 0, kFrameCorner, kFrameSize - kFrameCorner };
	const int srcLen[3] = { kFrameCorner, mid, kFrameCorner };
	for (int iy = 0; iy < 3; ++iy)
	{
		for (int ix = 0; ix < 3; ++ix)
		{
			if (ix == 1 && iy == 1) continue;//中は透明
			DrawRectExtendGraph(ToScreenX(xs[ix]), ToScreenY(ys[iy]), ToScreenX(xs[ix + 1]), ToScreenY(ys[iy + 1]),
				srcPos[ix], srcPos[iy], srcLen[ix], srcLen[iy], m_frameHandle, TRUE);
		}
	}
	SetDrawBright(255, 255, 255);
}

void MenuUI::DrawTiled(int handle, float x1, float y1, float x2, float y2, float tileSize, float u, float v, int r, int g, int b, int a)
{
	if (x2 <= x1 || y2 <= y1) return;
	const float u2 = u + (x2 - x1) / tileSize;
	const float v2 = v + (y2 - y1) / tileSize;
	const float sx1 = static_cast<float>(ToScreenX(x1));
	const float sx2 = static_cast<float>(ToScreenX(x2));
	const float sy1 = static_cast<float>(ToScreenY(y1));
	const float sy2 = static_cast<float>(ToScreenY(y2));
	const COLOR_U8 dif = GetColorU8(r, g, b, a);

	VERTEX2D vtx[6];
	const float px[6] = { sx1, sx2, sx1, sx2, sx2, sx1 };
	const float py[6] = { sy1, sy1, sy2, sy1, sy2, sy2 };
	const float pu[6] = { u, u2, u, u2, u2, u };
	const float pv[6] = { v, v, v2, v, v2, v2 };
	for (int i = 0; i < 6; ++i)
	{
		vtx[i].pos = VGet(px[i], py[i], 0.0f);
		vtx[i].rhw = 1.0f;
		vtx[i].dif = dif;
		vtx[i].u = pu[i];
		vtx[i].v = pv[i];
	}
	SetTextureAddressMode(DX_TEXADDRESS_WRAP);
	DrawPolygon2D(vtx, 2, handle, TRUE);
	SetTextureAddressMode(DX_TEXADDRESS_CLAMP);
}

void MenuUI::DrawWrapText(float x, float y, float width, float lineHeight, const std::string& text, unsigned int color, int font)
{
	const int maxW = ToScreenX(x + width) - ToScreenX(x);
	size_t lineStart = 0;
	size_t pos = 0;
	int line = 0;
	while (pos < text.size())
	{
		//Shift-JISの2バイト文字
		const unsigned char c = static_cast<unsigned char>(text[pos]);
		//改行
		if (c == '\n')
		{
			const std::string str = text.substr(lineStart, pos - lineStart);
			DrawStringToHandle(ToScreenX(x), ToScreenY(y + lineHeight * line), str.c_str(), color, font);
			line++;
			pos++;
			lineStart = pos;
			continue;
		}
		const size_t len = ((c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC)) ? 2 : 1;
		const size_t next = (std::min)(pos + len, text.size());
		const int w = GetDrawStringWidthToHandle(text.c_str() + lineStart, static_cast<int>(next - lineStart), font);
		if (w > maxW && pos > lineStart)
		{
			const std::string str = text.substr(lineStart, pos - lineStart);
			DrawStringToHandle(ToScreenX(x), ToScreenY(y + lineHeight * line), str.c_str(), color, font);
			line++;
			lineStart = pos;
		}
		pos = next;
	}
	if (lineStart < text.size())
	{
		const std::string str = text.substr(lineStart);
		DrawStringToHandle(ToScreenX(x), ToScreenY(y + lineHeight * line), str.c_str(), color, font);
	}
}

int MenuUI::ToScreenX(float x) const
{
	return static_cast<int>(Game::ScaleX(x + m_offsetX));
}

int MenuUI::ToScreenY(float y) const
{
	return static_cast<int>(Game::ScaleY(y));
}
