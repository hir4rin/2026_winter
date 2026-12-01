#pragma once
#include "StolenWeapon.h"

//Kingmechから切り落としたガトリング//投げ返して爆発させる
class KingmechGatlingWeapon : public StolenWeapon
{
public:
	//cutMat: 切れた瞬間のガトリングの行列(ボスが渡す)
	KingmechGatlingWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player, const MATRIX& cutMat);
	~KingmechGatlingWeapon() override;

	void Draw() override;
	const UseWeaponProfile& GetUseProfile() const override;
	void ReturnToOwner() override;//ボスは待ち続けないように、返さずに投げる

protected:
	void UpdateDetach() override;
	void UpdateToHand() override;
	void UpdateHeld() override;
	void OnUse() override;
	void UpdateUsed() override;

private:
	void AddSpin(float speed);
	Vector3 GetTargetPos()const;//投げる先(ボスの spine_03)

	MATRIX m_baseRot;//切れた瞬間の向き・大きさ(移動なし)
	float m_spinAngle = 0.0f;
	int m_bossTargetFrame = -1;
};
