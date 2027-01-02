#pragma once
#include "PlayerStateAttackBase.h"
class EnemyBase;

//ダッシュ攻撃//ダッシュ中のXと、ジャスト回避後の反撃で使う
class PlayerStateDashAttack : public PlayerStateAttackBase
{
public:
	//isCounter: ジャスト回避後の反撃か//counterTarget: 回避した攻撃の持ち主
	PlayerStateDashAttack(std::weak_ptr<Player> player, bool isCounter = false, std::weak_ptr<EnemyBase> counterTarget = {});
	virtual ~PlayerStateDashAttack();
	void Enter() override;
	void Update() override;
	void Exit() override;
	void DebugDraw() override;

	bool IsInvincible()const override { return m_isInvincible; }

private:
	void AttackMoveMent() override;//敵の手前まで飛ぶ//敵がいなければ正面へ
	void DecideTarget();//狙う敵と向きを決める
	bool CanReach(const std::shared_ptr<EnemyBase>& enemy, float range)const;//距離が届いて、間に壁がないか
	void StartSlow();
	void EndSlow();
	void UpdateSlashEffect();//刀の軌跡
	void UpdateAfterImage();//反撃で飛んでいる間の残像
	bool CheckCancel();//後隙のキャンセル//遷移したらtrue

private:
	std::weak_ptr<EnemyBase> m_target;//飛んでいく敵//いなければ正面へ進む
	bool m_isCounter = false;
	bool m_isInvincible = false;
	bool m_isSlow = false;//スローをかけているか
	float m_afterImageTimer = 0.0f;
};
