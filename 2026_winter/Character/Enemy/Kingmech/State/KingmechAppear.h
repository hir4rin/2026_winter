#pragma once
#include "Character/Enemy/State/EnemyStateBase.h"
#include "Math/Vector3.h"
#include <memory>

class BossEnemyKingmech;

//登場演出//うずくまって待つ→目が光る→起き上がる→吠える→戦闘開始
//カメラは BossAppearCamera(目のアップ)→ BossAppearRiseCamera(起き上がりを見上げる)
class KingmechAppear :
    public EnemyStateBase
{
public:
    KingmechAppear(std::weak_ptr<EnemyBase> owner);
    virtual ~KingmechAppear();

    void Enter() override;
    void Update()override;
    void Exit()override;

    const char* GetName()const override { return "KingmechAppear"; }
    DebugCategory GetDebugCategory()const override { return DebugCategory::Move; }

    bool IsPlaying()const;//演出中か

private:
    std::shared_ptr<BossEnemyKingmech> GetBoss()const;
    void ChangeAnim(const char* key, bool isLoop, float blendFrame = -1.0f);
    void ChangeCamera(bool isRise);//false:目のアップ true:起き上がりを見上げる
    Vector3 GetEyePos(float side)const;//side=+1/-1で左右の目
    void UpdateEyePos();
    void StopEyes();
    void Finish();

private:
    float m_frame = 0.0f;//経過フレーム(実フレーム)
    int m_step = 0;//進んだ段(目・起き上がり・吠える)
    int m_eyeHandles[2] = { -1, -1 };//目の光のエフェクト
    bool m_isFinished = false;
};
