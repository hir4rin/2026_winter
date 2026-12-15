#pragma once
#include "CameraStateBase.h"

class EnemyBase;

//ボスの登場演出 1つ目//うずくまったボスの目のアップ
//次は BossAppearRiseCamera(切り替えはボスのステート KingmechAppear)
class BossAppearCamera : public CameraStateBase
{
public:
	BossAppearCamera(std::weak_ptr<CameraManager> owner, std::weak_ptr<EnemyBase> boss);
	virtual ~BossAppearCamera();
	virtual void Enter(CameraData data)override;
	virtual void Update()override;
	virtual void Exit()override;

	void FixCameraPos() override;
	void CameraSetting() override;

	Type GetCameraType()const override { return Type::BossAppearCamera; }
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
	void ApplyShot();

private:
	std::weak_ptr<EnemyBase> m_boss;
	Vector3 m_bossPos;//Enterのときのボスの足元
	Vector3 m_front;//ボス→カメラの向き(水平)
	float m_timer = 0.0f;//実フレーム
};
