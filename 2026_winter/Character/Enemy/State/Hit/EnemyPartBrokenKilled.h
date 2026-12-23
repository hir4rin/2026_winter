#pragma once
#include "Character/Enemy/State/EnemyStateBase.h"
#include "../../../CharacterBase.h"
class EnemyPartBrokenKilled :
    public EnemyStateBase
{
public:
    enum class PartBrokenKill
    {
        Start,
        Execute,
        End,
    };
public:
    EnemyPartBrokenKilled(std::weak_ptr<EnemyBase> owner, CharacterBase::PartBrokenPattern pattern);
    virtual ~EnemyPartBrokenKilled();

    void Enter() override;

    void Update()override;
    void Exit()override;

    void DebugDraw()override;
    const char* GetName()const override { return "PartBrokenKilled"; }
    DebugCategory GetDebugCategory()const override { return DebugCategory::Dead; }

private:
    void ShortPatternUpdate();
    void LongPatternUpdate();
private:
    PartBrokenKill m_state = PartBrokenKill::Start;
    float m_startTimer = 0.0f;
    float m_excuteTimer = 0.0f;

    CharacterBase::PartBrokenPattern m_pattern;

};

