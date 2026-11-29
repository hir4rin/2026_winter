#pragma once
#include "StolenWeapon.h"

//Kingmechから切り落としたガトリング//投げ返して爆発させる
class KingmechGatlingWeapon : public StolenWeapon
{
public:
	KingmechGatlingWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player);
	~KingmechGatlingWeapon() override;

	void Draw() override;
	const UseWeaponProfile& GetUseProfile() const override;

protected:
	void OnUse() override;
	void UpdateUsed() override;
};