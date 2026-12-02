#pragma once
#include "Character/Enemy/State/EnemyStateBase.h"

//ガード中に当たったあと、OnDamageがどうするか
enum class GuardHitResult
{
    Blocked,//ここで終わる(弾き・ゲージ・ブレイク)
    DamageOnly,//ダメージだけ入れてガードのまま
    Damage,//今まで通りダメージ＋被弾のステート
};

class EnemyGuard :
    public EnemyStateBase
{
public:
    EnemyGuard(std::weak_ptr<EnemyBase> owner);
    virtual ~EnemyGuard();

    void Enter() override;

    void Update()override;
    void Exit()override;

    void DebugDraw()override;
    const char* GetName()const override { return "Guard"; }
    DebugCategory GetDebugCategory()const override { return DebugCategory::Guard; }
    std::string GetDebugInfo()const override;//ガードゲージと経過フレーム


    GuardHitResult OnGuardHit();
protected:
    virtual std::shared_ptr<EnemyStateBase> CreateGuardBreakState();//ガードブレイクのステートを作る

};

