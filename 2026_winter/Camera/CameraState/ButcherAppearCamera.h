#pragma once
#include "CameraStateBase.h"

class EnemyBase;

//中ボスの登場ムービーのカメラ//Phaseごとに決まった位置を映す
//時間は鬼のステート(ButcherAppear)から受け取る//自分では数えない
class ButcherAppearCamera : public CameraStateBase
{
public:
	//origin:台本の原点(中ボスが出てくる位置)
	ButcherAppearCamera(std::weak_ptr<CameraManager> owner, std::weak_ptr<EnemyBase> boss, const Vector3& origin);
	virtual ~ButcherAppearCamera();
	virtual void Enter(CameraData data)override;
	virtual void Update()override;
	virtual void Exit()override;

	void FixCameraPos() override;
	void CameraSetting() override;

	void SetTime(float time) { m_time = time; }//台本の時間

	Type GetCameraType()const override { return Type::ButcherAppearCamera; }
	virtual BlendSetting GetBlendSetting()const override
	{
		return BlendSetting{
			.mode = BlendSetting::Mode::None,
			.duration = 0.0f,
			.easingPower = 1.0f,
			.pivot = Vector3()
		};
	}

private:
	enum class Phase
	{
		Side,//横から、剣兵と一緒に歩く
		LookUp,//見上げて、鬼だと分かる
		Hit,//剣兵が殴られる
		Crash,//カット//剣兵が車にぶつかる(車が無ければ床に落ちる)
		Roar,//カット//吠える
		Back,//プレイヤーの後ろまで引く
	};

	void UpdatePhase();//時間が来たら次のPhaseへ

	void UpdateSide();
	void UpdateLookUp();
	void UpdateHit();
	void UpdateCrash();
	void UpdateRoar();
	void UpdateBack();

	void ApplyCamera();//決めた位置・注視点・視野角をカメラに入れる

private:
	std::weak_ptr<EnemyBase> m_boss;
	Vector3 m_origin;
	float m_time = 0.0f;
	Phase m_phase = Phase::Side;
};
