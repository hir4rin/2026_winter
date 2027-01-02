#include "EnemyBulletCol.h"
#include "Stage/Stage.h"

EnemyBulletCol::EnemyBulletCol(std::weak_ptr<CharacterBase> owner, const CharacterBase::AttackData& data)
	: AttackCol(owner, data)
{
}

EnemyBulletCol::~EnemyBulletCol()
{
}

void EnemyBulletCol::OnCollision(Collider& other)
{
	AttackCol::OnCollision(other);
	//ジャスト回避の判定では消さない
	if (other.GetFaction() == Faction::Player && other.GetRole() == ColRole::Hit)
	{
		m_isHit = true;
	}
}

void EnemyBulletCol::ApplyPos()
{
	//位置はSetPosで入れるので何もしない
}

void EnemyBulletCol::SetPos(const Vector3& pos)
{
	m_rb.m_pos = pos;
	m_rb.m_vel = Vector3(0, 0, 0);
}

bool EnemyBulletCol::IsHitStage(const Vector3& start, const Vector3& end) const
{
	auto stage = m_stage.lock();
	if (!stage)return false;
	return stage->CollCheckCameraLine(start, end).HitFlag != 0;
}
