#pragma once
#include "StolenWeapon.h"

//剣兵から奪った剣//投げて刺す
class SwordmanSwordWeapon : public StolenWeapon
{
public:
	SwordmanSwordWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player);
	~SwordmanSwordWeapon() override;

	void Draw() override;
	const UseWeaponProfile& GetUseProfile() const override;

protected:
	void OnUse() override;
	void UpdateUsed() override;

private:
	MATRIX CalcThrownMatrix()const;//投げて飛んでいる間の行列
private:
	Vector3 m_throwStart;//投げ始めの位置(左手)
	float m_spin = 0.0f;//投げた剣の回る角度

};