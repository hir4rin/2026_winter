#pragma once
#include "Collision/AttackCol.h"

//銃の弾の攻撃判定//ダメージの処理は AttackCol のまま
class EnemyBulletCol :
	public AttackCol
{
public:
	EnemyBulletCol(std::weak_ptr<CharacterBase> owner, const CharacterBase::AttackData& data);
	virtual ~EnemyBulletCol();

	void OnCollision(Collider& other) override;
	void ApplyPos() override;//AttackCol は持ち主の前に動くので、何もしないように変える

	void SetPos(const Vector3& pos);//弾の位置に合わせる
	bool IsHit()const { return m_isHit; }//プレイヤーに当たったか
	bool IsHitStage(const Vector3& start, const Vector3& end)const;//動いた線の上に壁か扉があるか

private:
	bool m_isHit = false;
};
