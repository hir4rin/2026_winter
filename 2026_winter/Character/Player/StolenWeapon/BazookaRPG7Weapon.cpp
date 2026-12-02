#include "BazookaRPG7Weapon.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Enemy/Bazooka/EnemyBazookaMissile.h"
#include "Character/Enemy/EnemyManager.h"
#include "Character/Player/Player.h"
#include "Main/System.h"
#include "Render/ModelShaderManager.h"
#include <algorithm>

namespace
{
	//担ぐ形(tools/PlayerAnim の bazshot と同じ)//RPG7は +Z が前、原点は引き金
	const VECTOR kForward = VGet(0.0f, 0.0f, 1.0f);
	const VECTOR kUp = VGet(0.0f, 1.0f, 0.0f);
	constexpr float kShoulderLift = 9.0f;//肩・手から上へ
	const VECTOR kMuzzleLocal = VGet(0.0f, 9.0f, 70.0f);//発射口(RPG7のモデルの空間)

	//跳ね上がり・手へ寄る間に回す
	constexpr float kDetachSpinSpeed = 0.3f;
	const VECTOR kDetachSpinAxis = VGet(1.0f, 0.0f, 0.0f);//縦に回す(モデルの空間)
	const VECTOR kRPG7Center = VGet(0.0f, 1.1f, -13.6f);//回す中心(RPG7.x の頂点の範囲の真ん中)

	//撃つ
	constexpr int kMissileNum = 2;//最低の数//狙う敵が多ければ1体1発ずつ増える
	const Vector3 kChestOffset = Vector3(0.0f, 100.0f, 0.0f);//ねらう高さ
	constexpr float kSpreadX = 40.0f;//1発ごとにずらす幅
	constexpr float kSpreadZ = 25.0f;
	constexpr float kNeighborRange = 1500.0f;//まわりの敵を狙う距離(奪った敵から)
	constexpr int kNeighborNum = 2;//まわりの敵を何体まで狙うか
	constexpr float kShowAfterFire = 40.0f;//撃ってから肩のRPG7を消すまで(アニメの終わりまで)

	//撃つモーション(Air_BazookaFire 40F。4Fで担ぎ始め、14Fで撃つ)
	constexpr float kFireAnimSpeed = 0.6f;
	constexpr float kFireStartFrame = 4.0f;
	constexpr float kFireFrame = 14.0f;
	constexpr float kFireEndFrame = 38.0f;
	constexpr float kFireBlendFrame = 6.0f;
}

BazookaRPG7Weapon::BazookaRPG7Weapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player, const MATRIX& detachMat) :
	StolenWeapon(owner, player)
{
	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemyBazookaWeaponModel));

	//外れた瞬間の位置から始める//向き・大きさは移動を抜いて覚える
	m_pos = Vector3(detachMat.m[3][0], detachMat.m[3][1], detachMat.m[3][2]);
	m_detachRot = detachMat;
	m_detachRot.m[3][0] = 0.0f;
	m_detachRot.m[3][1] = 0.0f;
	m_detachRot.m[3][2] = 0.0f;
}

BazookaRPG7Weapon::~BazookaRPG7Weapon()
{
}

void BazookaRPG7Weapon::Draw()
{
	if (m_modelHandle < 0)return;
	if (m_phase == Phase::Finished)return;

	if (m_phase == Phase::Held)
	{
		MV1SetMatrix(m_modelHandle, CalcHeldMatrix());
	}
	else if (m_phase == Phase::Used)
	{
		//撃った後も、アニメが終わるまでは担いだまま//弾はエフェクトなので描かない
		if (m_frame >= kShowAfterFire)return;
		MV1SetMatrix(m_modelHandle, CalcHeldMatrix());
	}
	else
	{
		//Detach / ToHand は外れた瞬間の向きで、真ん中を中心に回す
		MV1SetMatrix(m_modelHandle, CalcSpinMatrix(m_detachRot, kDetachSpinAxis, kRPG7Center));
	}
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);
}

const UseWeaponProfile& BazookaRPG7Weapon::GetUseProfile() const
{
	static const UseWeaponProfile profile = []
		{
			UseWeaponProfile p;
			p.animName = "AirBazookaFire";
			p.blendFrame = kFireBlendFrame;
			p.animSpeed = kFireAnimSpeed;
			p.startFrame = kFireStartFrame;
			p.useFrame = kFireFrame;
			p.endFrame = kFireEndFrame;
			p.camera = CameraManager::CameraStateName::GuardBreakCamera;
			return p;
		}();
	return profile;
}

void BazookaRPG7Weapon::UpdateDetach()
{
	StolenWeapon::UpdateDetach();
	UpdateSpin(kDetachSpinSpeed);
}

void BazookaRPG7Weapon::UpdateToHand()
{
	StolenWeapon::UpdateToHand();
	UpdateSpin(kDetachSpinSpeed);
}

void BazookaRPG7Weapon::OnUse()
{
	auto owner = m_owner.lock();
	if (!owner)return;

	const Vector3 muzzle(VTransform(kMuzzleLocal, CalcHeldMatrix()));
	const std::vector<std::shared_ptr<EnemyBase>> targets = PickTargets();

	//1体に1発ずつ、余った分は奪った敵へ
	const int targetNum = static_cast<int>(targets.size());
	const int missileNum = (std::max)(kMissileNum, targetNum);
	for (int i = 0; i < missileNum; ++i)
	{
		const int index = (i < targetNum) ? i : 0;
		const Vector3 chest = targets[index]->GetRigidBody().GetPos() + kChestOffset;

		//少しずつずらして、一斉に撃った感じにする
		const float sideRate = static_cast<float>(i % 3 - 1);
		const float depthRate = (i % 2 == 0) ? -1.0f : 1.0f;
		const Vector3 target = chest + Vector3(sideRate * kSpreadX, 0.0f, depthRate * kSpreadZ);
		auto missile = std::make_shared<EnemyBazookaMissile>(m_player, muzzle, target, Collider::Faction::Player);
		missile->Init();
		m_missiles.push_back(missile);
	}
}

void BazookaRPG7Weapon::UpdateUsed()
{
	for (auto& missile : m_missiles)
	{
		missile->Update();
	}
	std::erase_if(m_missiles, [](const std::shared_ptr<EnemyBazookaMissile>& missile)
		{
			return missile->IsFinished();
		});

	//全部爆発し終わって、肩のRPG7も消えたら終わり
	if (m_missiles.empty() && m_frame >= kShowAfterFire)
	{
		ChangePhase(Phase::Finished);
	}
}

std::vector<std::shared_ptr<EnemyBase>> BazookaRPG7Weapon::PickTargets() const
{
	std::vector<std::shared_ptr<EnemyBase>> targets;
	auto owner = m_owner.lock();
	if (!owner)return targets;
	targets.push_back(owner);

	auto enemyManager = m_enemyManager.lock();
	if (!enemyManager)return targets;

	//奪った敵から近い順
	std::vector<std::pair<float, std::shared_ptr<EnemyBase>>> nearList;
	for (const auto& enemy : enemyManager->GetEnemies())
	{
		if (!enemy || enemy == owner)continue;
		if (enemy->GetIsLifeZero() || enemy->GetIsExecuted() || enemy->IsBoss())continue;
		const float distance = (enemy->GetRigidBody().GetPos() - owner->GetRigidBody().GetPos()).Magnitude();
		if (distance < kNeighborRange)nearList.push_back({ distance, enemy });
	}
	std::sort(nearList.begin(), nearList.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
	for (int i = 0; i < static_cast<int>(nearList.size()) && i < kNeighborNum; ++i)
	{
		targets.push_back(nearList[i].second);
	}
	return targets;
}

MATRIX BazookaRPG7Weapon::CalcHeldMatrix() const
{
	//肩の上から手の上へ向ける
	const Vector3 up = SafeNorm(GetPlayerFramePos("neck_01") - GetPlayerFramePos("spine_03"), Vector3(0, 1, 0));
	const Vector3 grip = GetHandPos();
	const Vector3 back = GetPlayerFramePos("upperarm_l") + up * kShoulderLift;
	const Vector3 dir = SafeNorm((grip + up * kShoulderLift) - back, Vector3(0, 0, 1));
	return AxisMatrix(kForward, kUp, grip, dir, up, 1.0f);
}
