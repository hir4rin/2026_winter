#include "ButcherHammer.h"
#include "DxLib.h"
#include "Main/System.h"
#include "Render/ModelShaderManager.h"

namespace
{
	constexpr const char* kHandFrameName = "DEF-hand.R";//ハンマーを持たせるボーンの名前(右手)

	//持つ位置//右手のボーンから見た値
	const VECTOR kGripCenter = VGet(8.0f, 15.0f, 0.0f);//ハンマーを回す中心
	const VECTOR kGripOffset = VGet(-14.0f, -1.0f, 22.0f);//柄を手のひらに合わせるずらし
	constexpr float kGripAngleY = -8.0f * DX_PI_F / 180.0f;//柄の傾き

	//握る指//待機などは指が開いているので、この形に固定する
	constexpr const char* kGripAnimName = "Combo_Attack_Wave_05_04";//指の形を借りるアニメ
	constexpr float kGripAnimFrame = 8.0f;//指の形を借りるフレーム
	constexpr float kFingerOpenAngle = -12.0f * DX_PI_F / 180.0f;//真ん中の関節を開く角度(柄の太さの分)
	constexpr const char* kFingerFrameNames[] =
	{
		"DEF-f_index.01.R", "DEF-f_index.02.R", "DEF-f_index.03.R",
		"DEF-f_middle.01.R", "DEF-f_middle.02.R", "DEF-f_middle.03.R",
		"DEF-f_ring.01.R", "DEF-f_ring.02.R", "DEF-f_ring.03.R",
		"DEF-thumb.01.R", "DEF-thumb.02.R", "DEF-thumb.03.R",
	};
	constexpr int kOpenFrameIndex[] = { 1, 4, 7 };//開く関節(真ん中)
}

ButcherHammer::ButcherHammer(int ownerModelHandle)
	: m_ownerModelHandle(ownerModelHandle)
{
	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::ButcherHammerModel));
	m_slotIndex = MV1SearchFrame(m_ownerModelHandle, kHandFrameName);

	m_gripMatrix = MMult(MMult(MGetTranslate(VScale(kGripCenter, -1.0f)), MGetRotY(kGripAngleY)), MGetTranslate(VAdd(kGripCenter, kGripOffset)));
	SetGripFinger();
}

ButcherHammer::~ButcherHammer()
{
	MV1DeleteModel(m_modelHandle);
}

void ButcherHammer::Update()
{
	if (m_ownerModelHandle < 0 || m_modelHandle < 0 || m_slotIndex < 0)return;

	MV1SetMatrix(m_modelHandle, MMult(m_gripMatrix, MV1GetFrameLocalWorldMatrix(m_ownerModelHandle, m_slotIndex)));
}

void ButcherHammer::Draw()
{
	if (m_modelHandle < 0)return;
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);//血殺中は本体と同じく黒く描く
}

void ButcherHammer::SetOpacity(float rate)
{
	MV1SetOpacityRate(m_modelHandle, rate);
}

void ButcherHammer::SetGripFinger()
{
	if (m_ownerModelHandle < 0 || m_slotIndex < 0)return;

	//持ち主のアニメを変えないように、複製したモデルで形を作る
	const int poseModel = MV1DuplicateModel(m_ownerModelHandle);
	if (poseModel < 0)return;
	const int attachIndex = MV1AttachAnim(poseModel, MV1GetAnimIndex(poseModel, kGripAnimName), -1, FALSE);
	MV1SetAttachAnimTime(poseModel, attachIndex, kGripAnimFrame);

	//指を開く
	const VECTOR axis = VNorm(VTransformSR(VGet(0.0f, 0.0f, 1.0f), MV1GetFrameLocalWorldMatrix(poseModel, m_slotIndex)));
	for (int index : kOpenFrameIndex)
	{
		const int frame = MV1SearchFrame(poseModel, kFingerFrameNames[index]);
		if (frame < 0)continue;
		const MATRIX world = MV1GetFrameLocalWorldMatrix(poseModel, frame);
		const MATRIX parent = MV1GetFrameLocalWorldMatrix(poseModel, MV1GetFrameParent(poseModel, frame));
		const VECTOR pos = VGet(world.m[3][0], world.m[3][1], world.m[3][2]);
		MATRIX rotated = MMult(MMult(world, MGetTranslate(VScale(pos, -1.0f))), MGetRotAxis(axis, kFingerOpenAngle));
		rotated = MMult(rotated, MGetTranslate(pos));
		MV1SetFrameUserLocalMatrix(poseModel, frame, MMult(rotated, MInverse(parent)));
	}

	//持ち主の指に写す//どのアニメでもこの形になる
	for (const char* name : kFingerFrameNames)
	{
		const int frame = MV1SearchFrame(poseModel, name);
		if (frame < 0)continue;
		const MATRIX world = MV1GetFrameLocalWorldMatrix(poseModel, frame);
		const MATRIX parent = MV1GetFrameLocalWorldMatrix(poseModel, MV1GetFrameParent(poseModel, frame));
		MV1SetFrameUserLocalMatrix(m_ownerModelHandle, frame, MMult(world, MInverse(parent)));
	}
	MV1DeleteModel(poseModel);
}
