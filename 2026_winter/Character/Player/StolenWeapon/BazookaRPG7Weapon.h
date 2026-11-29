#pragma once
#include "StolenWeapon.h"

//バズーカ兵から奪ったRPG7//肩に担いで撃つ
class BazookaRPG7Weapon : public StolenWeapon
{
public:
	BazookaRPG7Weapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player);
	~BazookaRPG7Weapon() override;

	void Draw() override;
	const UseWeaponProfile& GetUseProfile() const override;

protected:
	void OnUse() override;
	void UpdateUsed() override;
};