#pragma once
#include "Character/Enemy/State/EnemyStateBase.h"



//一定時間ダウンする//中ボスのアーマーを崩したときは、アニメも流す

class EnemyKnockDown :
    public EnemyStateBase
{
public:
    //isPlayAnim:倒れる・倒れている・起き上がるアニメを流すか//KnockDownのアニメが無い敵はfalse
    EnemyKnockDown(std::weak_ptr<EnemyBase> owner, bool isPlayAnim = false);
    virtual ~EnemyKnockDown();

    void Enter() override;

    void Update()override;
    void Exit()override;

    void DebugDraw()override;
    const char* GetName()const override { return "KnockDown"; }
    DebugCategory GetDebugCategory()const override { return DebugCategory::Hit; }

private:
    //アニメの段階
    enum class AnimPhase
    {
        Start,//倒れる
        Loop,//倒れている
        End,//起き上がる
    };

    float m_downTime = 0.0f;//ダウンしている時間
    bool m_isPlayAnim = false;//アニメを流すか
    AnimPhase m_animPhase = AnimPhase::Start;
};
