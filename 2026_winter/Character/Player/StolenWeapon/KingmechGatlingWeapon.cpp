#include "KingmechGatlingWeapon.h"

KingmechGatlingWeapon::KingmechGatlingWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player) :
	StolenWeapon(owner, player)
{
}

KingmechGatlingWeapon::~KingmechGatlingWeapon()
{
}

void KingmechGatlingWeapon::Draw()
{
}

const UseWeaponProfile& KingmechGatlingWeapon::GetUseProfile() const
{
	static const UseWeaponProfile profile = {};
	return profile;
}

void KingmechGatlingWeapon::OnUse()
{
}

void KingmechGatlingWeapon::UpdateUsed()
{
}