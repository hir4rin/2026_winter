#pragma once
#include "Character/Player/PlayerState.h"
#include "Character/CharacterBase.h"

class PlayerStateDie :
    public PlayerState
{
public:
    PlayerStateDie(std::weak_ptr<Player> player, CharacterBase::AttackData& data);
    virtual ~PlayerStateDie();
    void Enter() override;
    void Update() override;
    void Exit() override;
	void DebugDraw()override;
private:
	bool m_isFallSePlayed = false;//倒れた音を鳴らしたか
};

