#pragma once
#include <memory>
#include "DxLib.h"
#include "UI/UIBase.h"

class Player;

//左下のスキルのボタン(LB＋X 弱 / LB＋Y 強)
class SkillButtonUI : public UIBase
{
public:
	SkillButtonUI(std::weak_ptr<Player> player);
	~SkillButtonUI() override;

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//スキル1つ分(アイコン・ゲージの輪・光)
	//scale=出きったときを1、alpha=濃さ、blur=ぼやけ(設計座標)
	void DrawSkill(float x, float y, int iconHandle, int buttonHandle, COLOR_U8 color, float scale, float alpha, float blur) const;
	//LBで切り替わるときに後ろに広がる墨
	void DrawInkBlot(float x, float y, float scale, float strength) const;
	//ボタンの画像(A・B・LB)
	void DrawButton(float x, float y, int handle, float scale, int alpha) const;
	//スキルでないほう(前に決めた十字)
	void DrawPlate(float x, float y) const;//菱形の板
	void DrawDividers() const;//ボタンの間の斜めの線
	void DrawKamon(float alpha) const;//真ん中の家紋
	void DrawLabels(float alpha) const;//ボタンの横の字
	void DrawLbPlate(float t) const;//十字の左上のLBの板
	void DrawRbPlate() const;//十字の右上のRBの板(回復)
	void DrawPressFlash(float x, float y, float half, float flash, COLOR_U8 color) const;//押した所の光
	float Pop(int index) const;//押した瞬間にボタンを大きくする倍率

	//押した瞬間の光(m_press の番号)
	enum PressIndex { kPressX, kPressY, kPressA, kPressB, kPressLB, kPressRB, kPressNum };
	float m_press[kPressNum] = {};

	std::weak_ptr<Player> m_player;

	bool m_isLocked = false;//スキルを使えない(LBの表示を出さない)
	int m_appearFrame = 0;//使えるようになってからのフレーム(LBの板の出現)
	float m_rate = 0.0f;//スキル1回分に対する今のゲージ(0〜1)
	float m_lbRate = 0.0f;//LBで切り替わる動きの進み(0=ボタン 1=スキルのアイコン)
	float m_readyFlash = 0.0f;//1回分たまった瞬間の光(1→0)
	int m_lastSkill = 0;
	bool m_canHeal = false;//回復できる(HPが減っている)
	int m_lastHp = 0;
	int m_healCount = 0;
	int m_maxHealCount = 0;
	int m_lastHealCount = 0;
	float m_healGainFlash = 0.0f;//回復が増えた瞬間の光(1→0)
	float m_healFlash = 0.0f;//回復した瞬間の光(1→0)
	int m_frame = 0;

	int m_weakHandle = -1;//skill_weak
	int m_heavyHandle = -1;//skill_heavy
	int m_ringHandle = -1;//skill_ring
	int m_glowHandle = -1;//skill_glow
	int m_discHandle = -1;//skill_disc
	int m_buttonXHandle = -1;
	int m_buttonYHandle = -1;
	int m_buttonAHandle = -1;
	int m_buttonBHandle = -1;
	int m_buttonLBHandle = -1;
	int m_buttonRBHandle = -1;
	int m_labelFont = -1;
};
