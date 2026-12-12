#include "PlayerAfterImage.h"
#include "DxLib.h"
#include "Render/ModelShaderManager.h"
#include <cmath>

namespace
{
	constexpr float kLifeFrame = 24.0f;//残る長さ
	constexpr float kDensity = 0.6f;//濃さ
	constexpr float kFadePower = 1.3f;//消え方のカーブ
	const COLOR_F kColor = { 0.55f, 0.75f, 1.0f, 1.0f };//青白
	constexpr float kRimPower = 2.0f;//ふちの細さ
	constexpr float kRimRate = 1.6f;//ふちの強さ
	constexpr float kBaseRate = 0.3f;//中の明るさ
}

PlayerAfterImage::~PlayerAfterImage()
{
	for (auto& ghost : m_ghosts)
	{
		if (ghost.body != -1)MV1DeleteModel(ghost.body);
		if (ghost.sword != -1)MV1DeleteModel(ghost.sword);
	}
}

void PlayerAfterImage::Update()
{
	for (auto& ghost : m_ghosts)
	{
		if (!ghost.isActive)continue;
		ghost.age += 1.0f;
		if (ghost.age >= kLifeFrame)ghost.isActive = false;
	}
}

void PlayerAfterImage::Draw(int playerModel, int weaponModel, bool canSpawn)
{
	if (m_isRequested && canSpawn)
	{
		Spawn(playerModel, weaponModel);
	}
	m_isRequested = false;

	auto& shader = ModelShaderManager::GetInstance();
	for (auto& ghost : m_ghosts)
	{
		if (!ghost.isActive)continue;
		const float rate = 1.0f - ghost.age / kLifeFrame;
		COLOR_F color = kColor;
		color.a = kDensity * std::pow(rate, kFadePower);
		shader.DrawAfterImage(ghost.body, color, kRimPower, kRimRate, kBaseRate);
		if (ghost.sword != -1)
		{
			shader.DrawAfterImage(ghost.sword, color, kRimPower, kRimRate, kBaseRate);
		}
	}
}

void PlayerAfterImage::Clear()
{
	for (auto& ghost : m_ghosts)
	{
		ghost.isActive = false;
	}
	m_isRequested = false;
}

void PlayerAfterImage::Spawn(int playerModel, int weaponModel)
{
	if (playerModel < 0)return;
	//空きか一番古いもの
	Ghost* target = &m_ghosts[0];
	for (auto& ghost : m_ghosts)
	{
		if (!ghost.isActive)
		{
			target = &ghost;
			break;
		}
		if (ghost.age > target->age)target = &ghost;
	}

	if (target->body == -1)
	{
		target->body = MV1DuplicateModel(playerModel);
		SetupGhostModel(target->body);
	}
	//刀は持ち替え(必殺技の刀)があるので複製元が変わったら作り直す
	if (target->swordSrc != weaponModel)
	{
		if (target->sword != -1)MV1DeleteModel(target->sword);
		target->sword = -1;
		if (weaponModel >= 0)
		{
			target->sword = MV1DuplicateModel(weaponModel);
			SetupGhostModel(target->sword);
		}
		target->swordSrc = weaponModel;
	}

	CopyPose(playerModel, target->body);
	if (target->sword != -1)
	{
		MV1SetMatrix(target->sword, MV1GetMatrix(weaponModel));
	}
	target->age = 0.0f;
	target->isActive = true;
}

void PlayerAfterImage::SetupGhostModel(int handle)
{
	if (handle < 0)return;
	const int materialNum = MV1GetMaterialNum(handle);
	for (int i = 0; i < materialNum; ++i)
	{
		MV1SetMaterialDrawBlendMode(handle, i, DX_BLENDMODE_ADD);
		MV1SetMaterialDrawBlendParam(handle, i, 255);
	}
	MV1SetWriteZBuffer(handle, FALSE);
}

void PlayerAfterImage::CopyPose(int src, int dst)
{
	//全部のフレームのワールド行列を写して止める
	MV1SetMatrix(dst, MV1GetMatrix(src));
	const int frameNum = MV1GetFrameNum(src);
	for (int i = 0; i < frameNum; ++i)
	{
		MV1SetFrameUserLocalWorldMatrix(dst, i, MV1GetFrameLocalWorldMatrix(src, i));
	}
}
