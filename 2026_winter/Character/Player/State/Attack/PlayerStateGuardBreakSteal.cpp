//[GBSteal] 試作: 奪った武器を空中で使う
#include "PlayerStateGuardBreakSteal.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/EnemyBase.h"
#include "Battle/GuardBreakSteal.h"
#include "Camera/CameraManager.h"
#include "Camera/CameraState/CameraStateBase.h"
#include "Camera/CameraState/GuardBreakStealCamera.h"
#include "Main/System.h"

namespace
{
	//剣: ボスのガトリングを投げ返すのと同じ(空中弱攻撃5のモーション)
	constexpr int kThrowComboIndex = ComboIndex::AirAttack5;
	constexpr float kThrowAnimSpeed = 0.5f;//ボスは0.3。雑魚は落ちるのが早いので速めに
	constexpr float kThrowFrame = 17.2f;
	//バズーカ: Air_BazookaFire(4Fで担ぎ始め、14Fで撃つ)
	constexpr float kBazStartFrame = 4.0f;
	constexpr float kBazAnimSpeed = 0.6f;
	constexpr float kBazFireFrame = 14.0f;
	constexpr int kAfterKillFrame = 45;//血殺から落ちるまで(実フレーム)
	constexpr float kTimeout = 150.0f;//当たらなかったとき
}

PlayerStateGuardBreakSteal::PlayerStateGuardBreakSteal(std::weak_ptr<Player> player) :
	PlayerState(player)
{
	m_target = GuardBreakSteal::GetInstance().GetTarget();
}

PlayerStateGuardBreakSteal::~PlayerStateGuardBreakSteal()
{
}

void PlayerStateGuardBreakSteal::Enter()
{
	auto player = m_owner.lock();
	if (!player) return;
	m_isBazooka = GuardBreakSteal::GetInstance().GetKind() == GuardBreakSteal::Kind::Bazooka;
	if (m_isBazooka)
	{
		player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, player->GetAnimName("AirBazookaFire"), false, kBazAnimSpeed, -1.0f, kBazStartFrame, 6.0f);
		m_useFrame = kBazFireFrame;
	}
	else
	{
		const ComboNode& node = player->m_comboChain[kThrowComboIndex];
		player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, node.animName, false, kThrowAnimSpeed, node.endFrame, 0.0f, node.blendFrame);
		m_useFrame = kThrowFrame;
	}
	player->m_anim.SetRootMotionEnable(RootMotionCancel::Down);//空中で止まったまま
	if (auto cameraManager = player->m_cameraManager.lock())
	{
		cameraManager->ChangeState(std::make_shared<GuardBreakStealCamera>(player->m_cameraManager));//雑魚用のカメラ(モックの C3)
	}
}

void PlayerStateGuardBreakSteal::Update()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto& steal = GuardBreakSteal::GetInstance();
	m_t += System::GetInstance().GetTimeScale();

	//空中で止まる
	player->m_rb.m_vel = Vector3(0, 0, 0);

	//奪った敵の方を向く
	if (auto target = m_target.lock())
	{
		Vector3 to = target->GetRigidBody().GetPos() - player->m_rb.m_pos;
		to.y = 0.0f;
		if (to.Magnitude() > 0.0f) player->m_targetVec = to.Normalize();
	}

	//投げる・撃つ
	if (!m_isUsed && player->m_anim.GetNowAnimFrame() >= m_useFrame)
	{
		m_isUsed = true;
		if (m_isBazooka) steal.FireBazooka();
		else steal.ThrowSword();
	}

	//当たって血殺が始まったら少し見せて落ちる
	if (steal.IsKessatsuStarted() && m_afterKill < 0) m_afterKill = 0;
	if (m_afterKill >= 0) ++m_afterKill;
	if (m_afterKill >= kAfterKillFrame || m_t >= kTimeout)
	{
		player->ChangeState(std::make_shared<PlayerStateFall>(m_owner));
		return;
	}
	player->m_anim.Update();
}

void PlayerStateGuardBreakSteal::Exit()
{
	GuardBreakSteal::GetInstance().Release();
	auto player = m_owner.lock();
	if (!player) return;
	auto cameraManager = player->m_cameraManager.lock();
	if (!cameraManager) return;
	//血殺のカメラなど、別の演出カメラに変わっていたら触らない
	auto camera = cameraManager->GetActiveCamera();
	if (camera && camera->GetCameraType() == CameraStateBase::Type::GuardBreakStealCamera)
	{
		cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::PlayerCaemra);
	}
}

void PlayerStateGuardBreakSteal::DebugDraw()
{
	auto player = m_owner.lock();
	if (!player) return;
	DrawFormatString(10, 10, GetColor(255, 255, 255), "PlayerState:GuardBreakSteal %.0f/%.0f %s kill=%d",
		player->m_anim.GetNowAnimFrame(), m_useFrame, m_isUsed ? "Used" : "Hold", m_afterKill);
}
