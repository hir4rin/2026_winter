#pragma once
#include "CameraStateBase.h"

//奪った武器を使う間のカメラ//肩越しに敵を見下ろす
class GuardBreakCamera :
	public CameraStateBase
{
public:
	GuardBreakCamera(std::weak_ptr<CameraManager> owner);
	virtual ~GuardBreakCamera();
	virtual void Enter(CameraData data)override;
	virtual void Update()override;
	virtual void Exit()override;

	void FixCameraPos() override;

	Type GetCameraType()const override { return Type::GuardBreakCamera; }
	virtual BlendSetting GetBlendSetting()const override;

private:
	void UpdateEnemyPos();

private:
	Vector3 m_enemyPos;//敵の足元
	bool m_hasEnemy = false;
};
