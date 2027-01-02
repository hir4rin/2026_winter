#pragma once
#include "Character/Enemy/State/EnemyStateBase.h"
#include "Math/Vector3.h"
#include <memory>

class BossEnemyButcher;
class ButcherAppearCamera;
enum class AsyncData : int;

//登場ムービー//歩いてくる剣兵が鬼に気づく→殴り飛ばす→吠える→戦闘開始
//このステートが時計を1つ持ち、カメラ(ButcherAppearCamera)と剣兵役(ButcherMovieVictim)に今の時間を渡す
class ButcherAppear :
    public EnemyStateBase
{
public:
    ButcherAppear(std::weak_ptr<EnemyBase> owner, bool hasCar);//hasCar: 剣兵がぶつかる車があるか//無ければ床を滑る
    virtual ~ButcherAppear();

    void Enter() override;
    void Update()override;
    void Exit()override;

    const char* GetName()const override { return "ButcherAppear"; }
    DebugCategory GetDebugCategory()const override { return DebugCategory::Move; }
    std::string GetDebugInfo()const override;

private:
    enum class Phase
    {
        Stand,//壁のように立っている//剣兵が歩いてきて気づく
        WindUp,//ゆっくり振りかぶる
        Swing,//石槌を振って剣兵に当てる
        SwingEnd,//振り抜いた後//剣兵が飛んでいって落ちる
        Roar,//吠える
        Ready,//構えて、操作に戻るのを待つ
    };

    void ChangePhase(Phase phase);//アニメも切り替える
    bool IsJustTime(float time)const;//今のフレームでその時間になったか(1回だけtrue)

    void UpdateStand();
    void UpdateWindUp();
    void UpdateSwing();
    void UpdateSwingEnd();
    void UpdateRoar();

    void OnHit();//剣兵に当たる
    void OnHitBlood();//殴った所の床の血
    void OnCrash();//剣兵が車にぶつかる(車が無ければ床に落ちる)
    void OnCrashBlood();
    void OnBodyFall();//剣兵が倒れた所の血
    void OnRoar();//吠える

    std::shared_ptr<BossEnemyButcher> GetBoss()const;
    Vector3 ToWorld(const Vector3& local)const;//台本の位置→ワールド
    void PlayEffect(AsyncData effect, const Vector3& local, float scale, float rotYDeg);
    void SpawnFloorBlood(const Vector3& local, float rotYDeg, bool isLarge);
    void Impact(float shakePower, float shakeTime, float punchDeg, float punchTime);//カメラの揺れと画角
    void PlacePlayer();//プレイヤーを終わりの位置に立たせる
    void ReturnCamera();//追従カメラに戻す
    void Finish();

private:
    std::shared_ptr<ButcherAppearCamera> m_camera;
    Vector3 m_origin;//台本の原点(中ボスが出てくる位置)
    float m_time = 0.0f;//台本の時間//ヒットストップ中はゆっくり進む
    float m_prevTime = 0.0f;//前のフレームの時間
    Phase m_phase = Phase::Stand;
    bool m_isFinished = false;
    bool m_hasCar = true;
};
