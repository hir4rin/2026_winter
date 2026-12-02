#pragma once
#include "Character/Player/PlayerState.h"
#include "Character/Player/StolenWeapon/StolenWeapon.h"
#include "Camera/CameraState/CameraStateBase.h"


//奪った武器を空中で使う(投げる・撃つ)//数字は UseWeaponProfile から読む//終わったら落下
class PlayerStateWeaponUse : public PlayerState
{
public:
	PlayerStateWeaponUse(std::weak_ptr<Player> player);
	virtual ~PlayerStateWeaponUse();
	void Enter() override;
	void Update() override;
	void Exit() override;
	void DebugDraw() override;
	bool IsInvincible()const override { return true; }//演出中は被弾しない

private:
	std::weak_ptr<StolenWeapon> m_weapon;//持ち主はプレイヤー
	UseWeaponProfile m_profile;//Enter で武器から写す
	bool m_isUsed = false;//Use() を呼んだか
	int m_afterKill = -1;//血殺が始まってからの実フレーム(-1は始まっていない)
	int m_realFrame = 0;//入ってからの実フレーム(当たらなかったとき用)
	CameraStateBase::Type m_cameraType = CameraStateBase::Type::None;
};
