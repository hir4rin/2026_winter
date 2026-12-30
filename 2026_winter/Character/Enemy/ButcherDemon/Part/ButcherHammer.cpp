#include "ButcherHammer.h"
#include "DxLib.h"
#include "Main/System.h"
#include "Render/ModelShaderManager.h"

namespace
{
	constexpr const char* kHandFrameName = "DEF-hand.R";//ハンマーを持たせるボーンの名前(右手)
}

ButcherHammer::ButcherHammer(int ownerModelHandle)
	: m_ownerModelHandle(ownerModelHandle)
{
	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::ButcherHammerModel));
	m_slotIndex = MV1SearchFrame(m_ownerModelHandle, kHandFrameName);
}

ButcherHammer::~ButcherHammer()
{
	MV1DeleteModel(m_modelHandle);
}

void ButcherHammer::Update()
{
	if (m_ownerModelHandle < 0 || m_modelHandle < 0 || m_slotIndex < 0)return;

	//ハンマーのモデルは右手のボーンを原点にして作ってあるので、ずらしや回転はいらない
	MV1SetMatrix(m_modelHandle, MV1GetFrameLocalWorldMatrix(m_ownerModelHandle, m_slotIndex));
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
