#pragma once
#include "Character/Enemy/EnemyBase.h"
#include "Math/Matrix4x4.h"
#include "Character/Enemy/EnemyPart.h"
#include <memory>
class EnemySwordman :
    public EnemyBase
{
public:
    EnemySwordman(std::weak_ptr<Player> player,Vector3 startPos);
    virtual ~EnemySwordman();

    void Init()override;
    void Update()override;
    void Draw()override;

    void OnCollision(Collider& other)override;
    void OnDamage(Collider& other, AttackData& data)override;

    void OnAssasined()override;
    void OnHeadBreak()override;
    void OnPartBreak()override;//攻撃で部位破壊したら左腕を落とす
    void SetOpacity(float rate)override;//本体に加えて、切り離したパーツの不透明度も設定する

    //奪える武器(剣)
    std::shared_ptr<StolenWeapon> CreateStolenWeapon() override;
    void OnStolenWeaponHit() override;//投げ返された剣が刺さった//即死
    void OnStolenWeaponReturned() override;
private:
    void SetSwordVisible(bool isVisible);//自分の剣を出す・隠す
    void SetUpBreakLeftArm();
    void SetUpBreakHead();
    
private:

    int m_hitEfHandle = -1;//ヒットエフェクトのハンドル
    int m_hitEfPlayingHandle = -1;//再生中のヒットエフェクトのハンドル

    int m_leftArmModelHandle = -1;//部位破壊で落ちる左腕のモデル
    int m_headModelHandle = -1;//部位破壊で落ちる頭(ヘルメット)のモデル
    bool m_isBreakLeftArm = false;//左腕を部位破壊したか
    bool m_isBreakHead = false;//頭を部位破壊したか

    bool m_wasReloadPressed = false;//前のフレームにF8を押していたか//デバッグ用の攻撃データ読み込み直しを押した瞬間だけ行うため

    std::shared_ptr<EnemyPart> m_leftArmPart;//切り離された左腕(当たり判定・落下・回転を持つ)
    std::shared_ptr<EnemyPart> m_headPart;//切り離された頭(当たり判定・落下・回転を持つ)
};

