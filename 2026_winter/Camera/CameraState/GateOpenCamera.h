#pragma once
#include "CameraStateBase.h"

//扉が開くところを見せるカメラ//終わったら追従カメラに戻る(入力止めは追従カメラが解く)
class GateOpenCamera : public CameraStateBase
{
public:
	//gatePos:扉の真ん中
	GateOpenCamera(std::weak_ptr<CameraManager> owner, const Vector3& gatePos, float gateRotYDeg);
	virtual ~GateOpenCamera();
	virtual void Enter(CameraData data)override;
	virtual void Update()override;
	virtual void Exit()override;

	void FixCameraPos() override;
	void CameraSetting() override;

	Type GetCameraType()const override { return Type::GateOpenCamera; }
	virtual BlendSetting GetBlendSetting()const override
	{
		return BlendSetting{
			.mode = BlendSetting::Mode::Lerp,
			.duration = kBlendDuration,
			.easingPower = 2.0f,
			.pivot = Vector3()
		};
	}
	//GetOverrideBlendSetting は書かない(書くと追従カメラに向きが引き継がれない)

private:
	static constexpr float kBlendDuration = 30.0f;//ブレンドにかけるフレーム数

	Vector3 m_gatePos;
	float m_gateRotYDeg = 0.0f;
	float m_timer = 0.0f;
};
