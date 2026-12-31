#pragma once
#include "Character/Enemy/EnemyBase.h"
#include "Math/Matrix4x4.h"
#include <memory>
#include <vector>

class KingmechGatling;
class KingmechMissile;

//新しいボス(Kingmech)//中身は BossEnemyPirateR0 と同じ(剣・部位破壊で落ちるパーツは無し)
//ステータス・攻撃・アニメのCSVは BossEnemyKingmech〜 を使う
class BossEnemyKingmech :
    public EnemyBase
{
public:
    BossEnemyKingmech(std::weak_ptr<Player> player,Vector3 startPos);
    virtual ~BossEnemyKingmech();

    void Init()override;
    void Update()override;
    void Draw()override;
    bool IsChainAttackLookAtPlayer()const override { return true; }//連撃の2撃目でプレイヤーの方を向く
    bool HasDebugWindow()const override { return true; }//デバッグウィンドウを出す
    bool IsBoss()const override { return true; }
    const char* GetBossName()const override { return "キングメック"; }//仮の名前
    void DrawDebugWindowExtra()override;//大技のボタンと出す条件
    bool IsArmor()const override;//アーマー地面パンチの溜め〜叩きつけるまで

    void OnCollision(Collider& other)override;
    void OnDamage(Collider& other, AttackData& data)override;

    void OnAssasined()override;
    void OnHeadBreak()override;//落とすパーツが無いのでフラグだけ
    void OnPartBreak()override;//落とすパーツが無いのでフラグだけ

    //ガトリングを奪わせる//付いていなければ nullptr
    std::shared_ptr<StolenWeapon> CreateStolenWeapon()override;
    void OnStolenWeaponHit()override;//投げ返されたガトリングが爆発した
    void ThrowStolenGatling();//プレイヤーが投げないとき(BossPartThrow の待ち)に投げさせる

    void FireMissile(const Vector3& landPos);//ミサイルを1発追加する

    //登場演出(KingmechAppear)
    bool StartAppearMovie()override;
    bool IsAppearMoviePlaying()const override;

    //トドメのムービー
    void StartFinisher();
    void StartFinisherCut(const Vector3& normal, const Vector3& center, const Vector3& front);//縦に真っ二つにする
    void SetFinisherCutMove(float slide, float tilt);//左右の半分が外へずれて傾く
    void HideForFinisher();//割れた後に消す(先のフェーズがあるとき)
    bool IsFinisherAnimStopped()const { return m_finisherCut.isActive; }
    bool HasMissile()const { return !m_missiles.empty(); }//飛んでいるミサイルがあるか
protected:
    void ApplyPos()override;
    void DebugExecuteAttack(int index)override;
    int SelectAttackIndex()override;//出す攻撃を選ぶ(無ければ-1)//ボス用の分岐
    bool IsAttackFlowState(const std::shared_ptr<EnemyStateBase>& state)const override;//ミサイルのターンも攻撃中

    //ステートの切り替え//今は EnemyBase と同じ
    std::shared_ptr<EnemyStateBase> NextAfterIdle()override;//Idleの待機時間が終わった
    std::shared_ptr<EnemyStateBase> NextOnArrived()override;//Chaseで攻撃距離に入った、または目的地に着いた
    std::shared_ptr<EnemyStateBase> NextAfterCaution()override;//Cautionの警戒時間が終わった
    std::shared_ptr<EnemyStateBase> NextAfterAttack()override;//攻撃のモーションが終わった
    std::shared_ptr<EnemyStateBase> NextAfterAttackEnd()override;//攻撃の後隙が終わった//攻撃の回数を数える
    std::shared_ptr<EnemyStateBase> NextAfterParry()override;//弾きが終わった
    std::shared_ptr<EnemyStateBase> NextOnPlayerFound()override;//プレイヤーを見つけた
    std::shared_ptr<EnemyStateBase> NextAfterRecover()override;//被弾・ダウン・ガードなどから立ち直った
private:
    //真っ二つの面
    struct FinisherCut
    {
        bool isActive = false;
        Vector3 normal;//横向き//片方の半分の側を向く
        Vector3 center;//面の上の点(足元)
        Vector3 front;//傾ける軸
        float slide = 0.0f;
        float tilt = 0.0f;
    };

    void DrawFinisherCut();
    void DrawFinisherHalf(float sign, const MATRIX& baseMat);//sign:+1でnormalの側、-1で反対側
    void UpdateAttackEffect();//攻撃のアニメに合わせてエフェクトを出す
    //目の光//登場演出で光ってから死ぬまで
    void LightEyes();
    void UpdateEyes();//頭についていかせる
    void StopEyes();
    Vector3 GetEyePos(float side)const;//side=+1/-1で左右の目、0で真ん中
    const EnemyAttackNode& GetArmorAoeNode()const;//攻撃CSVのアーマー地面パンチの行
    std::shared_ptr<EnemyStateBase> CreateNextAttack();//選んだ攻撃のステートを作る//出せなければnullptr
    bool CanArmorAoe();//アーマー地面パンチを出せるか
    void StartArmorAoe();
    void ShakeCamera(float power, float time);
    float GetModelFacingRotY()const;//モデルが向いている向き(Y軸回転)//エフェクトの+Zを前に合わせる
    std::shared_ptr<KingmechGatling> m_gatling;//右腕のガトリング
    std::weak_ptr<StolenWeapon> m_stolenGatling;//奪われたガトリング(持ち主はプレイヤー)
    std::vector<std::unique_ptr<KingmechMissile>> m_missiles;//飛んでいるミサイル

    int m_attackCountSinceLarge = 0;//前の大技(アーマー地面パンチ・ミサイル)から何回攻撃したか
    bool m_isMissileTurnDone = false;//ミサイルのターンを出したか
    int m_attackCountSinceCut = 0;//ガトリングを失ってから何回攻撃したか
    Vector3 m_arenaCenter;//闘技場の中央//ミサイルのターンで移動する
    bool m_isFinisher = false;//トドメのムービー中
    bool m_isFinisherHidden = false;//爆発で消えた
    FinisherCut m_finisherCut;

    //攻撃のエフェクト
    std::weak_ptr<EnemyStateBase> m_effectAttackState;//エフェクトを見ている攻撃のステート//変わったら出し直す
    bool m_isAttackEffectPlayed = false;//この攻撃のエフェクトを出したか
    int m_dashTrailHandle = -1;//ボスについていくダッシュの土煙//ぶつかったら離す

    int m_eyeHandles[2] = { -1, -1 };//目の光のエフェクト

    bool m_wasReloadPressed = false;//前のフレームにF8を押していたか//デバッグ用の攻撃データ読み込み直しを押した瞬間だけ行うため
    bool m_wasIPressed = false;//前のフレームにIを押していたか//デバッグ用のアニメCSV読み込み直し
    bool m_wasMPressed = false;//前のフレームにMを押していたか//デバッグ用のミサイル発射
    bool m_wasHPressed = false;//前のフレームにHを押していたか//デバッグ用のHP1

    friend class BossPartThrow;
    friend class KingmechMissileTurn;
    friend class KingmechArmorAoe;
    friend class KingmechGatlingSupply;
    friend class KingmechGatling;
    friend class KingmechFinisher;
    friend class KingmechAppear;
};

