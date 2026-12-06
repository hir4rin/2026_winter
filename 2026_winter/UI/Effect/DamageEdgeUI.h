#pragma once
#include "UI/UIBase.h"
#include <memory>

class Player;

//被弾したときに画面の縁を赤くする
class DamageEdgeUI : public UIBase
{
public:
	explicit DamageEdgeUI(std::weak_ptr<Player> player);
	~DamageEdgeUI() override;

	void Init() override;
	void Update() override;
	void Draw() override;

private:
	std::weak_ptr<Player> m_player;
	int m_handle = -1;
	int m_lastDamageCount = 0;//前のフレームの被弾回数
	int m_frame = -1;//被弾してからのフレーム(-1で出さない)
};
