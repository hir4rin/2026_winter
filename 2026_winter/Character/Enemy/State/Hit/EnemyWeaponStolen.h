#pragma once
#include "Character/Enemy/State/EnemyStateBase.h"

//武器を奪われている間//その場で倒れたまま待つ(攻撃してこない)
class EnemyWeaponStolen :
    public EnemyStateBase
{
public:
    EnemyWeaponStolen(std::weak_ptr<EnemyBase> owner);
    virtual ~EnemyWeaponStolen();

    void Enter() override;
    void Update()override;
    void Exit()override;

    const char* GetName()const override { return "EnemyWeaponStolen"; }
    DebugCategory GetDebugCategory()const override { return DebugCategory::Hit; }

private:
    float m_frame = 0.0f;//経過時間
};
