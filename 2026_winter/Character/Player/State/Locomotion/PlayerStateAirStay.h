#pragma once
#include "Character/Player/PlayerState.h"
class Input;

//打ち上げた後に空中で止まる
class PlayerStateAirStay : public PlayerState
{
public:
	PlayerStateAirStay(std::weak_ptr<Player> player);
	virtual ~PlayerStateAirStay();
	void Enter() override;
	void Update() override;
	void Exit() override;
	void DebugDraw()override;

private:
	void Move(Input& input);//浮いている間の移動処理
	float m_stayTime = 0.0f;//浮いている時間
};
