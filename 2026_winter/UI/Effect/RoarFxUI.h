#pragma once
#include "UI/UIBase.h"
#include "Math/Vector3.h"

//ボスが吠えたときの画面効果(空気の波・放射ブラー・色ずれ)
//3Dの後・ほかのUIより先に描く(UIManagerの登録の順番)
class RoarFxUI : public UIBase
{
public:
	RoarFxUI();
	~RoarFxUI() override;

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	struct FxConstant
	{
		float param[4];//放射ブラー・横/縦・頭の位置(UV)
		float ringR[4];//波の半径
		float ringA[4];//波の強さ
		float param2[4];//ふちの暗さ・色ずれ
	};

	int m_shader = -1;
	int m_constantBuffer = -1;
	int m_screen = -1;//今の画面の写し
	int m_frame = -1;//吠えてからのフレーム(-1なら無し)
	Vector3 m_worldPos;//頭の位置
	float m_centerU = 0.5f;
	float m_centerV = 0.4f;
};
