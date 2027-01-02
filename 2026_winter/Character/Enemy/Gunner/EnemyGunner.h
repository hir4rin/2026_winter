#pragma once
#include "Character/Enemy/EnemyBase.h"
#include "Character/Enemy/EnemyPart.h"
#include "Character/Enemy/Gunner/EnemyAimLine.h"
#include <memory>
#include <vector>
class EnemyGunnerWeapon;
class EnemyGunner :
    public EnemyBase
{
public:
    EnemyGunner(std::weak_ptr<Player> player,Vector3 startPos);
    virtual ~EnemyGunner();

    void Init()override;
    void Update()override;
    void Draw()override;

    void OnCollision(Collider& other)override;
    void OnDamage(Collider& other, AttackData& data)override;

    void OnAssasined()override;
    void OnHeadBreak()override;
    void OnPartBreak()override;//攻撃で部位破壊したら左腕を落とす
    void SetOpacity(float rate)override;//本体に加えて、銃と切り離したパーツの不透明度も設定する

    //射撃-----------------------------------------------------------------
    bool UseAttackCol()const override;//近接の判定を出すのは銃床打ちだけ
    void OnAttackFire()override;//射撃のときだけ弾を1発撃つ
    std::vector<std::shared_ptr<EnemyBullet>> TakeFiredBullets()override;
    void DrawAimLine()override;
    bool IsSightBlocked()const override { return m_isSightBlocked; }
protected:
    int SelectAttackIndex()override;//近ければ銃床打ち、遠くて壁が無ければ射撃
    float GetKeepDistance()const override;
    AttackTokenType GetAttackTokenType(int attackIndex)const override;
    std::shared_ptr<EnemyStateBase> NextAfterAttackEnd()override;//リロードが終わったら横歩き
private:
    static bool IsShootIndex(int attackIndex);//射撃(1〜3発目)か
    void UpdateSight();//プレイヤーとの間に壁があるかを調べる
    void UpdateAim();//狙う向きと照準線を決める
    void PlayAimSe(bool isLocked);//狙い始め・固定の瞬間に鳴らす
    Vector3 CalcAimEnd(const Vector3& start)const;//照準線の先(壁まで)
    void SetUpBreakLeftArm();
    void SetUpBreakHead();

private:

    int m_leftArmModelHandle = -1;//部位破壊で落ちる左腕のモデル(盾なし)
    int m_headModelHandle = -1;//部位破壊で落ちる頭(ヘルメット)のモデル
    bool m_isBreakLeftArm = false;//左腕を部位破壊したか
    bool m_isBreakHead = false;//頭を部位破壊したか

    bool m_wasReloadPressed = false;//前のフレームにF8を押していたか//デバッグ用の攻撃データ読み込み直しを押した瞬間だけ行うため

    std::shared_ptr<EnemyGunnerWeapon> m_weapon;//武器
    std::shared_ptr<EnemyPart> m_leftArmPart;//切り離された左腕(当たり判定・落下・回転を持つ)
    std::shared_ptr<EnemyPart> m_headPart;//切り離された頭(当たり判定・落下・回転を持つ)

    //射撃
    Vector3 m_aimDir;//撃つ向き//狙っている間だけ変わり、固定したら3発とも同じ
    EnemyAimLine m_aimLine;//照準線
    bool m_isAiming = false;//狙い始めたか//音を1回だけ鳴らす用
    bool m_isAimLocked = false;//狙いが固定されたか//音を1回だけ鳴らす用
    std::vector<std::shared_ptr<EnemyBullet>> m_firedBullets;//撃ってまだEnemyManagerに渡していない弾
    bool m_isSightBlocked = false;//プレイヤーとの間に壁があるか
    float m_sightTimer = 0.0f;//次に壁を調べるまでの時間

    friend class EnemyGunnerWeapon;
};
