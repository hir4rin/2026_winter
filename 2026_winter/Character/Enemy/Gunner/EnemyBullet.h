#pragma once
#include "Math/Vector3.h"
#include <memory>

class CharacterBase;
class EnemyBulletCol;

//銃兵の弾//決めた向きへまっすぐ飛び、プレイヤーか壁に当たるか、射程を過ぎたら消える
class EnemyBullet
{
public:
	EnemyBullet(std::weak_ptr<CharacterBase> owner, const Vector3& startPos, const Vector3& dir, float attackPower);
	~EnemyBullet();

	void Init();
	void Update();
	void Draw()const;
	bool IsFinished()const { return m_isFinished; }

private:
	std::weak_ptr<CharacterBase> m_owner;//撃った敵
	std::shared_ptr<EnemyBulletCol> m_col;//攻撃判定//CollisionManagerはweak_ptrで持つのでここで持つ
	Vector3 m_startPos;//銃口
	Vector3 m_pos;
	Vector3 m_dir;//飛ぶ向き//途中で変わらない
	float m_attackPower = 0.0f;
	float m_distance = 0.0f;//飛んだ距離
	float m_timer = 0.0f;//撃ってからのフレーム
	bool m_isFinished = false;
};
