#include "BazookaRPG7Weapon.h"

BazookaRPG7Weapon::BazookaRPG7Weapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player) :
	StolenWeapon(owner, player)
{
}

BazookaRPG7Weapon::~BazookaRPG7Weapon()
{
}

void BazookaRPG7Weapon::Draw()
{
}

const UseWeaponProfile& BazookaRPG7Weapon::GetUseProfile() const
{
	static const UseWeaponProfile profile = {};
	return profile;
}

void BazookaRPG7Weapon::OnUse()
{
}

void BazookaRPG7Weapon::UpdateUsed()
{
}