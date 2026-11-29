#pragma once
#include "CameraStateBase.h"

//[GBSteal] 試作: 雑魚の武器を奪って投げる・撃つ間のカメラ(モックの C3 肩越しに見下ろす)
//空中のプレイヤーの後ろ上・左(武器を持つ側)から、地上の割った敵を見下ろす
class GuardBreakStealCamera :
	public CameraStateBase
{
public:
	GuardBreakStealCamera(std::weak_ptr<CameraManager> owner);
	virtual ~GuardBreakStealCamera();
	virtual void Enter(CameraData data)override;
	virtual void Update()override;
	virtual void Exit()override;

	void FixCameraPos() override;

	Type GetCameraType()const override { return Type::GuardBreakStealCamera; }
	virtual BlendSetting GetBlendSetting()const override;

private:
	void UpdateEnemyPos();

private:
	Vector3 m_enemyPos;//割った敵の足元//見失ったら最後の位置のまま
	bool m_hasEnemy = false;
};
