#include "StolenWeapon.h"
#include "Main/System.h"

StolenWeapon::StolenWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player):
	m_owner(owner),m_player(player)
{
}

StolenWeapon::~StolenWeapon()
{
	//派生で複製したモデルを消す
	if (m_modelHandle >= 0) MV1DeleteModel(m_modelHandle);
}


void StolenWeapon::Update()
{
	m_frame += System::GetInstance().GetTimeScale();
	switch (m_phase)
	{
	case Phase::ToHand: UpdateToHand(); break;
	case Phase::Held:   UpdateHeld();   break;
	case Phase::Used:   UpdateUsed();   break;
	default: break;
	}
}


void StolenWeapon::Use()
{
	if (m_phase != Phase::Held && m_phase != Phase::ToHand)return;

	//武器を投げる、打つ
	OnUse();
	ChangePhase(Phase::Used);
}

void StolenWeapon::ReturnToOwner()
{
	//まだ使っていないときだけ返せる
	if (m_phase != Phase::Detach && m_phase != Phase::ToHand && m_phase != Phase::Held)return;

	ChangePhase(Phase::Finished);//先に終わりにする

	//敵がまだいれば知らせる(いなければ何もしない)
	if (auto owner = m_owner.lock())
	{
	//	owner->OnStolenWeaponReturned();
	}
}

void StolenWeapon::UpdateToHand()
{
}

void StolenWeapon::ChangePhase(Phase next)
{
	m_phase = next;
	m_frame = 0.0f;
}
