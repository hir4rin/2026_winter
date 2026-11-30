#include "StolenWeapon.h"
#include <algorithm>
#include "Main/System.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Player/Player.h"

namespace
{
	const char* kHandFrameName = "hand_l";//持たせる手(右手は刀)

	constexpr float kJumpSpeed = 25.0f;//跳ね上がる速さ
	constexpr float kGravity = 1.2f;//重力
	constexpr float kDetachFrame = 20.0f;//跳ね上がってから手へ寄せ始めるまで
	constexpr float kToHandFrame = 25.0f;//手へ寄せる長さ
}

StolenWeapon::StolenWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player):
	m_owner(owner),m_player(player)
{
	//速度を指定
	m_vel.y = kJumpSpeed;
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
	case Phase::Detach: UpdateDetach();
		break;
	case Phase::ToHand: UpdateToHand(); 
		break;
	case Phase::Held: 
		m_pos = GetHandPos();
		UpdateHeld(); 
		break;
	case Phase::Used:   UpdateUsed(); 
		break;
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
		owner->OnStolenWeaponReturned();
	}
}

void StolenWeapon::UpdateToHand()
{
	const float timeScale = System::GetInstance().GetTimeScale();

	//跳ね上がりの続き
	m_vel.y -= kGravity * timeScale;
	m_detachPos += m_vel * timeScale;

	//手へ寄せる
	float t = std::clamp(m_frame / kToHandFrame, 0.0f, 1.0f);
	t = t * t * (3.0f - 2.0f * t);
	m_pos = Vector3::Lerp(m_detachPos, GetHandPos(), t);
	if (t >= 1.0f)
	{
		ChangePhase(Phase::Held);
	}
}

void StolenWeapon::UpdateDetach()
{
	const float timeScale = System::GetInstance().GetTimeScale();

	//跳ね上がり
	m_vel.y -= kGravity * timeScale;
	m_pos += m_vel * timeScale;

	if (m_frame >= kDetachFrame)
	{
		m_detachPos = m_pos;
		ChangePhase(Phase::ToHand);
	}
}
Vector3 StolenWeapon::GetHandPos()const
{
	//プレイヤーがいなければ今の位置のまま
	auto player = m_player.lock();
	if (!player)return m_pos;

	//左手の骨の位置
	int model = player->GetModelHandle();
	int handFrame = MV1SearchFrame(model, kHandFrameName);
	return Vector3(MV1GetFramePosition(model, handFrame));
}

void StolenWeapon::ChangePhase(Phase next)
{
	m_phase = next;
	m_frame = 0.0f;
}
