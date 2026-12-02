#pragma once
#include "StolenWeapon.h"
#include <vector>

class EnemyBazookaMissile;

//バズーカ兵から奪ったRPG7//肩に担いで撃つ
class BazookaRPG7Weapon : public StolenWeapon
{
public:
	//detachMat: 奪われた瞬間の敵のRPG7の行列
	BazookaRPG7Weapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player, const MATRIX& detachMat);
	~BazookaRPG7Weapon() override;

	void Draw() override;
	const UseWeaponProfile& GetUseProfile() const override;

protected:
	void UpdateDetach() override;
	void UpdateToHand() override;
	void OnUse() override;
	void UpdateUsed() override;

private:
	MATRIX CalcHeldMatrix()const;//左肩に担いだ形
	std::vector<std::shared_ptr<EnemyBase>> PickTargets()const;//[0]=奪った敵、その後にまわりの敵(近い順)

	MATRIX m_detachRot;//外れた瞬間の向き・大きさ(移動なし)
	std::vector<std::shared_ptr<EnemyBazookaMissile>> m_missiles;//撃った弾
};
