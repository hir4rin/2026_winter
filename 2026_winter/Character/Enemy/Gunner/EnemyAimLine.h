#pragma once
#include "Math/Vector3.h"

//銃兵の照準線//向きが固定されたら太く明るくして、避ける合図にする
class EnemyAimLine
{
public:
	EnemyAimLine() = default;
	~EnemyAimLine() = default;

	void Show(const Vector3& start, const Vector3& end, bool isLocked);//出す間は毎フレーム呼ぶ//isLocked: 固定してから撃つまで
	void Hide() { m_isVisible = false; }
	void Draw()const;

private:
	Vector3 m_start;//銃口
	Vector3 m_end;//線の先
	bool m_isVisible = false;
	bool m_isLocked = false;//向きが固定されたか
};
