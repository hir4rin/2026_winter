#pragma once
#include "Character/Enemy/State/EnemyStateBase.h"

class FixedAttackCol;

//アーマー地面パンチ//拳を上げて溜める(アーマー)→叩きつけてまわり全体に当てる→大きな隙
//値は攻撃CSVのkArmorAoeAttackIndexの行
class KingmechArmorAoe :
    public EnemyStateBase
{
public:
    enum class Phase
    {
        Charge,//溜め//この間に割られたら止まる
        Slam,//叩きつける
        Recover,//後隙
    };

    KingmechArmorAoe(std::weak_ptr<EnemyBase> owner);
    virtual ~KingmechArmorAoe();

    void Enter() override;
    void Update()override;
    void Exit()override;

    bool IsArmor()const;//溜め始めから判定が終わるまで

    const char* GetName()const override { return "KingmechArmorAoe"; }
    DebugCategory GetDebugCategory()const override;
    std::string GetDebugInfo()const override;

private:
    void ChangePhase(Phase next);
    void UpdateSlam();
    void PlayImpact();//地面に当たった瞬間の音・エフェクト・揺れ
    void CreateCol();
    void ReleaseCol();
    void StopWarning();//予告の円を消す

    Phase m_phase = Phase::Charge;
    float m_frame = 0.0f;//今の段階の経過時間
    bool m_isImpacted = false;//地面に当たったか
    int m_warningEffect = -1;//予告の円
    std::shared_ptr<FixedAttackCol> m_attackCol;
};
