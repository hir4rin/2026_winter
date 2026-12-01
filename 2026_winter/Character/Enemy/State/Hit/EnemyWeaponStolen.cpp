#include "EnemyWeaponStolen.h"
#include "Character/Enemy/EnemyBase.h"
#include "Main/System.h"

namespace
{
	const std::string kLoopAnim = "KnockDownLoop";//ガードブレイクのダウンの続き
	constexpr float kLoopAnimSpeed = 0.5f;
	constexpr float kMaxFrame = 300.0f;//武器が戻ってこなくてもこれで立ち直る(保険)
}

EnemyWeaponStolen::EnemyWeaponStolen(std::weak_ptr<EnemyBase> owner) :
	EnemyStateBase(owner)
{
}

EnemyWeaponStolen::~EnemyWeaponStolen()
{
}

void EnemyWeaponStolen::Enter()
{
	auto owner = m_owner.lock();
	if (!owner)return;
	owner->m_anim.ChangeAnim(owner->GetAnimName(kLoopAnim), true, kLoopAnimSpeed * owner->GetAnimSpeed(kLoopAnim));
}

void EnemyWeaponStolen::Update()
{
	auto owner = m_owner.lock();
	if (!owner)return;
	m_frame += System::GetInstance().GetTimeScale() * owner->m_ownTimeScale;

	//その場で止まる
	owner->m_rb.m_vel.x = 0.0f;
	owner->m_rb.m_vel.z = 0.0f;

	if (m_frame >= kMaxFrame)
	{
		owner->ChangeState(owner->NextAfterRecover());
	}
}

void EnemyWeaponStolen::Exit()
{
}
