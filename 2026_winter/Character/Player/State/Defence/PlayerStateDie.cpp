#include "PlayerStateDie.h"
#include "Character/Player/Player.h"
#include "Main/System.h"

namespace
{
	constexpr float kFallSeRate = 0.5f;//体が床に着くアニメの進み(仮)
}

PlayerStateDie::PlayerStateDie(std::weak_ptr<Player> player, CharacterBase::AttackData& data):
	PlayerState(player)
{
	//playerが既に破棄されていたら早期リターンする//trueで破棄されている
	if (m_owner.expired())return;
	auto pPlayer = m_owner.lock();
	if (!pPlayer) return;

	//被ダメのattackDataを更新する
	pPlayer->m_attackData = data;
}

PlayerStateDie::~PlayerStateDie()
{
}

void PlayerStateDie::Enter()
{
	auto player = m_owner.lock();
	if (!player) return;


	//アニメーションを流す
	player->m_anim.ChangeAnim(player->GetAnimName("Death"), false, 0.6f);
	//やられ判定を消す
	//CollisionManager::GetInstance().ReleaseCollider(player->GetHitCol());

}

void PlayerStateDie::Update()
{
	auto player = m_owner.lock();
	if (!player) return;

	//死亡アニメーションが終わったら、ゲームオーバーシーンに移行する
	if(player->m_anim.GetAnimEndFlag())
	{
		player->m_isDead = true;
		return;
	}

	if (!m_isFallSePlayed && player->m_anim.GetAnimRate() >= kFallSeRate)
	{
		System::GetInstance().GetSoundManager().PlaySE("Die");
		m_isFallSePlayed = true;
	}

	player->m_anim.Update();

}

void PlayerStateDie::Exit()
{
}

void PlayerStateDie::DebugDraw()
{
}
