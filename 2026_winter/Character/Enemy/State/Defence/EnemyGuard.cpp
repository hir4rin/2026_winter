#include "EnemyGuard.h"
#include "Main/System.h"
#include "../../EnemyBase.h"
#include "Character/Player/Player.h"//ComboIndex
#include <format>



namespace
{
}

EnemyGuard::EnemyGuard(std::weak_ptr<EnemyBase> owner):
	EnemyStateBase(owner)
{
}

EnemyGuard::~EnemyGuard()
{
}

void EnemyGuard::Enter()
{
	auto owner = m_owner.lock();
	if (!owner)return;

	owner->m_anim.ChangeAnim(owner->GetAnimName("BlockLoop"), true, 0.5f * owner->GetAnimSpeed("BlockLoop"));
}

void EnemyGuard::Update()
{
	auto owner = m_owner.lock();
	if (!owner)return;

	//ガードのみの敵はその場でプレイヤーの方を向き続ける
	if (owner->m_aiType == EnemyBase::EnemyAiType::Guard)
	{
		owner->m_rb.m_vel = Vector3(0, owner->m_rb.m_vel.y, 0);
		owner->ToPlayerLook();
	}

	float timeScale = System::GetInstance().GetTimeScale();
	float& timer = owner->m_guardInfo.GuardTimer;

	timer += 1.0f * timeScale * owner->m_ownTimeScale;

	if (timer >= owner->m_status.guardTime)
	{
		owner->ChangeState(owner->NextAfterRecover());//ガードが時間切れで終わった
		return;
	}

	//ガード喰らい状態が終わったら、またアニメーションを元に戻す
	if (owner->m_anim.GetAnimEndFlag())
	{
		owner->m_anim.ChangeAnim(owner->GetAnimName("BlockLoop"), true, 0.5f * owner->GetAnimSpeed("BlockLoop")); 
	}
}

void EnemyGuard::Exit()
{
	auto owner = m_owner.lock();
	if (!owner)return;

	//ガード情報をリセット
	owner->m_guardInfo.GuardTimer = 0.0f;
	owner->m_guardInfo.GurardGauge = 0.0f;
}

void EnemyGuard::DebugDraw()
{
}

std::string EnemyGuard::GetDebugInfo() const
{
	auto owner = m_owner.lock();
	if (!owner)return {};
	//書式の文字列に日本語を入れると、Shift-JISの2バイト目が{や}と同じ値になることがあるので英字にしておく
	return std::format("gauge {:.0f}/{:.0f} {:.0f}/{:.0f}F",
		owner->m_guardInfo.GurardGauge, owner->m_status.parryGauge, owner->m_guardInfo.GuardTimer, owner->m_status.guardTime);
}

GuardHitResult EnemyGuard::OnGuardHit()
{
	//アニメーションを変更する処理//これが終わった後また戻さないといけない
	auto owner = m_owner.lock();
	if (!owner)return GuardHitResult::Blocked;

	const auto& data = owner->m_attackData;
	const bool isSkillLight = data.attackType == AttackType::SkillLightAttack;

	//溜め攻撃・スキル強の打ち上げ・スキル弱の各段の最後の一撃でガードブレイク
	const bool isBreak = data.attackType == AttackType::ChargeAttack ||
		data.comboIndex == ComboIndex::SkillAttack0 ||
		(isSkillLight && data.isLastHit);
	if (isBreak)
	{
		System::GetInstance().GetSoundManager().PlaySE("GuardParry");//割れる音//斬った音も一緒に鳴る
		owner->m_guardInfo.GurardGauge = 0.0f;//一旦ここ(毎回リセットしたくなったらExitでする
		owner->ChangeState(CreateGuardBreakState());
		return GuardHitResult::Blocked;
	}

	//スキル弱の途中の当たりはダメージだけ入れてガードのまま
	if (isSkillLight)
	{
		owner->PlayGuardSe(false);
		owner->m_anim.ChangeAnim(owner->GetAnimName("BlockHit"), true, 0.5f * owner->GetAnimSpeed("BlockHit"));
		return GuardHitResult::DamageOnly;
	}

	//スキル強・必殺技はガードを無視する
	if (data.attackType == AttackType::SkillHeavyAttack || data.attackType == AttackType::UltAttack)
	{
		return GuardHitResult::Damage;
	}


	//弱攻撃を喰らう->ゲージたまったらはじき
	owner->m_guardInfo.GurardGauge += owner->m_attackData.attackPower;

	//一旦固定値
	if (owner->m_guardInfo.GurardGauge >= owner->m_status.parryGauge)
	{
		owner->m_guardInfo.GurardGauge = 0.0f;//一旦ここ(毎回リセットしたくなったらExitでする
		owner->PlayGuardSe(true);
		owner->ChangeState(std::make_shared<EnemyParry>(owner));
		return GuardHitResult::Blocked;
	}

	owner->PlayGuardSe(false);
	owner->m_anim.ChangeAnim(owner->GetAnimName("BlockHit"), true, 0.5f * owner->GetAnimSpeed("BlockHit"));
	return GuardHitResult::Blocked;
}

std::shared_ptr<EnemyStateBase> EnemyGuard::CreateGuardBreakState()
{
	return std::make_shared<EnemyGuardBreak>(m_owner);
}
