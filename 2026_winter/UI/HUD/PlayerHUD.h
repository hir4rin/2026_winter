#pragma once
#include <memory>
#include "DxLib.h"
#include "UI/UIBase.h"

class Player;

//プレイヤーのHP・スキルゲージ・必殺技ゲージ
class PlayerHUD : public UIBase
{
public:
	PlayerHUD(std::weak_ptr<Player> player);
	~PlayerHUD() override;

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	//道に沿った位置と向き(設計座標)
	struct PathPoint
	{
		float x, y;
		float nx, ny;//外向き
	};
	PathPoint GetPathPoint(float rate) const;

	//設計座標 → 画面
	VECTOR ToScreen(float x, float y) const;

	void UpdateAppear();//ゲージの出現(チュートリアルを閉じた後)
	void UpdateTassel();
	void UpdateUltActive();//必殺技の発動中の効き具合・火の粉

	void DrawUlt();
	void DrawUltAppear(float cx, float cy, float s);//紋章がはまった後の光と波紋
	void DrawUltSwirl(float cx, float cy, float s, float power);//輪の外を回る血の渦
	void DrawUltTip(float cx, float cy, float s, float power);//減っていく先が燃える
	//青い版の上に赤い版を重ねる(赤くなる割合で)
	void DrawUltTinted(int blue, int red, float cx, float cy, float scale, int add);
	void DrawUltGaugeTinted(int blue, int red, float cx, float cy, double percent, float scale, int add);
	void DrawHp();
	void DrawSkillFrame();//スキルの枠と目釘
	void DrawSkill();
	void DrawTassel();

	//シートの画像を道の0〜rateの所だけ描く
	void DrawHpRange(int handle, float from, float to, COLOR_U8 color);
	//スキルの帯のfrom〜toの所だけ描く
	void DrawSkillRange(int handle, float from, float to, COLOR_U8 color);
	void DrawSheetPolygon(const float (*pos)[2], int num, int handle, COLOR_U8 color);

	//今の値に表示を近づける
	float Follow(float disp, float target, float rate) const;

	std::weak_ptr<Player> m_player;

	//表示用の割合(0〜1)
	float m_dispHpRate = 1.0f;
	float m_trailRate = 1.0f;//減った分の残像
	int m_trailWait = 0;
	float m_dispSkill = 0.0f;//スキル(1回分=1)
	float m_dispUltRate = 0.0f;

	int m_lastHp = 0;
	int m_lastSkill = 0;
	float m_lastUlt = 0.0f;

	float m_readyFlash = 0.0f;//1回分たまった瞬間
	float m_useFlash = 0.0f;//使った瞬間
	float m_useFrom = 0.0f;//使った所(帯の割合)
	float m_useTo = 0.0f;

	//房の揺れ(度)
	float m_swing = 0.0f;
	float m_swingVel = 0.0f;
	float m_tipSwing = 0.0f;//毛先(遅れてついてくる)
	float m_tipSwingVel = 0.0f;

	int m_frame = 0;

	//出現してからのフレーム(0=まだ出ていない)
	int m_skillAppearFrame = 0;
	int m_ultAppearFrame = 0;

	//必殺技の発動中
	float m_ultActiveRate = 0.0f;//0〜1(赤くなる・渦が出る)
	struct Ember
	{
		float x, y;//出た所(輪の中心から)
		float angle;//飛ぶ向き
		float dist;//飛ぶ距離
		float frame;//経過
		bool isAlive;
	};
	static constexpr int kEmberMax = 32;
	Ember m_embers[kEmberMax] = {};
	float m_emberSpawn = 0.0f;

	int m_frameSheet = -1;//hud_frame
	int m_skillFrameSheet = -1;//hud_skillframe
	int m_skillPinHandle = -1;//hud_skillpin
	int m_fillSheet = -1;//hud_fill
	int m_bandSheet = -1;//hud_band
	int m_tasselHandle = -1;//hud_tassel
	int m_ultBaseHandle = -1;//UltGaugeBase
	int m_ultFrameHandle = -1;//UltGauge
	int m_ultColorHandle = -1;//UltGaugeColor
	int m_ultMaxHandle = -1;//UltGauge_circle
	int m_ultGlowHandle = -1;//hud_ultglow
	int m_ultSparkHandle = -1;//hud_spark
	int m_ultBaseRedHandle = -1;//UltGaugeBase_red
	int m_ultColorRedHandle = -1;//UltGaugeColor_red
	int m_ultGlowRedHandle = -1;//hud_ultglow_red
	int m_ultSparkRedHandle = -1;//hud_spark_red
	int m_ultSwirlHandle = -1;//hud_ultswirl
	int m_ultDotHandle = -1;//hud_ultdot
	int m_markOnHandle = -1;//hud_markon
	int m_markOffHandle = -1;//hud_markoff
};
