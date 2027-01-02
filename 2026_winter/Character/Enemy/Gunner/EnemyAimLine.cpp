#include "EnemyAimLine.h"
#include "Render/SoftLine3D.h"
#include "DxLib.h"

namespace
{
	const unsigned int kAimColor = GetColor(255, 30, 20);
	const unsigned int kCoreColor = GetColor(255, 190, 170);//固定した後の芯

	//狙っている間・撃っている間
	constexpr float kAimWidth = 5.0f;
	constexpr float kAimAlpha = 120.0f;
	//固定した後
	constexpr float kLockWidth = 10.0f;
	constexpr float kLockAlpha = 230.0f;
	constexpr float kCoreWidth = 3.0f;
}

void EnemyAimLine::Show(const Vector3& start, const Vector3& end, bool isLocked)
{
	m_start = start;
	m_end = end;
	m_isLocked = isLocked;
	m_isVisible = true;
}

void EnemyAimLine::Draw() const
{
	if (!m_isVisible)return;

	if (m_isLocked)
	{
		SoftLine3D::Draw(m_start, m_end, kLockWidth, kAimColor, kLockAlpha, kLockAlpha);
		SoftLine3D::Draw(m_start, m_end, kCoreWidth, kCoreColor, kLockAlpha, kLockAlpha);
	}
	else
	{
		SoftLine3D::Draw(m_start, m_end, kAimWidth, kAimColor, kAimAlpha, kAimAlpha);
	}
}
