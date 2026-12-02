#include "EnemyBazookaMissileCol.h"
#include "Stage/Stage.h"

EnemyBazookaMissileCol::EnemyBazookaMissileCol()
{
}

EnemyBazookaMissileCol::~EnemyBazookaMissileCol()
{
}

void EnemyBazookaMissileCol::OnCollision(Collider& other)
{
	//プレイヤーが撃った弾(奪ったRPG7)は、敵のやられ判定に触れたら爆発
	if (GetFaction() == Faction::Player)
	{
		const bool isEnemy = other.GetFaction() == Faction::Enemy || other.GetFaction() == Faction::Boss;
		if (isEnemy && other.GetRole() == ColRole::Hit)
		{
			m_isTouched = true;
			return;
		}
	}
	//敵が撃った弾は、プレイヤー(ジャスト回避の判定は除く)に触れたら爆発
	else if(other.GetFaction() == Faction::Player && other.GetRole() != ColRole::JustDodge)
	{
		m_isTouched = true;
		return;
	}

	if(other.GetFaction() == Faction::StaticObject)
	{
		m_isTouched = true;
		return;
	}

}

void EnemyBazookaMissileCol::ApplyPos()
{
	//位置はSetPosで入れるので何もしない
}

void EnemyBazookaMissileCol::SetPos(const Vector3& pos)
{
	m_rb.m_pos = pos;
	m_rb.m_vel = Vector3(0, 0, 0);
}

int EnemyBazookaMissileCol::GetStageHandle() const
{
	auto stage = m_stage.lock();
	if (!stage) return -1;
	return stage->GetStageModelHandle();
}
