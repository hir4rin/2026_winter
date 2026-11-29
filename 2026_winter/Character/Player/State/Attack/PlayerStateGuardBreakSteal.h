#pragma once
#include "Character/Player/PlayerState.h"

class EnemyBase;

//[GBSteal] 試作: ガードブレイクの切り上げで奪った武器を、空中で使う//全部自動//終わったら落下
//PlayerStateBossPartThrow(ボスのガトリングを投げ返す)と同じ流れ。剣=投げる、バズーカ=担いで撃つ
class PlayerStateGuardBreakSteal : public PlayerState
{
public:
	PlayerStateGuardBreakSteal(std::weak_ptr<Player> player);
	virtual ~PlayerStateGuardBreakSteal();
	void Enter() override;
	void Update() override;
	void Exit() override;
	void DebugDraw() override;
	bool IsInvincible()const override { return true; }//演出中は被弾しない

private:
	std::weak_ptr<EnemyBase> m_target;//武器を奪った敵
	bool m_isBazooka = false;
	bool m_isUsed = false;//投げた・撃った
	float m_useFrame = 0.0f;//投げる・撃つアニメのフレーム
	float m_t = 0.0f;
	int m_afterKill = -1;//血殺が始まってからの実フレーム
};
