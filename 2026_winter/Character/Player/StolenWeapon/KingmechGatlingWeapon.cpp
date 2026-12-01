#include "KingmechGatlingWeapon.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Player/Player.h"
#include "Main/System.h"
#include "Render/ModelShaderManager.h"
#include "Render/EffectManager.h"

namespace
{
	const char* kBossTargetFrameName = "spine_03";//投げる先
	const VECTOR kSpinAxis = VGet(0.0f, 1.0f, 0.0f);//回す軸(モデルの空間)

	constexpr float kCutSpinSpeed = 0.25f;//跳ね上がり・手へ寄る間
	constexpr float kHoldSpinSpeed = 0.5f;//手で回す
	constexpr float kThrowSpinSpeed = 0.7f;//飛んでいる間

	constexpr float kThrowSpeed = 60.0f;
	constexpr float kExplodeDistance = 225.0f;//ボスとこの距離まで近づいたら爆発
	constexpr float kThrowMaxFrame = 90.0f;//届かなくてもこれで爆発
	constexpr float kExplodeEffectScale = 20.0f;//1/20で作っている

	//投げのモーション(空中弱攻撃5)
	constexpr float kThrowAnimSpeed = 0.3f;
	constexpr float kThrowFrame = 17.2f;
	constexpr float kThrowEndFrame = 22.0f;
}

KingmechGatlingWeapon::KingmechGatlingWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player, const MATRIX& cutMat) :
	StolenWeapon(owner, player)
{
	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::KingmechGatlingModel));

	//切れた瞬間の位置から始める//向き・大きさは移動を抜いて覚える
	m_pos = Vector3(cutMat.m[3][0], cutMat.m[3][1], cutMat.m[3][2]);
	m_baseRot = cutMat;
	m_baseRot.m[3][0] = m_baseRot.m[3][1] = m_baseRot.m[3][2] = 0.0f;

	if (auto boss = m_owner.lock())
	{
		m_bossTargetFrame = MV1SearchFrame(boss->GetModelHandle(), kBossTargetFrameName);
	}
}

KingmechGatlingWeapon::~KingmechGatlingWeapon()
{
}

void KingmechGatlingWeapon::Draw()
{
	if (m_modelHandle < 0)return;
	if (m_phase == Phase::Finished)return;

	//回転 → 切れた瞬間の向き → 位置
	MATRIX mat = MMult(MGetRotAxis(kSpinAxis, m_spinAngle), m_baseRot);
	mat = MMult(mat, MGetTranslate(m_pos.ToDxLibVector()));
	MV1SetMatrix(m_modelHandle, mat);
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);
}

const UseWeaponProfile& KingmechGatlingWeapon::GetUseProfile() const
{
	static const UseWeaponProfile profile = []
		{
			UseWeaponProfile p;
			p.comboIndex = ComboIndex::AirAttack5;
			p.animSpeed = kThrowAnimSpeed;
			p.startFrame = 0.0f;
			p.useFrame = kThrowFrame;
			p.endFrame = kThrowEndFrame;
			p.camera = CameraManager::CameraStateName::BossPartThrowCamera;
			return p;
		}();
	return profile;
}

void KingmechGatlingWeapon::ReturnToOwner()
{
	//Use() は Detach では受け付けないので、手に持ったことにして投げる
	if (m_phase == Phase::Detach)ChangePhase(Phase::Held);
	Use();
}

void KingmechGatlingWeapon::UpdateDetach()
{
	StolenWeapon::UpdateDetach();
	AddSpin(kCutSpinSpeed);
}

void KingmechGatlingWeapon::UpdateToHand()
{
	StolenWeapon::UpdateToHand();
	AddSpin(kCutSpinSpeed);
}

void KingmechGatlingWeapon::UpdateHeld()
{
	AddSpin(kHoldSpinSpeed);
}

void KingmechGatlingWeapon::OnUse()
{
	//ここでは何もしなくてよい
}

void KingmechGatlingWeapon::UpdateUsed()
{
	auto owner = m_owner.lock();
	if (!owner)
	{
		ChangePhase(Phase::Finished);
		return;
	}
	AddSpin(kThrowSpinSpeed);

	//ボスへまっすぐ(動いても追いかける)
	const Vector3 toTarget = GetTargetPos() - m_pos;
	if (toTarget.Magnitude() <= kExplodeDistance || m_frame >= kThrowMaxFrame)
	{
		EffectManager::GetInstance().Play(AsyncData::KingmechGatlingExplodeEffect, m_pos, 0.0f, kExplodeEffectScale);
		ChangePhase(Phase::Finished);
		owner->OnStolenWeaponHit();
		return;
	}
	m_pos += toTarget.Normalize() * (kThrowSpeed * System::GetInstance().GetTimeScale());
}

void KingmechGatlingWeapon::AddSpin(float speed)
{
	m_spinAngle += speed * System::GetInstance().GetTimeScale();
}

Vector3 KingmechGatlingWeapon::GetTargetPos()const
{
	auto boss = m_owner.lock();
	if (!boss)return m_pos;
	return Vector3(MV1GetFramePosition(boss->GetModelHandle(), m_bossTargetFrame));
}
