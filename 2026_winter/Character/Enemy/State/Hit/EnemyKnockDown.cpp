#include "EnemyKnockDown.h"
#include "../../EnemyBase.h"
#include "Main/System.h"

namespace
{
	constexpr float kAnimSpeed = 0.5f;//アニメの速さ(CSVの再生速度に掛ける)
}

EnemyKnockDown::EnemyKnockDown(std::weak_ptr<EnemyBase> owner, bool isPlayAnim) :EnemyStateBase(owner),
	m_isPlayAnim(isPlayAnim)
{
}

EnemyKnockDown::~EnemyKnockDown()
{
}

void EnemyKnockDown::Enter()
{
	auto owner = m_owner.lock();
	if (!owner)return;
	owner->m_rb.m_vel = Vector3(0, 0, 0);
	if (!m_isPlayAnim)return;
	owner->m_anim.ChangeAnim(owner->GetAnimName("KnockDownStart"), false, kAnimSpeed * owner->GetAnimSpeed("KnockDownStart"));
}

void EnemyKnockDown::Update()
{
	auto owner = m_owner.lock();
	if (!owner)return;

	m_downTime += System::GetInstance().GetTimeScale() * owner->m_ownTimeScale;

	//倒れ終わったら、倒れたままのアニメ
	if (m_isPlayAnim && m_animPhase == AnimPhase::Start && owner->m_anim.GetAnimEndFlag())
	{
		m_animPhase = AnimPhase::Loop;
		owner->m_anim.ChangeAnim(owner->GetAnimName("KnockDownLoop"), true, kAnimSpeed * owner->GetAnimSpeed("KnockDownLoop"));
	}

	//一定時間ダウンしたら立ち直った後の行動へ(初期はIdle)
	if (m_downTime > owner->m_status.knockDownTime)
	{
		//アニメがあるなら、起き上がってから
		if (m_isPlayAnim && m_animPhase != AnimPhase::End)
		{
			m_animPhase = AnimPhase::End;
			owner->m_anim.ChangeAnim(owner->GetAnimName("KnockDownEnd"), false, kAnimSpeed * owner->GetAnimSpeed("KnockDownEnd"));
			return;
		}
		if (m_isPlayAnim && !owner->m_anim.GetAnimEndFlag())return;
		owner->ChangeState(owner->NextAfterRecover());
	}
}

void EnemyKnockDown::Exit()
{
}

void EnemyKnockDown::DebugDraw()
{
}
