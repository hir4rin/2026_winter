#pragma once
#include "Character/Player/PlayerState.h"

class EnemyBase;

class PlayerStateAssasin :public PlayerState
{
public:
    enum class AssasinState
    {
        Start,
        Execute,
        End,
    };
public:
    PlayerStateAssasin(std::weak_ptr<Player> player);
    virtual ~PlayerStateAssasin();
    void Enter() override;
    void Update() override;
    void Exit() override;

    void DebugDraw() override;
    bool IsInvincible()const override { return true; }//無敵
private:
    void UpdateSe();//アニメのフレームで音を鳴らす

    AssasinState m_state;
    int m_seIndex = 0;//次に鳴らす音
    float m_startTimer = 0.0f;
    float m_excuteTimer = 0.0f;
};

