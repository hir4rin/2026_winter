#include "EnemyGunnerWeapon.h"
#include "DxLib.h"
#include "Character/Enemy/Gunner/EnemyGunner.h"
#include "Main/System.h"
#include "Render/ModelShaderManager.h"
#include <algorithm>

namespace
{
	constexpr const char* kHandFrameName = "mixamorig:RightHand";//武器を持たせるボーンの名前(右手)
	constexpr int kDefaultSlotIndex = 47;//ボーンが見つからなかった時のフレーム番号

	//銃の手元での位置・向き・大きさ//Rifle Idleで銃口が左手の方を向くように合わせた
	constexpr float kWeaponOffsetX = 7.15f;//武器のX軸方向のオフセット
	constexpr float kWeaponOffsetY = 8.54f;//武器のY軸方向のオフセット
	constexpr float kWeaponOffsetZ = -2.64f;//武器のZ軸方向のオフセット
	constexpr float kWeaponRotXDeg = -146.4f;//武器のX軸回転(度)
	constexpr float kWeaponRotYDeg = -65.7f;//武器のY軸回転(度)
	constexpr float kWeaponRotZDeg = 42.1f;//武器のZ軸回転(度)
	constexpr float kWeaponScale = 1.0f;//武器モデルのスケール

	const Vector3 kMuzzleOffset = Vector3(-0.1f, -0.3f, 54.4f);//銃口の位置//銃のモデルの原点(引き金)から//+Zが前
	constexpr float kAimRateSpeed = 0.1f;//狙う向きに合わせる速さ//1Fで変わる割合

	constexpr float kDegToRad = DX_PI_F / 180.0f;
}

EnemyGunnerWeapon::EnemyGunnerWeapon(std::weak_ptr<EnemyGunner> owner)
	: m_owner(owner)
	, m_offsetX(kWeaponOffsetX)
	, m_offsetY(kWeaponOffsetY)
	, m_offsetZ(kWeaponOffsetZ)
	, m_rotXDeg(kWeaponRotXDeg)
	, m_rotYDeg(kWeaponRotYDeg)
	, m_rotZDeg(kWeaponRotZDeg)
	, m_scale(kWeaponScale)
{
	auto gunner = m_owner.lock();
	if (!gunner)return;

	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemyGunnerWeaponModel));

	//右手のボーンを名前で探す//見つからなければ固定の番号を使う
	m_slotIndex = MV1SearchFrame(gunner->m_modelHandle, kHandFrameName);
	if (m_slotIndex < 0)m_slotIndex = kDefaultSlotIndex;
}

EnemyGunnerWeapon::~EnemyGunnerWeapon()
{
	MV1DeleteModel(m_modelHandle);
}

void EnemyGunnerWeapon::Update()
{
	auto gunner = m_owner.lock();
	if (!gunner || m_modelHandle < 0)return;

	//右手のボーンのローカル→ワールド行列を取得
	MATRIX mat = MV1GetFrameLocalWorldMatrix(gunner->m_modelHandle, m_slotIndex);

	//手元での向き(回転の合成)
	MATRIX rotmat = MGetRotX(m_rotXDeg * kDegToRad);
	rotmat = MMult(rotmat, MGetRotY(m_rotYDeg * kDegToRad));
	rotmat = MMult(rotmat, MGetRotZ(m_rotZDeg * kDegToRad));

	//手元からのずらし
	MATRIX transmat = MGetTranslate(VGet(m_offsetX, m_offsetY, m_offsetZ));
	rotmat = MMult(rotmat, transmat);

	//スケール→回転・移動→ボーンの行列の順に掛ける
	MATRIX scale = MGetScale(VGet(m_scale, m_scale, m_scale));
	mat = MMult(MMult(scale, rotmat), mat);

	//構えるアニメは銃口が少し上を向くので、狙う向きへ回す
	const float rateSpeed = kAimRateSpeed * System::GetInstance().GetTimeScale();
	if (m_isAiming) m_aimRate = (std::min)(m_aimRate + rateSpeed, 1.0f);
	else m_aimRate = (std::max)(m_aimRate - rateSpeed, 0.0f);
	if (m_aimRate > 0.0f)
	{
		const Vector3 pos(mat.m[3][0], mat.m[3][1], mat.m[3][2]);
		const Vector3 front = Vector3(mat.m[2][0], mat.m[2][1], mat.m[2][2]).Normalize();
		const Vector3 dir = Vector3::Lerp(front, m_aimDir, m_aimRate).Normalize();
		//手元を中心に回す
		mat = MMult(mat, MGetTranslate((pos * -1.0f).ToDxLibVector()));
		mat = MMult(mat, MGetRotVec2(front.ToDxLibVector(), dir.ToDxLibVector()));
		mat = MMult(mat, MGetTranslate(pos.ToDxLibVector()));
	}

	//モデルにマトリクスをセット
	MV1SetMatrix(m_modelHandle, mat);
}

void EnemyGunnerWeapon::Draw()
{
	if (m_modelHandle < 0)return;
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);//血殺中は本体と同じく黒く描く
}

Vector3 EnemyGunnerWeapon::GetMuzzlePos() const
{
	if (m_modelHandle < 0)return Vector3();
	return Vector3::FromDxLibVector(VTransform(kMuzzleOffset.ToDxLibVector(), MV1GetMatrix(m_modelHandle)));
}

void EnemyGunnerWeapon::SetAim(bool isAiming, const Vector3& dir)
{
	m_isAiming = isAiming;
	if (isAiming) m_aimDir = dir;//やめたときは、戻る間も前の向きを使う
}

void EnemyGunnerWeapon::SetOpacity(float rate)
{
	MV1SetOpacityRate(m_modelHandle, rate);
}
