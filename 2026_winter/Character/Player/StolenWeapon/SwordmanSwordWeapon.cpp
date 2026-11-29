#include "SwordmanSwordWeapon.h"
#include "Character/Enemy/EnemyBase.h"

namespace
{
	const Vector3 kChestOffset = Vector3(0.0f, 100.0f, 0.0f);//敵の胸の高さ
	constexpr float kThrowTime = 9.0f;//届くまで(試作と同じ)
	constexpr float kSpinSpeed = 1.1f;//1Fに回す角度(ラジアン)

	const VECTOR kSwordCenter = VGet(-6.104f, -0.666f, -30.365f);//剣の真ん中(回す中心)
	const VECTOR kBladeDir = VGet(0.0f, 0.0f, -1.0f);//モデルの刃の向き
}

SwordmanSwordWeapon::SwordmanSwordWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player) :
	StolenWeapon(owner, player)
{
}

SwordmanSwordWeapon::~SwordmanSwordWeapon()
{
}

void SwordmanSwordWeapon::Draw()
{
	if (m_modelHandle < 0)return;
	if (m_phase == Phase::Finished)return;//終わったら描かない

	if (m_phase == Phase::Used)
	{
		MV1SetMatrix(m_modelHandle, CalcThrownMatrix());
	}
	else
	{
		//TODO: Detach / ToHand / Held の行列(手に持つ形)
		return;
	}
	MV1DrawModel(m_modelHandle);
}

const UseWeaponProfile& SwordmanSwordWeapon::GetUseProfile() const
{
	static const UseWeaponProfile profile = {};
	return profile;
}

void SwordmanSwordWeapon::OnUse()
{
	//投げ始めは今いる所(Held の間は左手)
	m_throwStart = m_pos;
}

void SwordmanSwordWeapon::UpdateUsed()
{
	auto owner = m_owner.lock();
	//敵がいない・もう死んでいる->当てる相手がいないので、終わる
	
	//死んでいたら終わらせる
	if (!owner || owner->GetIsLifeZero())
	{
		ChangePhase(Phase::Finished);
		return;
	}
	//行先は毎フレーム
	const Vector3 to = owner->GetRigidBody().GetPos() + kChestOffset;

	//割合
	const float rate = (std::min)(m_frame / kThrowTime, 1.0f);

	m_pos = Vector3::EaseLerp(m_throwStart, to, rate, EasingMode::EaseIn, 2.0f);

	//回す
	m_spin = m_frame * kSpinSpeed;

	if (rate >= 1.0f)
	{
		ChangePhase(Phase::Finished);
		//owner->OnStolenWeaponHit();
	}
}

MATRIX SwordmanSwordWeapon::CalcThrownMatrix() const
{
	//投げる向き
	Vector3 forward = Vector3(0, 0, 1);
	if (auto owner = m_owner.lock())
	{
		const Vector3 to = owner->GetRigidBody().GetPos() + kChestOffset;
		const Vector3 diff = to - m_throwStart;
		//初期化したもの
		if (diff.Magnitude() > 0.001f)forward = diff.Normalize();

	}

	//回す軸//投げる向きの水平方向
	Vector3 side = forward.Cross(Vector3(0, 1, 0));

	//真上、真下に投げた時用
	if (side.Magnitude() < 0.001f)side = Vector3(1, 0, 0);

	//初期化
	side = side.Normalize();

	MATRIX ans = MGetTranslate(VScale(kSwordCenter, -1.0f));

	//刃を投げる向きへ
	ans = MMult(ans, MGetRotVec2(kBladeDir, forward.ToDxLibVector()));

	//水平方向で回す
	ans = MMult(ans, MGetRotAxis(side.ToDxLibVector(),m_spin));

	ans = MMult(ans, MGetTranslate(m_pos.ToDxLibVector()));



	return ans;
}
