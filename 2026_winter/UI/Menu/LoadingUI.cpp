#include "LoadingUI.h"
#include "DxLib.h"
#include "Main/Game.h"
#include "UI/UIFont.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace
{
	const char* const kPhotoPath = "data/UI/StageSelect/stage{}.jpg";//ステージセレクトと同じ画像
	const char* const kEnsoPath = "data/UI/Loading/enso.png";
	const char* const kBandPath = "data/UI/Loading/band.png";

	//次のステージの画面
	constexpr int kPhotoFadeDelay = 10;
	constexpr float kPhotoFadeFrame = 24.0f;
	constexpr int kPhotoBright = 235;
	constexpr float kFlashAlpha = 0.35f;
	constexpr float kFlashFrame = 10.0f;
	//右(名前)と下(心得)を暗くする
	constexpr float kShadeRightWidth = 360.0f;
	constexpr float kShadeRightAlpha = 0.7f;
	constexpr float kShadeBottomHeight = 230.0f;
	constexpr float kShadeBottomAlpha = 0.75f;
	constexpr int kShadeStep = 4;

	//縦書きのステージ名
	constexpr float kTitleX = 1150.0f;
	constexpr float kTitleY = 90.0f;
	constexpr int kTitleSize = 54;
	constexpr float kTitlePitch = 1.08f;//1文字の間隔(大きさの倍率)
	constexpr int kTitleInFrame = 30;
	constexpr int kTitleDelay = -6;
	constexpr float kTitleDrop = 12.0f;//文字が上から下りてくる量
	constexpr int kChapterSize = 15;
	constexpr int kChapterSpacing = 5;
	constexpr float kLineY = 110.0f;//名前の始まりから赤い線まで
	constexpr float kLineLength = 200.0f;

	//心得の帯
	constexpr float kBandCenterY = 610.0f;
	constexpr float kBandX = 150.0f;
	constexpr int kBandInFrame = 18;
	constexpr int kBandDelay = -4;
	constexpr float kLabelDiamondX = 268.0f;
	constexpr float kLabelX = 284.0f;
	constexpr int kLabelSize = 18;
	constexpr int kLabelSpacing = 4;
	constexpr float kTipCenterX = 700.0f;
	constexpr float kTipMinX = 362.0f;//「心得」と重ならないように、本文の左端はここより右
	constexpr int kTipSize = 22;
	constexpr float kTipIconRate = 1.45f;//ボタンの画像の高さ(文字の大きさの倍率)
	constexpr float kTipIconPad = 2.0f;
	constexpr int kTipFrame = 150;//1つの心得を出す長さ
	constexpr int kTipFadeIn = 12;
	constexpr int kTipFadeOut = 10;
	constexpr float kTipSlide = 24.0f;

	//円相と朱印
	constexpr float kEnsoX = 1200.0f;
	constexpr float kEnsoY = 672.0f;
	constexpr float kEnsoScale = 0.25f;//画像は4倍で作ってある
	constexpr double kEnsoPercent = 94.0;//筆を一周させない(1.88π)
	//Aボタンの位置(円相の穴の中心。画像の中心から少し左上)
	constexpr float kPromptX = kEnsoX - 0.75f;
	constexpr float kPromptY = kEnsoY - 0.25f;

	//読み終わってから円相の中に出すAボタン(朱印の代わり)
	const char* const kPromptButtonPath = "data/UI/button/A.png";
	constexpr float kPromptIconSize = 36.0f;
	constexpr int kPromptInFrame = 8;
	constexpr float kPromptPop = 0.6f;//出た瞬間の大きさの上乗せ
	constexpr float kPromptPulseSpeed = 0.08f;
	constexpr float kPromptPulseMin = 0.55f;//明滅の暗いとき

	const char* const kTips[] =
	{
		"{LB} ＋ {X} で地上弱スキル。段を重ねるほど強くなる",
		"{Y} 長押しで溜め攻撃。溜まりきってから放て",
		"気づかれる前に背後へ回り込み、{Y} で暗殺",
		"{RT} を押している間、次の目的地を見られる",
		"必殺技ゲージが満ちたら {LT} で血殺を解き放て",
	};
	constexpr int kTipNum = static_cast<int>(std::size(kTips));

	//ボタンの画像(X.png は周りの余白が大きいので大きめに描く)
	struct ButtonDef
	{
		const char* name;
		const char* path;
		float drawScale;//枠の高さに対する描く大きさ
	};
	const ButtonDef kButtonDefs[] =
	{
		{ "LB", "data/UI/button/LB.png", 1.0f },
		{ "X", "data/UI/button/X.png", 2.2f },
		{ "Y", "data/UI/button/Y_hd.png", 1.0f },
		{ "RT", "data/UI/button/RT.png", 1.0f },
		{ "LT", "data/UI/button/LT.png", 1.0f },
	};
}

LoadingUI::LoadingUI()
{
}

LoadingUI::~LoadingUI()
{
	DeleteGraph(m_photoHandle);
	DeleteGraph(m_ensoHandle);
	DeleteGraph(m_bandHandle);
	DeleteGraph(m_promptHandle);
	for (auto& button : m_buttons)
	{
		DeleteGraph(button.handle);
	}
	DeleteFontToHandle(m_titleFont);
	DeleteFontToHandle(m_chapterFont);
	DeleteFontToHandle(m_labelFont);
	DeleteFontToHandle(m_tipFont);
}

void LoadingUI::Init(StageType type)
{
	m_type = type;
	const int number = static_cast<int>(type);
	m_photoHandle = LoadGraph(std::format(kPhotoPath, number).c_str());
	m_ensoHandle = LoadGraph(kEnsoPath);
	m_bandHandle = LoadGraph(kBandPath);
	m_promptHandle = LoadGraph(kPromptButtonPath);
	for (const auto& def : kButtonDefs)
	{
		m_buttons.push_back({ std::string("{") + def.name + "}", LoadGraph(def.path), def.drawScale });
	}

	const float scale = Game::GetScale();
	m_titleFont = UIFont::Create(static_cast<int>(kTitleSize * scale), 9, DX_FONTTYPE_ANTIALIASING_EDGE_4X4, 3);
	m_chapterFont = UIFont::Create(static_cast<int>(kChapterSize * scale), 6, DX_FONTTYPE_ANTIALIASING_4X4);
	m_labelFont = UIFont::Create(static_cast<int>(kLabelSize * scale), 7, DX_FONTTYPE_ANTIALIASING_4X4);
	m_tipFont = UIFont::Create(static_cast<int>(kTipSize * scale), 6, DX_FONTTYPE_ANTIALIASING_4X4);

	m_tipStart = GetRand(kTipNum - 1);
}

void LoadingUI::Update(int frame, float rate, int doneFrame, bool isWaitInput)
{
	m_frame = frame;
	m_rate = rate;
	m_doneFrame = doneFrame;
	if (isWaitInput)
	{
		m_promptFrame++;
	}
	else
	{
		m_promptFrame = -1;
	}
}

void LoadingUI::Draw() const
{
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	DrawPhoto();
	DrawTitle();
	DrawTipBand();
	DrawEnso();
	DrawPrompt();
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetDrawMode(DX_DRAWMODE_NEAREST);
}

void LoadingUI::DrawPhoto() const
{
	if (m_photoHandle < 0) return;
	const float w = static_cast<float>(Game::GetScreenWidth());
	const float h = static_cast<float>(Game::GetScreenHeight());
	const float alpha = Clamp01(static_cast<float>(m_frame + kPhotoFadeDelay) / kPhotoFadeFrame);

	int gw = 0;
	int gh = 0;
	GetGraphSize(m_photoHandle, &gw, &gh);
	const float cover = (std::max)(w / gw, h / gh);//画面を埋める大きさ
	const float dw = gw * cover;
	const float dh = gh * cover;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(alpha));
	SetDrawBright(kPhotoBright, kPhotoBright, kPhotoBright);
	DrawExtendGraphF((w - dw) * 0.5f, (h - dh) * 0.5f, (w + dw) * 0.5f, (h + dh) * 0.5f, m_photoHandle, FALSE);
	SetDrawBright(255, 255, 255);

	//名前と心得を読めるように、右と下だけ暗くする
	DrawShade(alpha);

	//読み終わった瞬間に白く光る
	if (m_doneFrame >= 0)
	{
		const float flash = kFlashAlpha * (1.0f - Clamp01(static_cast<float>(m_doneFrame) / kFlashFrame));
		if (flash > 0.0f)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(flash));
			DrawBox(0, 0, static_cast<int>(w), static_cast<int>(h), GetColor(255, 255, 255), TRUE);
		}
	}
}

void LoadingUI::DrawShade(float alpha) const
{
	const int w = Game::GetScreenWidth();
	const int h = Game::GetScreenHeight();
	const unsigned int black = GetColor(0, 0, 0);
	const int rightW = static_cast<int>(Game::ScaleX(kShadeRightWidth));
	for (int x = 0; x < rightW; x += kShadeStep)
	{
		const float t = static_cast<float>(x + kShadeStep) / rightW;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(alpha * kShadeRightAlpha * t));
		DrawBox(w - rightW + x, 0, w - rightW + x + kShadeStep, h, black, TRUE);
	}
	const int bottomH = static_cast<int>(Game::ScaleY(kShadeBottomHeight));
	for (int y = 0; y < bottomH; y += kShadeStep)
	{
		const float t = static_cast<float>(y + kShadeStep) / bottomH;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(alpha * kShadeBottomAlpha * t));
		DrawBox(0, h - bottomH + y, w, h - bottomH + y + kShadeStep, black, TRUE);
	}
}

void LoadingUI::DrawTitle() const
{
	const StageInfo& info = StageData::GetInfo(m_type);
	const std::string name = info.name;
	const float scale = Game::GetScale();
	const float t = Clamp01(static_cast<float>(m_frame - kTitleDelay) / kTitleInFrame);

	//1文字ずつに分ける
	std::vector<std::string> chars;
	for (size_t pos = 0; pos < name.size();)
	{
		size_t len = 1;
		if (IsSjisLead(static_cast<unsigned char>(name[pos])))
		{
			len = 2;
		}
		chars.push_back(name.substr(pos, len));
		pos += len;
	}
	const int n = static_cast<int>(chars.size());
	const unsigned int color = GetColor(240, 234, 228);
	const unsigned int edge = GetColor(150, 0, 10);
	for (int i = 0; i < n; i++)
	{
		const float ci = Clamp01(t * n * 1.2f - i);
		if (ci <= 0.0f) continue;
		const float cy = kTitleY + i * kTitleSize * kTitlePitch - (1.0f - EaseOut(ci)) * kTitleDrop;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(ci));
		//長音は縦書きの形にする
		if (chars[i] == "ー")
		{
			const float halfW = kTitleSize * 0.05f;
			const float halfH = kTitleSize * 0.36f;
			DrawBoxAA(Game::ScaleX(kTitleX - halfW - 1.5f), Game::ScaleY(cy - halfH - 1.5f), Game::ScaleX(kTitleX + halfW + 1.5f), Game::ScaleY(cy + halfH + 1.5f), edge, TRUE);
			DrawBoxAA(Game::ScaleX(kTitleX - halfW), Game::ScaleY(cy - halfH), Game::ScaleX(kTitleX + halfW), Game::ScaleY(cy + halfH), color, TRUE);
			continue;
		}
		const int cw = GetDrawStringWidthToHandle(chars[i].c_str(), static_cast<int>(chars[i].size()), m_titleFont);
		const float fontH = static_cast<float>(GetFontSizeToHandle(m_titleFont));
		DrawStringFToHandle(Game::ScaleX(kTitleX) - cw * 0.5f, Game::ScaleY(cy) - fontH * 0.5f, chars[i].c_str(), color, m_titleFont, edge);
	}

	//章(名前の左に縦に)と赤い線
	const char* chapter = info.chapterLabel;
	if (chapter == nullptr && m_type == StageType::Training)
	{
		chapter = "TRAINING";
	}
	const float lineX = kTitleX - kTitleSize * 0.95f;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(t));
	if (chapter != nullptr)
	{
		const unsigned int red = GetColor(220, 60, 64);
		const float fontH = static_cast<float>(GetFontSizeToHandle(m_chapterFont));
		float y = kTitleY - kTitleSize * 0.4f;
		for (const char* c = chapter; *c != '\0'; c++)
		{
			const char str[2] = { *c, '\0' };
			const int cw = GetDrawStringWidthToHandle(str, 1, m_chapterFont);
			//右へ90度回して、上から下へ並べる
			DrawRotaStringToHandle(static_cast<int>(Game::ScaleX(lineX) + fontH * 0.5f), static_cast<int>(Game::ScaleY(y)), 1.0, 1.0, 0.0, 0.0, DX_PI / 2, red, m_chapterFont, 0, FALSE, str);
			y += (cw + kChapterSpacing * scale) / scale;
		}
	}
	DrawBoxAA(Game::ScaleX(lineX - 1.0f), Game::ScaleY(kTitleY + kLineY), Game::ScaleX(lineX + 1.0f), Game::ScaleY(kTitleY + kLineY + kLineLength * t), GetColor(200, 30, 40), TRUE);
}

void LoadingUI::DrawTipBand() const
{
	const float scale = Game::GetScale();
	const float t = Clamp01(static_cast<float>(m_frame - kBandDelay) / kBandInFrame);
	if (t <= 0.0f) return;

	//帯
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(t));
	if (m_bandHandle >= 0)
	{
		int bw = 0, bh = 0;
		GetGraphSize(m_bandHandle, &bw, &bh);
		DrawExtendGraphF(Game::ScaleX(kBandX), Game::ScaleY(kBandCenterY - bh * 0.5f), Game::ScaleX(kBandX + bw), Game::ScaleY(kBandCenterY + bh * 0.5f), m_bandHandle, TRUE);
	}

	//見出し(菱形＋「心得」)
	const unsigned int red = GetColor(200, 30, 40);
	const float d = 6.0f * 1.414f;
	DrawQuadrangleAA(Game::ScaleX(kLabelDiamondX), Game::ScaleY(kBandCenterY - d), Game::ScaleX(kLabelDiamondX + d), Game::ScaleY(kBandCenterY),
		Game::ScaleX(kLabelDiamondX), Game::ScaleY(kBandCenterY + d), Game::ScaleX(kLabelDiamondX - d), Game::ScaleY(kBandCenterY), red, TRUE);
	{
		const float fontH = static_cast<float>(GetFontSizeToHandle(m_labelFont));
		float x = Game::ScaleX(kLabelX);
		const char* const label[] = { "心", "得" };
		for (const char* c : label)
		{
			DrawStringFToHandle(x, Game::ScaleY(kBandCenterY) - fontH * 0.5f, c, GetColor(230, 70, 74), m_labelFont);
			x += GetDrawStringWidthToHandle(c, 2, m_labelFont) + kLabelSpacing * scale;
		}
	}

	//本文(150Fごとに次へ)
	const int lf = (std::max)(0, m_frame);
	const int idx = (m_tipStart + lf / kTipFrame) % kTipNum;
	const int lt = lf % kTipFrame;
	const float a = Clamp01(static_cast<float>(lt) / kTipFadeIn) * Clamp01(static_cast<float>(kTipFrame - lt) / kTipFadeOut);
	const float dx = (1.0f - EaseOut(Clamp01(static_cast<float>(lt) / kTipFadeIn))) * kTipSlide;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(t * a));

	const std::vector<Token> tokens = Tokenize(kTips[idx]);
	float total = 0.0f;
	for (const auto& token : tokens)
	{
		total += TokenWidth(token);
	}
	float x = Game::ScaleX(kTipCenterX + dx) - total * 0.5f;
	if (x < Game::ScaleX(kTipMinX + dx))
	{
		x = Game::ScaleX(kTipMinX + dx);
	}
	const float cy = Game::ScaleY(kBandCenterY);
	const float fontH = static_cast<float>(GetFontSizeToHandle(m_tipFont));
	const float iconH = kTipSize * kTipIconRate * scale;
	for (const auto& token : tokens)
	{
		const float w = TokenWidth(token);
		if (token.handle < 0)
		{
			DrawStringFToHandle(x, cy - fontH * 0.5f, token.str.c_str(), GetColor(238, 232, 226), m_tipFont);
		}
		else
		{
			const float pad = kTipIconPad * scale;
			const float half = iconH * 0.5f * token.drawScale;
			const float cx = x + w * 0.5f;
			const float halfW = (w * 0.5f - pad) * token.drawScale;
			DrawExtendGraphF(cx - halfW, cy - half, cx + halfW, cy + half, token.handle, TRUE);
		}
		x += w;
	}
}

void LoadingUI::DrawEnso() const
{
	float amt = m_rate;
	if (m_doneFrame >= 0)
	{
		amt = 1.0f;
	}
	if (m_ensoHandle >= 0 && amt > 0.0f)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		DrawCircleGaugeF(Game::ScaleX(kEnsoX), Game::ScaleY(kEnsoY), kEnsoPercent * amt, m_ensoHandle, 0.0, kEnsoScale * Game::GetScale(), FALSE, FALSE);
	}
}

void LoadingUI::DrawPrompt() const
{
	if (m_promptFrame < 0 || m_promptHandle < 0) return;
	const float in = Clamp01(static_cast<float>(m_promptFrame) / kPromptInFrame);
	const float wave = 0.5f + 0.5f * std::cos(m_promptFrame * kPromptPulseSpeed);
	const float alpha = in * (kPromptPulseMin + (1.0f - kPromptPulseMin) * wave);
	const float pop = 1.0f + (1.0f - EaseOut3(in)) * kPromptPop;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, ToAlpha(alpha));
	const float half = kPromptIconSize * 0.5f * pop * Game::GetScale();
	const float cx = Game::ScaleX(kPromptX);
	const float cy = Game::ScaleY(kPromptY);
	DrawExtendGraphF(cx - half, cy - half, cx + half, cy + half, m_promptHandle, TRUE);
}

std::vector<LoadingUI::Token> LoadingUI::Tokenize(const std::string& text) const
{
	std::vector<Token> tokens;
	size_t pos = 0;
	while (pos < text.size())
	{
		//Shift-JISの2バイト文字(2バイト目が「{」と同じ値のことがあるので先に分ける)
		if (IsSjisLead(static_cast<unsigned char>(text[pos])))
		{
			const size_t len = (std::min)(static_cast<size_t>(2), text.size() - pos);
			tokens.push_back({ text.substr(pos, len), -1 });
			pos += len;
			continue;
		}
		bool isButton = false;
		for (const auto& button : m_buttons)
		{
			if (text.compare(pos, button.name.size(), button.name) != 0) continue;
			tokens.push_back({ "", button.handle, button.drawScale });
			pos += button.name.size();
			isButton = true;
			break;
		}
		if (isButton) continue;
		tokens.push_back({ text.substr(pos, 1), -1 });
		pos++;
	}
	return tokens;
}

float LoadingUI::TokenWidth(const Token& token) const
{
	const float scale = Game::GetScale();
	if (token.handle < 0)
	{
		return static_cast<float>(GetDrawStringWidthToHandle(token.str.c_str(), static_cast<int>(token.str.size()), m_tipFont));
	}
	int w = 0, h = 1;
	GetGraphSize(token.handle, &w, &h);
	return (kTipSize * kTipIconRate * w / h + kTipIconPad * 2.0f) * scale;
}

float LoadingUI::Clamp01(float v)
{
	return (std::clamp)(v, 0.0f, 1.0f);
}

float LoadingUI::EaseOut(float t)
{
	return 1.0f - (1.0f - t) * (1.0f - t);
}

float LoadingUI::EaseOut3(float t)
{
	return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

int LoadingUI::ToAlpha(float a)
{
	return static_cast<int>(Clamp01(a) * 255.0f);
}

bool LoadingUI::IsSjisLead(unsigned char c)
{
	return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xFC);
}
