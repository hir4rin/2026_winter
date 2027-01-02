#include "EnemyBullet.h"
#include "EnemyBulletCol.h"
#include "Character/CharacterBase.h"
#include "Collision/SphereShape.h"
#include "Render/SoftLine3D.h"
#include "Main/System.h"
#include "DxLib.h"
#include <algorithm>

namespace
{
	constexpr float kSpeed = 60.0f;//1Fで進む距離
	constexpr float kMaxDistance = 2000.0f;//ここまで飛んだら消える
	constexpr float kColRadius = 12.0f;

	//弾の光の筋
	constexpr float kTrailLength = 140.0f;
	constexpr float kTrailWidth = 14.0f;
	constexpr float kCoreWidth = 5.0f;
	const unsigned int kTrailColor = GetColor(255, 110, 30);
	const unsigned int kCoreColor = GetColor(255, 240, 200);

	//撃った瞬間の銃口の光
	constexpr float kFlashFrame = 3.0f;
	constexpr float kFlashLength = 80.0f;
	constexpr float kFlashWidth = 26.0f;
}

EnemyBullet::EnemyBullet(std::weak_ptr<CharacterBase> owner, const Vector3& startPos, const Vector3& dir, float attackPower)
	: m_owner(owner), m_startPos(startPos), m_pos(startPos), m_dir(dir), m_attackPower(attackPower)
{
}

EnemyBullet::~EnemyBullet()
{
}

void EnemyBullet::Init()
{
	const CharacterBase::AttackData data = {
		.attackPower = m_attackPower,
		.brokenRate = 0.0f,
		.knockBackPower = Vector3(0.0f, 0.0f, 0.0f),
		.knockBackFrame = 0.0f,
		.hitStopTime = 0.0f,
		.kAttackColOffset = 0.0f,
		.isKirimomi = false
	};
	m_col = std::make_shared<EnemyBulletCol>(m_owner, data);
	m_col->ColInit({
		.pos = m_pos,
		.offset = Vector3(0, 0, 0),
		.shape = std::make_unique<SphereShape>(kColRadius),
		.tag = { Collider::Faction::Enemy, Collider::ColRole::Attack },
		.isActive = true,
		.isTrigger = true
		});
	m_col->SetPos(m_pos);
}

void EnemyBullet::Update()
{
	//前のフレームで当たっていたら消える
	if (m_col->IsHit())
	{
		m_isFinished = true;
		return;
	}

	const float timeScale = System::GetInstance().GetTimeScale();
	m_timer += timeScale;

	const Vector3 prevPos = m_pos;
	m_pos += m_dir * (kSpeed * timeScale);
	m_distance += kSpeed * timeScale;

	//速いので、点ではなく動いた線で壁を調べる
	if (m_col->IsHitStage(prevPos, m_pos))
	{
		System::GetInstance().GetSoundManager().PlaySE("GunHitWall");
		m_isFinished = true;
		return;
	}
	if (m_distance >= kMaxDistance)
	{
		m_isFinished = true;
		return;
	}
	m_col->SetPos(m_pos);
}

void EnemyBullet::Draw() const
{
	if (m_isFinished)return;

	//銃口より後ろには伸ばさない
	const float length = (std::min)(kTrailLength, m_distance);
	const Vector3 tail = m_pos - m_dir * length;
	SoftLine3D::Draw(tail, m_pos, kTrailWidth, kTrailColor, 0.0f, 255.0f);
	SoftLine3D::Draw(tail, m_pos, kCoreWidth, kCoreColor, 0.0f, 255.0f);

	if (m_timer <= kFlashFrame)
	{
		SoftLine3D::Draw(m_startPos, m_startPos + m_dir * kFlashLength, kFlashWidth, kTrailColor, 255.0f, 0.0f);
	}
}
