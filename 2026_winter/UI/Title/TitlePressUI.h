#pragma once
#include "UI/UIBase.h"

//PRESS A BUTTON(明滅・押したら白く光って抜ける)
class TitlePressUI : public UIBase
{
public:
	~TitlePressUI();
	void Init()override;
	void Update()override;
	void Draw()override;

	void Show();
	//押されたとき
	void Decide();

private:
	void DrawBlink();
	void DrawDecide();
	//文字を描く(中心からの倍率・色・ずらし)
	void DrawPressText(float scale, unsigned int color, float offsetX, float offsetY);

	int m_font = -1;
	int m_glowHandle = -1;
	int m_frame = 0;
	bool m_isDecided = false;
	int m_decideFrame = 0;
};
