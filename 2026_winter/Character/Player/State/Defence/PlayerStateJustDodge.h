#pragma once
#include "Character/Player/PlayerState.h"
#include "PlayerStateDodge.h"

//ジャスト回避成功後の状態//PlayerStateDodgeでジャスト回避が成功したら遷移する
class PlayerStateJustDodge : public PlayerState
{
public:
    PlayerStateJustDodge(std::weak_ptr<Player> player, PlayerStateDodge::AvoidState avoidState, std::weak_ptr<EnemyBase> dodgedEnemy);
    virtual ~PlayerStateJustDodge();
    void Enter() override;
    void Update() override;
    void Exit() override;

    void DebugDraw() override;

    bool IsInvincible()const override { return true; }//ジャスト回避中はずっと無敵
private:
    PlayerStateDodge::AvoidState m_avoidState;//直前の回避が前回避か後ろ回避か//アニメーションの切り替えに使う
    std::weak_ptr<EnemyBase> m_dodgedEnemy;//回避した攻撃の持ち主
    bool m_isCounterReserved = false;//反撃の入力があったか
    float m_frame = 0.0f;//始まってからのフレーム(自分の時間)
    float m_afterImageTimer = 0.0f;//次の残像までのフレーム
};

