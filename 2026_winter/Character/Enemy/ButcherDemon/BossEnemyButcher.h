#pragma once
#include "Character/Enemy/EnemyBase.h"
#include <memory>
#include <string>

class ButcherHammer;
class ButcherMovieVictim;

//中ボス(ButcherDemon)//石のハンマーを持った、のろいけど一発が重い敵
//ガードはしない//回り込み(Caution)と後ずさり(Back)もしない
//ステータス・攻撃・アニメのCSVは BossEnemyButcher〜 を使う
class BossEnemyButcher :
    public EnemyBase
{
public:
    BossEnemyButcher(std::weak_ptr<Player> player, Vector3 startPos);
    virtual ~BossEnemyButcher();

    void Init()override;
    void Update()override;
    void Draw()override;
    bool HasDebugWindow()const override { return true; }//デバッグウィンドウを出す
    bool IsBoss()const override { return true; }
    bool IsArmor()const override;//大技の溜め〜叩きつけるまで
    const char* GetBossName()const override { return "石槌の鬼"; }//仮の名前
    const char* GetBossBgm()const override { return "MidBoss"; }

    bool StartAppearMovie()override;//登場ムービー(ButcherAppear)を始める//ボスチャレンジ用(車が無い)
    bool StartMidBossMovie()override;//チャプター2用(車にぶつかる)
    bool IsAppearMoviePlaying()const override;

    void OnCollision(Collider& other)override;
    void OnDamage(Collider& other, AttackData& data)override;

    void OnHeadBreak()override;//落とすパーツが無いのでフラグだけ
    void OnPartBreak()override;//落とすパーツが無いのでフラグだけ
    void SetOpacity(float rate)override;//本体に加えて、ハンマーの不透明度も設定する
protected:
    int SelectAttackIndex()override;//出す攻撃を選ぶ(無ければ-1)

    //ステートの切り替え
    std::shared_ptr<EnemyStateBase> NextAfterIdle()override;//Idleの待機時間が終わった
    std::shared_ptr<EnemyStateBase> NextOnArrived()override;//Chaseで攻撃距離に入った、または目的地に着いた
    std::shared_ptr<EnemyStateBase> NextAfterAttack()override;//攻撃のモーションが終わった//攻撃の回数を数える
    std::shared_ptr<EnemyStateBase> NextAfterAttackEnd()override;//攻撃の後隙が終わった
private:
    void ResetLargeCount();//大技を出すまでの回数を0に戻す
    std::shared_ptr<EnemyStateBase> TryAttack();//攻撃できるなら予備動作のステートを返す//できなければnullptr
    void UpdateMotionEffect();//アニメに合わせて音・エフェクトを出す
    void UpdateAttackEffect();//攻撃の振りと当たる瞬間
    void UpdateStepSe();//足音
    void UpdateVoice();//ステートに入った瞬間の声
    void PlayAttackVoice(const std::string& name);//溜めの声//止められるように名前を覚える
    void StopAttackVoice();//溜めの声を消す
    void PlayDust(float scale);//足元に土煙
    void ShakeCamera(float power, float time);
    void AdjustAttackTarget();//踏み込み先を、判定の中心がプレイヤーに重なる所まで手前にする

    std::shared_ptr<ButcherHammer> m_hammer;//右手のハンマー
    std::shared_ptr<ButcherMovieVictim> m_victim;//ムービーで殴られる剣兵役//ムービーが無ければnullptr
    int m_attackCountSinceLarge = 0;//前の大技から何回攻撃したか
    std::weak_ptr<EnemyStateBase> m_effectState;//音・エフェクトを出しているステート//変わったら出し直す
    std::string m_attackVoice;//鳴らしている溜めの声//空なら無し
    bool m_isStartRoared = false;//戦いの始まりに吠えたか
    bool m_isSwingPlayed = false;//振る音を鳴らしたか
    bool m_isImpactPlayed = false;//当たる瞬間・倒れた瞬間のエフェクトを出したか
    float m_prevStepFrame = 0.0f;//前のフレームの歩きのアニメのフレーム
    int m_interruptCount = 0;//前の大技から何回溜めを止められたか

    bool m_wasReloadPressed = false;//前のフレームにF8を押していたか//デバッグ用の攻撃データ読み込み直しを押した瞬間だけ行うため
    bool m_wasIPressed = false;//前のフレームにIを押していたか//デバッグ用のアニメCSV読み込み直し

    friend class ButcherAppear;
};
