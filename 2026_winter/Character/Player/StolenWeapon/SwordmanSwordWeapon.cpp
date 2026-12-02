#include "SwordmanSwordWeapon.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Player/Player.h"
#include "Main/System.h"
#include "Render/ModelShaderManager.h"

namespace
{
	const Vector3 kChestOffset = Vector3(0.0f, 100.0f, 0.0f);//敵の胸の高さ
	constexpr float kThrowTime = 9.0f;//届くまで(試作と同じ)
	constexpr float kSpinSpeed = 1.1f;//1Fに回す角度(ラジアン)
	constexpr float kDetachSpinSpeed = 0.4f;//跳ね上がり・手へ寄る間
	const VECTOR kDetachSpinAxis = VGet(1.0f, 0.0f, 0.0f);//縦に回す(モデルの空間)

	const VECTOR kSwordCenter = VGet(-6.104f, -0.666f, -30.365f);//剣の真ん中(回す中心)
	const VECTOR kBladeDir = VGet(0.0f, 0.0f, -1.0f);//モデルの刃の向き
	constexpr float kSwordScale = 1.0f;

	//左手に持つ形
	const char* kElbowFrameName = "lowerarm_l";
	constexpr float kHeldRaise = 0.6f;//前腕の向きより上へ

	//投げのモーション(空中弱攻撃5)
	constexpr float kThrowAnimSpeed = 0.5f;//ボスは0.3//雑魚は落ちるのが早いので速めに
	constexpr float kThrowFrame = 17.2f;
	constexpr float kThrowEndFrame = 22.0f;
	constexpr int kAfterKillFrame = 45;//血殺から落ちるまで(試作と同じ)
}

SwordmanSwordWeapon::SwordmanSwordWeapon(std::weak_ptr<EnemyBase> owner, std::weak_ptr<Player> player, const MATRIX& detachMat) :
	StolenWeapon(owner, player)
{
	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemySwordModel));

	//外れた瞬間の位置から始める//向きは移動を抜いて覚える
	m_pos = Vector3(detachMat.m[3][0], detachMat.m[3][1], detachMat.m[3][2]);
	m_detachRot = detachMat;
	m_detachRot.m[3][0] = 0.0f;
	m_detachRot.m[3][1] = 0.0f;
	m_detachRot.m[3][2] = 0.0f;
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
	else if (m_phase == Phase::Held)
	{
		MV1SetMatrix(m_modelHandle, CalcHeldMatrix());
	}
	else
	{
		//Detach / ToHand は外れた瞬間の向きで、剣の真ん中を中心に回す
		MV1SetMatrix(m_modelHandle, CalcSpinMatrix(m_detachRot, kDetachSpinAxis, kSwordCenter));
	}
	//敵が持っているときと同じ描き方(血殺中は黒)
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);
}

const UseWeaponProfile& SwordmanSwordWeapon::GetUseProfile() const
{
	static const UseWeaponProfile profile = []
		{
			UseWeaponProfile p;
			p.comboIndex = ComboIndex::AirAttack5;
			p.animSpeed = kThrowAnimSpeed;
			p.startFrame = 0.0f;
			p.useFrame = kThrowFrame;
			p.endFrame = kThrowEndFrame;
			p.afterKillFrame = kAfterKillFrame;
			p.camera = CameraManager::CameraStateName::GuardBreakCamera;
			return p;
		}();
	return profile;
}

void SwordmanSwordWeapon::UpdateDetach()
{
	StolenWeapon::UpdateDetach();
	UpdateSpin(kDetachSpinSpeed);
}

void SwordmanSwordWeapon::UpdateToHand()
{
	StolenWeapon::UpdateToHand();
	UpdateSpin(kDetachSpinSpeed);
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
		owner->OnStolenWeaponHit();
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

MATRIX SwordmanSwordWeapon::CalcHeldMatrix() const
{
	//左手: 前腕の向きに刃を伸ばす
	const Vector3 hand = GetHandPos();
	const Vector3 elbow = GetPlayerFramePos(kElbowFrameName);
	const Vector3 fore = SafeNorm(hand - elbow, Vector3(0, 0, 1));
	const Vector3 dir = SafeNorm(fore + Vector3(0, kHeldRaise, 0), fore);

	//真上・真下を向いたとき用
	Vector3 up = Vector3(0, 1, 0);
	if (fabsf(dir.y) >= 0.9f)
	{
		up = Vector3(1, 0, 0);
	}
	return AxisMatrix(kBladeDir, VGet(0, 1, 0), hand, dir, up, kSwordScale);
}
