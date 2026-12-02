#include "PlayerStateWeaponUse.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/EnemyBase.h"
#include "Camera/CameraManager.h"
#include "Camera/CameraState/CameraStateBase.h"
#include "Main/System.h"
#include "Battle/BattleManager.h"

namespace
{
	constexpr int kTimeout = 150;//当たらなかったとき(実フレーム)
}

PlayerStateWeaponUse::PlayerStateWeaponUse(std::weak_ptr<Player> player) :
	PlayerState(player)
{
	//TODO: player->m_stolenWeapon を m_weapon に覚える
	//playerが既に破棄されていたら早期リターンする
	if (m_owner.expired())return;

	
}

PlayerStateWeaponUse::~PlayerStateWeaponUse()
{
}

void PlayerStateWeaponUse::Enter()
{
	auto player = m_owner.lock();
	if (!player) return;
	if (player->HasStolenWeapon())
	{
		m_weapon = player->m_stolenWeapon;
	}
	//武器がなかったらFallへ
	else
	{
		player->ChangeState(std::make_shared<PlayerStateFall>(player));
		return;
	}

	//TODO: 武器が無ければ Fall へ
	//TODO: m_profile = 武器->GetUseProfile()
	m_profile = m_weapon.lock()->GetUseProfile();
	//TODO: アニメ(m_profile.animName / animSpeed / startFrame)
	
	//comboIndex があれば ComboChain の行のアニメ(CSV で替えたら一緒に替わる)
	//無ければアニメCSVの key(RPG7 の AirBazookaFire など)
	std::string animName;
	float blendFrame = m_profile.blendFrame;
	if (m_profile.comboIndex < 0)
	{
		animName = player->GetAnimName(m_profile.animName);
	}
	else
	{
		const ComboNode& node = player->m_comboChain[m_profile.comboIndex];
		animName = node.animName;
		blendFrame = node.blendFrame;
	}
	player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, animName, false, m_profile.animSpeed, m_profile.endFrame, m_profile.startFrame, blendFrame);

	//TODO: RootMotionCancel::Down
	player->m_anim.SetRootMotionEnable(RootMotionCancel::Down);
	//TODO: カメラを m_profile.camera へ
	if (auto cameraManager = player->m_cameraManager.lock())
	{
		cameraManager->ChangeStateFromScene(m_profile.camera);

		//カメラタイプを保存
		if (auto camera = cameraManager->GetActiveCamera())
		{
			m_cameraType = camera->GetCameraType();
		}
	}
}

void PlayerStateWeaponUse::Update()
{
	auto player = m_owner.lock();
	if (!player) return;

	//TODO: 速度0
	player->m_rb.m_vel = Vector3(0.0f, 0.0f, 0.0f);
	//TODO: 敵の方を向く
	auto weapon = m_weapon.lock();
	auto enemy = weapon ? weapon->GetOwner() : nullptr;
	if (enemy)
	{
		Vector3 toEnemy = enemy->GetRigidBody().GetPos() - player->m_rb.m_pos;
		toEnemy.y = 0.0f;
		if (toEnemy.Magnitude() > 0.0f) player->m_targetVec = toEnemy.Normalize();
	}

	//TODO: m_profile.useFrame を越えたら 武器->Use()(1回だけ)
	if (!m_isUsed && player->m_anim.GetNowAnimFrame() >= m_profile.useFrame)
	{
		if (weapon) weapon->Use();
		m_isUsed = true;
	}
	//TODO: m_profile.endFrame を越えたら Fall
	++m_realFrame;
	bool isEnd = player->m_anim.GetNowAnimFrame() >= m_profile.endFrame;
	if (m_profile.afterKillFrame >= 0)
	{
		//血殺が始まったら、終わるまで演出のカメラのまま待つ
		if (m_isUsed && m_afterKill < 0 && System::GetInstance().GetBattleMgr()->GetIsUltimating()) m_afterKill = 0;
		if (m_afterKill >= 0)
		{
			++m_afterKill;
			isEnd = m_afterKill >= m_profile.afterKillFrame;
		}
		else
		{
			//まだ飛んでいる間は待つ
			isEnd = isEnd && (!weapon || weapon->IsFinished());
		}
		if (m_realFrame >= kTimeout) isEnd = true;
	}
	if (isEnd)
	{
		player->ChangeState(std::make_shared<PlayerStateFall>(player));
		return;
	}
	 
	//TODO: m_anim.Update()
	player->m_anim.Update();

}

void PlayerStateWeaponUse::Exit()
{
	//TODO: まだ使っていなければ 返す or 投げる
	//TODO: 今のカメラが m_profile.camera なら PlayerCaemra へ
		//使う前に終わったら敵に返す
	if (!m_isUsed)
	{
		if (auto weapon = m_weapon.lock()) weapon->ReturnToOwner();
	}

	//自分のカメラなら戻す(別の演出に変わっていたら触らない)
	auto player = m_owner.lock();
	if (!player) return;

	auto cameraManager = player->m_cameraManager.lock();
	if (!cameraManager) return;
	auto camera = cameraManager->GetActiveCamera();
	if (camera && camera->GetCameraType() == m_cameraType)
	{
		cameraManager->ChangeStateFromScene(CameraManager::CameraStateName::PlayerCaemra);
	}
}

void PlayerStateWeaponUse::DebugDraw()
{
}
