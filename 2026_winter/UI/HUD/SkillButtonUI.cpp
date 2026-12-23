#include "SkillButtonUI.h"
#include <algorithm>
#include <cmath>
#include "Main/Game.h"
#include "Main/Input.h"
#include "Main/System.h"
#include "Character/Player/Player.h"
#include "Battle/BattleManager.h"
#include "UI/UIFont.h"
#include <cstring>

namespace
{
	//画像(tools/SkillIconGen/MakeSkillIcon.ps1 で作る。一番大きく描くときの大きさで書き出してある)
	const char* const kWeakPath = "data/UI/HUD/skill_weak.png";
	const char* const kHeavyPath = "data/UI/HUD/skill_heavy.png";
	const char* const kRingPath = "data/UI/HUD/skill_ring.png";
	const char* const kGlowPath = "data/UI/HUD/skill_glow.png";
	const char* const kDiscPath = "data/UI/HUD/skill_disc.png";
	const char* const kButtonXPath = "data/UI/button/X_hd.png";
	const char* const kButtonYPath = "data/UI/button/Y_hd.png";
	const char* const kButtonAPath = "data/UI/button/A.png";
	const char* const kButtonBPath = "data/UI/button/B.png";
	const char* const kButtonLBPath = "data/UI/button/LB.png";

	//十字の真ん中(設計座標、左下)
	constexpr float kCenterX = 150.0f;
	constexpr float kCenterY = 590.0f;
	constexpr float kSpace = 64.0f;//真ん中から各ボタンまで

	//アイコン(画像72px。LB中に出す。出きったときに72px)
	constexpr float kIconScale = 64.0f / 72.0f;
	constexpr float kLbScale = 1.12f;
	//ゲージの輪(画像90px。普段の内側の半径がアイコンのふちに合う倍率)
	constexpr float kRingScale = 0.88f;
	constexpr int kRingBackAlpha = 150;//たまっていない所(黒)
	//光(画像128px、加算)
	constexpr float kGlowScale = 1.0f;
	constexpr int kGlowLbAlpha = 170;//光の強さ
	constexpr float kGlowPulseSpeed = 0.12f;
	//足りないとき
	constexpr int kShortBright = 110;//アイコンの明るさ
	constexpr int kVeilAlpha = 150;//足りない分の暗い幕
	//1回分たまった瞬間
	constexpr float kReadyFlashDecay = 1.0f / 36.0f;
	constexpr float kReadyFlashScale = 0.6f;//広がる量
	//LBで切り替わる動き(墨がにじむ): 押すとき16F・離すとき10F
	constexpr float kInkInSpeed = 1.0f / 16.0f;
	constexpr float kInkOutSpeed = 1.0f / 10.0f;
	constexpr float kInkBlur = 6.0f;//出始めのぼやけ(設計座標)
	constexpr int kInkBlotAlpha = 170;//後ろに広がる墨の濃さ
	//普段のX・Yのボタン(128pxの画像を縮めて描く。丸の直径96px→約37px)
	constexpr float kXYScale = 37.5f / 96.0f;
	//アイコンの右下のボタン(丸の直径→約28px)
	constexpr float kBadgeOffset = 20.0f;
	constexpr float kBadgeScale = 28.0f / 96.0f;
	//A・B・LB
	constexpr float kABScale = 54.0f / 128.0f;
	constexpr int kABLbAlpha = 70;//LB中は暗く
	constexpr float kLBScale = 36.0f / 48.0f;
	//A・Bの下の菱形の板(赤黒)
	constexpr float kPlateHalf = 44.0f;
	const COLOR_U8 kPlateColor = GetColorU8(58, 7, 13, 158);
	const COLOR_U8 kPlateLineColor = GetColorU8(12, 2, 4, 140);
	constexpr float kPlateLineW = 1.3f;
	//ボタンの間の斜めの線
	constexpr float kDivFrom = 32.0f;
	constexpr float kDivTo = 82.0f;
	constexpr float kDivW = 1.2f;
	//真ん中の家紋(4つの菱形。LB中はLBに替わる)
	constexpr float kKamonOffset = 6.0f;
	constexpr float kKamonHalf = 5.0f;
	const COLOR_U8 kKamonColor = GetColorU8(201, 206, 216, 255);
	//十字の左上のLBの板(普段は暗く、押すと光る)
	constexpr float kLbPlateOffset = 92.0f;//真ん中から左上へ(縦横とも)
	constexpr float kLbPlateHalf = 22.0f;
	const COLOR_U8 kLbPlateColor = GetColorU8(58, 7, 13, 184);
	const COLOR_U8 kLbPlateOnColor = GetColorU8(255, 59, 77, 255);//押したときの縁
	constexpr float kLbPlateLineW = 1.2f;
	constexpr float kLbPlateOnLineW = 2.0f;
	constexpr float kLbPlateIconScale = 28.0f / 48.0f;
	constexpr int kLbPlateIconAlpha = 115;//普段の濃さ
	constexpr float kLbPlateGlowScale = 0.5f;
	constexpr int kLbPlateGlowAlpha = 150;
	//LBの板の出現(フレーム。PlayerHUD のスキルの枠が伸びきる所・たまり始める所に合わせる)
	constexpr int kLbAppearStart = 16;
	constexpr int kSkillFillStart = 20;
	constexpr int kLbAppearEnd = 50;
	constexpr float kLbAppearInFrame = 10.0f;
	constexpr float kLbAppearPopScale = 1.7f;
	//十字の右上のRBの板(回復。使えるときは翡翠の縁と光)
	const char* const kButtonRBPath = "data/UI/button/RB.png";
	const COLOR_U8 kHealColor = GetColorU8(120, 230, 170, 255);
	constexpr int kHealGlowAlpha = 110;
	constexpr int kHealOffAlpha = 90;//使えないとき(満タン)のRBの濃さ
	const char* const kLabelRB = "癒";
	constexpr float kLabelRBSide = 34.0f;//RBの板の中心から右へ
	constexpr float kHealPipY = 17.0f;//残りの菱形(「癒」の下)
	constexpr float kHealPipGap = 9.0f;
	constexpr float kHealPipHalf = 3.5f;
	const COLOR_U8 kHealPipOffColor = GetColorU8(60, 66, 74, 255);
	//ボタンを押した瞬間にその板が光る(X・Y・A・B・LB・RB の順)
	const char* const kPressNames[] = { "X", "Y", "A", "B", "LB", "RB" };
	constexpr float kPressDecay = 1.0f / 15.0f;
	constexpr float kPressPop = 0.15f;//ボタンが跳ねる大きさ
	constexpr int kPressGlowAlpha = 230;
	constexpr float kPressGlowSpread = 0.25f;//光が広がる量
	constexpr float kPressEdgeW = 2.0f;
	constexpr float kGlowPeakHalf = 42.0f;//skill_glow の光の線(倍率1で中心から)
	//ボタンの横の字
	const char* const kLabelX = "弱";
	const char* const kLabelY = "強";
	const char* const kLabelB = "避";
	const char* const kLabelA = "跳";
	constexpr int kLabelSize = 18;
	constexpr int kLabelThick = 6;
	constexpr float kLabelSide = 36.0f;//X・Bの中心から横へ
	constexpr float kLabelUp = 40.0f;//Yの中心から上へ
	constexpr float kLabelDown = 38.0f;//Aの中心から下へ
	const COLOR_U8 kLabelColor = GetColorU8(255, 216, 220, 255);
	//ゲージの色
	const COLOR_U8 kWeakColor = GetColorU8(207, 232, 255, 255);
	const COLOR_U8 kHeavyColor = GetColorU8(255, 106, 80, 255);
	const COLOR_U8 kShortColor = GetColorU8(154, 160, 170, 255);
}

SkillButtonUI::SkillButtonUI(std::weak_ptr<Player> player) :
	m_player(player)
{
}

SkillButtonUI::~SkillButtonUI()
{
	DeleteGraph(m_weakHandle);
	DeleteGraph(m_heavyHandle);
	DeleteGraph(m_ringHandle);
	DeleteGraph(m_glowHandle);
	DeleteGraph(m_discHandle);
	DeleteGraph(m_buttonXHandle);
	DeleteGraph(m_buttonYHandle);
	DeleteGraph(m_buttonAHandle);
	DeleteGraph(m_buttonBHandle);
	DeleteGraph(m_buttonLBHandle);
	DeleteGraph(m_buttonRBHandle);
	DeleteFontToHandle(m_labelFont);
}

void SkillButtonUI::Init()
{
	//縮小したときに透明な所の白がにじまないよう、乗算済みアルファで読む
	SetUsePremulAlphaConvertLoad(TRUE);
	m_weakHandle = LoadGraph(kWeakPath);
	m_heavyHandle = LoadGraph(kHeavyPath);
	m_ringHandle = LoadGraph(kRingPath);
	m_glowHandle = LoadGraph(kGlowPath);
	m_discHandle = LoadGraph(kDiscPath);
	m_buttonXHandle = LoadGraph(kButtonXPath);
	m_buttonYHandle = LoadGraph(kButtonYPath);
	m_buttonAHandle = LoadGraph(kButtonAPath);
	m_buttonBHandle = LoadGraph(kButtonBPath);
	m_buttonLBHandle = LoadGraph(kButtonLBPath);
	m_buttonRBHandle = LoadGraph(kButtonRBPath);
	SetUsePremulAlphaConvertLoad(FALSE);
	m_labelFont = UIFont::Create(static_cast<int>(kLabelSize * Game::GetScale()), kLabelThick, DX_FONTTYPE_ANTIALIASING_EDGE_4X4, 2);

	m_isVisible = true;

	//最初は今の値から始める
	auto player = m_player.lock();
	if (!player) return;
	m_isLocked = player->GetIsSkillLocked();
	m_lastSkill = player->GetSkillGauge();
	m_appearFrame = kLbAppearEnd;
	if (m_isLocked)
	{
		m_appearFrame = 0;
		m_lastSkill = 0;
	}
	m_rate = (std::min)(1.0f, static_cast<float>(m_lastSkill) / player->GetSkillCost());
	m_lastHp = player->GetHp();
	m_lastHealCount = player->GetHealCount();
}

void SkillButtonUI::Update()
{
	auto player = m_player.lock();
	auto battle = System::GetInstance().GetBattleMgr();
	//PlayerHUD と同じ所で消す
	m_isVisible = (player != nullptr) && !battle->GetFinisherScreen().isPlaying && !battle->GetEndingScreen().isPlaying && !battle->GetIsEventPlaying();
	if (!player) return;

	++m_frame;

	//使えない間は0にして、スキルの枠が出てから光らせる
	m_isLocked = player->GetIsSkillLocked();
	if (m_isLocked) m_appearFrame = 0;
	else if (m_isVisible) m_appearFrame = (std::min)(kLbAppearEnd, m_appearFrame + 1);
	int skill = player->GetSkillGauge();
	if (m_appearFrame < kSkillFillStart) skill = 0;
	const int cost = player->GetSkillCost();
	m_rate = (std::min)(1.0f, static_cast<float>(skill) / cost);

	//1回分たまった瞬間
	if (m_lastSkill < cost && skill >= cost)
	{
		m_readyFlash = 1.0f;
		System::GetInstance().GetSoundManager().PlaySE("GaugeFull");
	}
	m_lastSkill = skill;
	m_readyFlash = (std::max)(0.0f, m_readyFlash - kReadyFlashDecay);

	//回復: HPが減っていて残りがあれば使える。RBでHPが増えたら光る
	const int hp = player->GetHp();
	m_healCount = player->GetHealCount();
	m_maxHealCount = player->GetMaxHealCount();
	m_canHeal = hp > 0 && hp < player->GetMaxHp() && m_healCount > 0;
	if (m_healCount > m_lastHealCount) m_healGainFlash = 1.0f;
	else m_healGainFlash = (std::max)(0.0f, m_healGainFlash - kReadyFlashDecay);
	m_lastHealCount = m_healCount;
	if (Input::GetInstance().IsTriggered("RB") && hp > m_lastHp) m_healFlash = 1.0f;
	else m_healFlash = (std::max)(0.0f, m_healFlash - kReadyFlashDecay);
	m_lastHp = hp;

	//LBを押している間(墨がにじむ動きの進み)
	if (!m_isLocked && Input::GetInstance().IsPressed("LB")) m_lbRate = (std::min)(1.0f, m_lbRate + kInkInSpeed);
	else m_lbRate = (std::max)(0.0f, m_lbRate - kInkOutSpeed);

	//押した瞬間の光
	for (int i = 0; i < kPressNum; ++i)
	{
		if (Input::GetInstance().IsTriggered(kPressNames[i])) m_press[i] = 1.0f;
		else m_press[i] = (std::max)(0.0f, m_press[i] - kPressDecay);
	}
	if (m_appearFrame < kLbAppearStart) m_press[kPressLB] = 0.0f;
}

void SkillButtonUI::Draw()
{
	if (!m_isVisible) return;

	SetDrawMode(DX_DRAWMODE_BILINEAR);

	const float t = m_lbRate;
	const float xX = kCenterX - kSpace, yX = kCenterY;//X
	const float xY = kCenterX, yY = kCenterY - kSpace;//Y

	//普段は前に決めた十字: 菱形の板・斜めの線・家紋・字
	DrawPlate(xY, yY);
	DrawPlate(xX, yX);
	DrawPlate(kCenterX + kSpace, kCenterY);
	DrawPlate(kCenterX, kCenterY + kSpace);
	DrawDividers();
	DrawKamon(1.0f - t);
	if (m_appearFrame >= kLbAppearStart) DrawLbPlate(t);
	DrawRbPlate();

	//押した所の板が光る
	DrawPressFlash(xX, yX, kPlateHalf, m_press[kPressX], kWeakColor);
	DrawPressFlash(xY, yY, kPlateHalf, m_press[kPressY], kHeavyColor);
	DrawPressFlash(kCenterX, kCenterY + kSpace, kPlateHalf, m_press[kPressA], kLabelColor);
	DrawPressFlash(kCenterX + kSpace, kCenterY, kPlateHalf, m_press[kPressB], kLabelColor);
	DrawPressFlash(kCenterX - kLbPlateOffset, kCenterY - kLbPlateOffset, kLbPlateHalf, m_press[kPressLB], kLbPlateOnColor);
	DrawPressFlash(kCenterX + kLbPlateOffset, kCenterY - kLbPlateOffset, kLbPlateHalf, m_canHeal || m_healFlash > 0.0f ? m_press[kPressRB] : 0.0f, kHealColor);

	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, 255);
	//A・B(LB中は暗く。押すと跳ねる)
	const int abAlpha = static_cast<int>(255 + (kABLbAlpha - 255) * t);
	DrawButton(kCenterX + kSpace, kCenterY, m_buttonBHandle, kABScale * Pop(kPressB), abAlpha);
	DrawButton(kCenterX, kCenterY + kSpace, m_buttonAHandle, kABScale * Pop(kPressA), abAlpha);
	//真ん中のLB(押している間だけ。家紋と入れ替わる)
	if (t > 0.0f) DrawButton(kCenterX, kCenterY, m_buttonLBHandle, kLBScale, static_cast<int>(255 * t));
	//X・Y: ボタンが墨に沈む(薄くなりながら縮む)
	const float buttonAlpha = (std::max)(0.0f, 1.0f - t * 2.2f);
	if (buttonAlpha > 0.0f)
	{
		const float sink = 1.0f - 0.3f * t;
		DrawButton(xX, yX, m_buttonXHandle, kXYScale * sink * Pop(kPressX), static_cast<int>(255 * buttonAlpha));
		DrawButton(xY, yY, m_buttonYHandle, kXYScale * sink * Pop(kPressY), static_cast<int>(255 * buttonAlpha));
	}
	//字(LB中は消える)
	DrawLabels((std::max)(0.0f, 1.0f - t * 2.0f));
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, 255);

	//LB中: にじんだ墨の中から、ぼやけたスキルのアイコンが広がってくっきりする
	if (t > 0.0f)
	{
		const float ease = 1.0f - std::pow(1.0f - t, 3.0f);
		const float cardAlpha = (std::min)(1.0f, t * 1.8f);
		const float cardScale = (t < 0.7f) ? 0.35f + 0.75f * (1.0f - std::pow(1.0f - t / 0.7f, 3.0f)) : 1.1f - 0.1f * ((t - 0.7f) / 0.3f);
		const float blur = kInkBlur * (1.0f - ease);
		const float blot = std::sin(t * DX_PI_F);
		DrawInkBlot(xX, yX, 0.5f + 0.8f * t, blot);
		DrawInkBlot(xY, yY, 0.5f + 0.8f * t, blot);
		DrawSkill(xX, yX, m_weakHandle, m_buttonXHandle, kWeakColor, cardScale * Pop(kPressX), cardAlpha, blur);
		DrawSkill(xY, yY, m_heavyHandle, m_buttonYHandle, kHeavyColor, cardScale * Pop(kPressY), cardAlpha, blur);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetDrawBright(255, 255, 255);
	SetDrawMode(DX_DRAWMODE_NEAREST);
}

void SkillButtonUI::DrawSkill(float x, float y, int iconHandle, int buttonHandle, COLOR_U8 color, float scale, float alpha, float blur) const
{
	const float s = Game::GetScale();
	const float cx = Game::ScaleX(x);
	const float cy = Game::ScaleY(y);
	const float size = kLbScale * scale;
	const bool canUse = m_rate >= 1.0f;
	auto a = [alpha](float v) { return static_cast<int>(v * alpha); };

	//光(使えるときだけ。脈打つ)
	if (canUse)
	{
		const float pulse = (std::sin(m_frame * kGlowPulseSpeed) + 1.0f) * 0.5f;
		SetDrawBright(color.r, color.g, color.b);
		SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, a(kGlowLbAlpha * (0.7f + 0.3f * pulse)));
		DrawRotaGraphF(cx, cy, kGlowScale * size * s, 0.0, m_glowHandle, TRUE);
	}

	//ゲージの輪: たまっていない所は黒、たまった所は色(上から時計回り)
	const double ringScale = kRingScale * size * s;
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, a(kRingBackAlpha));
	SetDrawBright(0, 0, 0);
	DrawRotaGraphF(cx, cy, ringScale, 0.0, m_ringHandle, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, a(255));
	const COLOR_U8 ringColor = canUse ? color : kShortColor;
	SetDrawBright(ringColor.r, ringColor.g, ringColor.b);
	DrawCircleGaugeF(cx, cy, m_rate * 100.0, m_ringHandle, 0.0, ringScale, FALSE);

	//アイコン(足りないときは暗く)。出始めはずらした写しを重ねてぼかす
	const double iconScale = kIconScale * size * s;
	if (canUse) SetDrawBright(255, 255, 255);
	else SetDrawBright(kShortBright, kShortBright, kShortBright);
	if (blur > 0.3f)
	{
		const float d = blur * s;
		SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, a(90));
		DrawRotaGraphF(cx - d, cy - d, iconScale, 0.0, iconHandle, TRUE);
		DrawRotaGraphF(cx + d, cy - d, iconScale, 0.0, iconHandle, TRUE);
		DrawRotaGraphF(cx - d, cy + d, iconScale, 0.0, iconHandle, TRUE);
		DrawRotaGraphF(cx + d, cy + d, iconScale, 0.0, iconHandle, TRUE);
	}
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, a(255 * (1.0f - 0.5f * blur / kInkBlur)));
	DrawRotaGraphF(cx, cy, iconScale, 0.0, iconHandle, TRUE);

	//足りない分の暗い幕(たまった所の先から一周まで)
	if (!canUse)
	{
		SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, a(kVeilAlpha));
		SetDrawBright(0, 0, 0);
		DrawCircleGaugeF(cx, cy, 100.0, m_discHandle, m_rate * 100.0, iconScale, FALSE);
	}

	//1回分たまった瞬間の光の輪
	if (m_readyFlash > 0.0f)
	{
		const float spread = 1.0f + kReadyFlashScale * (1.0f - m_readyFlash);
		SetDrawBright(color.r, color.g, color.b);
		SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, a(255 * m_readyFlash));
		DrawRotaGraphF(cx, cy, kGlowScale * size * spread * s, 0.0, m_glowHandle, TRUE);
		DrawRotaGraphF(cx, cy, ringScale * spread, 0.0, m_ringHandle, TRUE);
	}

	//右下のボタン
	SetDrawBright(255, 255, 255);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, a(255));
	const float badge = kBadgeOffset * size * s;
	DrawRotaGraphF(cx + badge, cy + badge, kBadgeScale * size * s, 0.0, buttonHandle, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, 255);
}

void SkillButtonUI::DrawInkBlot(float x, float y, float scale, float strength) const
{
	if (strength <= 0.0f) return;
	//墨: 黒い丸を少しずつずらして重ね、にじんだ形にする
	const float s = Game::GetScale();
	const float cx = Game::ScaleX(x);
	const float cy = Game::ScaleY(y);
	const double base = kIconScale * kLbScale * scale * s;
	SetDrawBright(0, 0, 0);
	const float offs[5][3] = { { 0.0f, 0.0f, 1.0f }, { -9.0f, 4.0f, 0.7f }, { 8.0f, -6.0f, 0.75f }, { 5.0f, 9.0f, 0.6f }, { -6.0f, -8.0f, 0.55f } };
	for (const auto& o : offs)
	{
		SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, static_cast<int>(kInkBlotAlpha * strength * (o[2] < 1.0f ? 0.6f : 1.0f)));
		DrawRotaGraphF(cx + o[0] * scale * s, cy + o[1] * scale * s, base * o[2], 0.0, m_discHandle, TRUE);
	}
	SetDrawBright(255, 255, 255);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, 255);
}

void SkillButtonUI::DrawButton(float x, float y, int handle, float scale, int alpha) const
{
	SetDrawBright(255, 255, 255);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, alpha);
	DrawRotaGraphF(Game::ScaleX(x), Game::ScaleY(y), scale * Game::GetScale(), 0.0, handle, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, 255);
}

void SkillButtonUI::DrawPlate(float x, float y) const
{
	const float cx = Game::ScaleX(x);
	const float cy = Game::ScaleY(y);
	const float h = kPlateHalf * Game::GetScale();
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kPlateColor.a);
	DrawQuadrangleAA(cx, cy - h, cx + h, cy, cx, cy + h, cx - h, cy, GetColor(kPlateColor.r, kPlateColor.g, kPlateColor.b), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kPlateLineColor.a);
	DrawQuadrangleAA(cx, cy - h, cx + h, cy, cx, cy + h, cx - h, cy, GetColor(kPlateLineColor.r, kPlateLineColor.g, kPlateLineColor.b), FALSE, kPlateLineW * Game::GetScale());
}

void SkillButtonUI::DrawDividers() const
{
	const float cx = Game::ScaleX(kCenterX);
	const float cy = Game::ScaleY(kCenterY);
	const float s = Game::GetScale();
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kPlateLineColor.a);
	const unsigned int color = GetColor(kPlateLineColor.r, kPlateLineColor.g, kPlateLineColor.b);
	for (int i = 0; i < 4; ++i)
	{
		//斜め4方向(45・135・225・315度)
		const float dx = (i == 0 || i == 3) ? 0.7071f : -0.7071f;
		const float dy = (i < 2) ? 0.7071f : -0.7071f;
		DrawLineAA(cx + dx * kDivFrom * s, cy + dy * kDivFrom * s, cx + dx * kDivTo * s, cy + dy * kDivTo * s, color, kDivW * s);
	}
}

void SkillButtonUI::DrawKamon(float alpha) const
{
	if (alpha <= 0.0f) return;
	const float cx = Game::ScaleX(kCenterX);
	const float cy = Game::ScaleY(kCenterY);
	const float s = Game::GetScale();
	const float h = kKamonHalf * s;
	const float o = kKamonOffset * s;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kKamonColor.a * alpha));
	const unsigned int color = GetColor(kKamonColor.r, kKamonColor.g, kKamonColor.b);
	const float offs[4][2] = { { 0.0f, -o }, { o, 0.0f }, { 0.0f, o }, { -o, 0.0f } };
	for (const auto& p : offs)
	{
		const float x = cx + p[0];
		const float y = cy + p[1];
		DrawQuadrangleAA(x, y - h, x + h, y, x, y + h, x - h, y, color, TRUE);
	}
}

void SkillButtonUI::DrawLabels(float alpha) const
{
	if (alpha <= 0.0f) return;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * alpha));
	const unsigned int color = GetColor(kLabelColor.r, kLabelColor.g, kLabelColor.b);
	const unsigned int edge = GetColor(0, 0, 0);
	const float half = kLabelSize * Game::GetScale() * 0.5f;
	//Xの左・Yの上・Bの右・Aの下(字の中心を合わせる)
	const struct { const char* text; float x, y; } labels[] = {
		{ kLabelX, kCenterX - kSpace - kLabelSide, kCenterY },
		{ kLabelY, kCenterX, kCenterY - kSpace - kLabelUp },
		{ kLabelB, kCenterX + kSpace + kLabelSide, kCenterY },
		{ kLabelA, kCenterX, kCenterY + kSpace + kLabelDown },
	};
	for (const auto& l : labels)
	{
		const float w = static_cast<float>(GetDrawStringWidthToHandle(l.text, static_cast<int>(strlen(l.text)), m_labelFont));
		DrawStringFToHandle(Game::ScaleX(l.x) - w * 0.5f, Game::ScaleY(l.y) - half, l.text, color, m_labelFont, edge);
	}
}

void SkillButtonUI::DrawLbPlate(float t) const
{
	const float s = Game::GetScale();
	const float cx = Game::ScaleX(kCenterX - kLbPlateOffset);
	const float cy = Game::ScaleY(kCenterY - kLbPlateOffset);
	//出現: 大きい状態から縮んで、少し行き過ぎて戻る
	const float p = (std::min)(1.0f, (m_appearFrame - kLbAppearStart) / kLbAppearInFrame) - 1.0f;
	const float backRate = 1.0f + 2.7f * p * p * p + 1.7f * p * p;
	const float scale = kLbAppearPopScale + (1.0f - kLbAppearPopScale) * backRate;
	const float h = kLbPlateHalf * scale * s;
	const bool on = t > 0.5f;

	//押している間は後ろに赤い光
	if (t > 0.0f)
	{
		SetDrawBright(kLbPlateOnColor.r, kLbPlateOnColor.g, kLbPlateOnColor.b);
		SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, static_cast<int>(kLbPlateGlowAlpha * t));
		DrawRotaGraphF(cx, cy, kLbPlateGlowScale * s, 0.0, m_glowHandle, TRUE);
		SetDrawBright(255, 255, 255);
	}
	//板と縁(押すと赤く光る)
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kLbPlateColor.a);
	DrawQuadrangleAA(cx, cy - h, cx + h, cy, cx, cy + h, cx - h, cy, GetColor(kLbPlateColor.r, kLbPlateColor.g, kLbPlateColor.b), TRUE);
	const COLOR_U8 line = on ? kLbPlateOnColor : kPlateLineColor;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, line.a);
	DrawQuadrangleAA(cx, cy - h, cx + h, cy, cx, cy + h, cx - h, cy, GetColor(line.r, line.g, line.b), FALSE, (on ? kLbPlateOnLineW : kLbPlateLineW) * s);
	//LBの印(普段は薄く)
	const int iconAlpha = static_cast<int>(kLbPlateIconAlpha + (255 - kLbPlateIconAlpha) * t);
	DrawButton(kCenterX - kLbPlateOffset, kCenterY - kLbPlateOffset, m_buttonLBHandle, kLbPlateIconScale * scale * Pop(kPressLB), iconAlpha);

	//出現した瞬間の光
	if (m_appearFrame >= kLbAppearEnd) return;
	const float flash = static_cast<float>(kLbAppearEnd - m_appearFrame) / (kLbAppearEnd - kLbAppearStart);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, static_cast<int>(255 * flash));
	DrawRotaGraphF(cx, cy, kLbPlateGlowScale * (2.0f - flash) * s, 0.0, m_glowHandle, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, 255);
}

void SkillButtonUI::DrawRbPlate() const
{
	const float s = Game::GetScale();
	const float x = kCenterX + kLbPlateOffset;
	const float y = kCenterY - kLbPlateOffset;
	const float cx = Game::ScaleX(x);
	const float cy = Game::ScaleY(y);
	const float h = kLbPlateHalf * s;

	//使えるときは後ろに翡翠の光(ゆっくり脈打つ)
	if (m_canHeal)
	{
		const float pulse = (std::sin(m_frame * kGlowPulseSpeed * 0.5f) + 1.0f) * 0.5f;
		SetDrawBright(kHealColor.r, kHealColor.g, kHealColor.b);
		SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, static_cast<int>(kHealGlowAlpha * (0.6f + 0.4f * pulse)));
		DrawRotaGraphF(cx, cy, kLbPlateGlowScale * s, 0.0, m_glowHandle, TRUE);
	}
	//回復した瞬間に広がる光
	if (m_healFlash > 0.0f)
	{
		const float spread = 1.0f + kReadyFlashScale * (1.0f - m_healFlash);
		SetDrawBright(kHealColor.r, kHealColor.g, kHealColor.b);
		SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, static_cast<int>(255 * m_healFlash));
		DrawRotaGraphF(cx, cy, kLbPlateGlowScale * 1.6f * spread * s, 0.0, m_glowHandle, TRUE);
	}
	SetDrawBright(255, 255, 255);

	//板と縁(使えるときは翡翠)
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kLbPlateColor.a);
	DrawQuadrangleAA(cx, cy - h, cx + h, cy, cx, cy + h, cx - h, cy, GetColor(kLbPlateColor.r, kLbPlateColor.g, kLbPlateColor.b), TRUE);
	const COLOR_U8 line = m_canHeal ? kHealColor : kPlateLineColor;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, line.a);
	DrawQuadrangleAA(cx, cy - h, cx + h, cy, cx, cy + h, cx - h, cy, GetColor(line.r, line.g, line.b), FALSE, (m_canHeal ? kLbPlateOnLineW : kLbPlateLineW) * s);

	//RBの印(満タンのときは薄く)
	DrawButton(x, y, m_buttonRBHandle, kLbPlateIconScale * Pop(kPressRB), m_canHeal ? 255 : kHealOffAlpha);

	//右に「癒」
	const int labelAlpha = m_canHeal ? 255 : kHealOffAlpha;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, labelAlpha);
	const COLOR_U8 labelColor = m_canHeal ? kHealColor : kShortColor;
	const float half = kLabelSize * s * 0.5f;
	DrawStringFToHandle(Game::ScaleX(x + kLabelRBSide) - half, Game::ScaleY(y) - half, kLabelRB, GetColor(labelColor.r, labelColor.g, labelColor.b), m_labelFont, GetColor(0, 0, 0));

	//残りの数を菱形で(増えた瞬間は光る)
	const float pipY = Game::ScaleY(y + kHealPipY);
	const float pipH = kHealPipHalf * s;
	for (int i = 0; i < m_maxHealCount; i++)
	{
		const float px = Game::ScaleX(x + kLabelRBSide + (i - (m_maxHealCount - 1) * 0.5f) * kHealPipGap);
		const bool isOn = i < m_healCount;
		if (isOn && m_healGainFlash > 0.0f)
		{
			SetDrawBright(kHealColor.r, kHealColor.g, kHealColor.b);
			SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, static_cast<int>(255 * m_healGainFlash));
			DrawRotaGraphF(px, pipY, kLbPlateGlowScale * 0.35f * s, 0.0, m_glowHandle, TRUE);
			SetDrawBright(255, 255, 255);
		}
		const COLOR_U8 c = isOn ? kHealColor : kHealPipOffColor;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
		DrawQuadrangleAA(px, pipY - pipH, px + pipH, pipY, px, pipY + pipH, px - pipH, pipY, GetColor(c.r, c.g, c.b), TRUE);
		DrawQuadrangleAA(px, pipY - pipH, px + pipH, pipY, px, pipY + pipH, px - pipH, pipY, GetColor(0, 0, 0), FALSE, 1.0f * s);
	}
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, 255);
}

void SkillButtonUI::DrawPressFlash(float x, float y, float half, float flash, COLOR_U8 color) const
{
	if (flash <= 0.0f) return;
	const float s = Game::GetScale();
	const float cx = Game::ScaleX(x);
	const float cy = Game::ScaleY(y);
	//板の形の光が少し広がりながら消える
	const float spread = 1.0f + kPressGlowSpread * (1.0f - flash);
	SetDrawBright(color.r, color.g, color.b);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, static_cast<int>(kPressGlowAlpha * flash));
	DrawRotaGraphF(cx, cy, half / kGlowPeakHalf * spread * s, 0.0, m_glowHandle, TRUE);
	SetDrawBright(255, 255, 255);
	//板の縁を明るく
	const float h = half * s;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * flash));
	DrawQuadrangleAA(cx, cy - h, cx + h, cy, cx, cy + h, cx - h, cy, GetColor(color.r, color.g, color.b), FALSE, kPressEdgeW * s);
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, 255);
}

float SkillButtonUI::Pop(int index) const
{
	//押した瞬間に大きく、すぐ戻る
	const float f = m_press[index];
	return 1.0f + kPressPop * f * f;
}
