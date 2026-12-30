#include "EnemyAirFall.h"
#include "../../EnemyBase.h"
#include "Main/System.h"
#include "Main/Game.h"
#include "Sound/SoundManager.h"

namespace
{
	constexpr float kAnimBlendFrame = 15.0f;//落下のアニメへのブレンド
}

EnemyAirFall::EnemyAirFall(std::weak_ptr<EnemyBase> owner) :EnemyStateBase(owner)
{
}

EnemyAirFall::~EnemyAirFall()
{
}

void EnemyAirFall::Enter()
{
	auto owner = m_owner.lock();
	if (!owner)return;
	//落下のアニメ(無い敵は今のアニメのまま)
	if (owner->HasAnim("AirFall"))
	{
		owner->m_anim.ChangeAnimWithModelHandle(owner->m_modelHandle, owner->GetAnimName("AirFall"), true, owner->GetAnimSpeed("AirFall"), -1.0f, 0.0f, kAnimBlendFrame);
	}
	//静止状態から落ち始める
	m_gravity = 0.0f;
}

void EnemyAirFall::Update()
{
	auto owner = m_owner.lock();
	if (!owner)return;


	//水平方向は止めて、重力だけかける//累積から毎フレーム作り直す(タイムスケールで減衰しないように)
	m_gravity += -Game::kGravity * System::GetInstance().GetTimeScale() * owner->m_ownTimeScale;
	owner->m_rb.m_vel = Vector3(0, m_gravity, 0);

	//着地したら立ち直った後の行動へ(初期はIdle)
	if (owner->IsFloor())
	{
		System::GetInstance().GetSoundManager().PlaySE("Land");//着地の音

		//死亡予定ならDie
		if (owner->m_isDieOut)
		{
			owner->m_isDead = true;
			owner->ChangeState(std::make_shared<EnemyDie>(owner));
			return;
		}
		//巡回・見張りの配置で空中に出た敵は、着地で気づく(気づかないまま戦い出して暗殺できてしまうため)
		if (!owner->m_isPlayerFound)
		{
			owner->m_isPlayerFound = true;
			owner->ChangeState(owner->NextOnPlayerFound());
			return;
		}
		owner->ChangeState(owner->NextAfterRecover());
	}
}

void EnemyAirFall::Exit()
{
}

void EnemyAirFall::DebugDraw()
{
}
