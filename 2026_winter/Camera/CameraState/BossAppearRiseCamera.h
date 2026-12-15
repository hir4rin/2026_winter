#pragma once
#include "CameraStateBase.h"

class EnemyBase;

//ボスの登場演出 2つ目//起き上がって吠えるボスを低い所から見上げる
//終わったらボスのステート KingmechAppear が PlayerCamera に戻す
class BossAppearRiseCamera : public CameraStateBase
{
public:
	BossAppearRiseCamera(std::weak_ptr<CameraManager> owner, std::weak_ptr<EnemyBase> boss);
	virtual ~BossAppearRiseCamera();
	virtual void Enter(CameraData data)override;
	virtual void Update()override;
	virtual void Exit()override;

	void FixCameraPos() override;
	void CameraSetting() override;

	Type GetCameraType()const override { return Type::BossAppearRiseCamera; }
	virtual BlendSetting GetBlendSetting()const override
	{
		return BlendSetting{
			.mode = BlendSetting::Mode::None,
			.duration = 0.0f,
			.easingPower = 1.0f,
			.pivot = Vector3()
		};
	}
	//戦闘のカメラへ戻るときのブレンド(ゆっくり引く)
	virtual BlendSetting GetOverrideBlendSetting()const override;

private:
	void ApplyShot();

private:
	std::weak_ptr<EnemyBase> m_boss;
	Vector3 m_bossPos;//Enterのときのボスの足元
	Vector3 m_front;//ボス→カメラの向き(水平)
	Vector3 m_side;//横
	float m_timer = 0.0f;//実フレーム
};
