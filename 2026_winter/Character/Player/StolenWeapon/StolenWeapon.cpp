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
void StolenWeapon::UpdateSpin(float speed)
{
	m_spinAngle += speed * System::GetInstance().GetTimeScale();
}

MATRIX StolenWeapon::CalcSpinMatrix(const MATRIX& baseRot, const VECTOR& axis, const VECTOR& center) const
{
	MATRIX mat = MGetTranslate(VScale(center, -1.0f));
	mat = MMult(mat, MGetRotAxis(axis, m_spinAngle));
	mat = MMult(mat, MGetTranslate(center));
	mat = MMult(mat, baseRot);
	return MMult(mat, MGetTranslate(m_pos.ToDxLibVector()));
}

Vector3 StolenWeapon::GetHandPos()const
{
	return GetPlayerFramePos(kHandFrameName);
}

Vector3 StolenWeapon::GetPlayerFramePos(const char* name) const
{
	//プレイヤーがいなければ今の位置のまま
	auto player = m_player.lock();
	if (!player)return m_pos;

	int model = player->GetModelHandle();
	int frame = MV1SearchFrame(model, name);
	if (frame < 0)return m_pos;
	return Vector3(MV1GetFramePosition(model, frame));
}

MATRIX StolenWeapon::AxisMatrix(const VECTOR& localAxis, const VECTOR& localUp, const Vector3& pos, const Vector3& dir, const Vector3& up, float scale) const
{
	//モデルの3軸
	const VECTOR la = VNorm(localAxis);
	const VECTOR lc = VNorm(VCross(la, localUp));
	const VECTOR lb = VCross(lc, la);

	//ワールドの3軸//up が dir と同じ向きなら X を使う
	const Vector3 wa = SafeNorm(dir, Vector3(0, 0, 1));
	const Vector3 wcSub = SafeNorm(wa.Cross(Vector3(1, 0, 0)), Vector3(0, 0, 1));
	const Vector3 wc = SafeNorm(wa.Cross(up), wcSub);
	const Vector3 wb = wc.Cross(wa);

	MATRIX localMat = MGetIdent();
	MATRIX worldMat = MGetIdent();
	const VECTOR lr[3] = { la, lb, lc };
	const Vector3 wr[3] = { wa, wb, wc };
	for (int i = 0; i < 3; ++i)
	{
		//モデルの軸は転置で入れる
		localMat.m[0][i] = lr[i].x;
		localMat.m[1][i] = lr[i].y;
		localMat.m[2][i] = lr[i].z;
		worldMat.m[i][0] = wr[i].x;
		worldMat.m[i][1] = wr[i].y;
		worldMat.m[i][2] = wr[i].z;
	}
	MATRIX ans = MMult(MMult(MGetScale(VGet(scale, scale, scale)), localMat), worldMat);
	ans.m[3][0] = pos.x;
	ans.m[3][1] = pos.y;
	ans.m[3][2] = pos.z;
	return ans;
}

Vector3 StolenWeapon::SafeNorm(const Vector3& v, const Vector3& def) const
{
	if (v.Magnitude() > 0.0001f)
	{
		return v.Normalize();
	}
	return def;
}

void StolenWeapon::ChangePhase(Phase next)
{
	m_phase = next;
	m_frame = 0.0f;
}
