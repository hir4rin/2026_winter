#pragma once
#include <memory>
#include <vector>
#include <string>
#include "DxLib.h"
#include "Math/Vector3.h"
#include "Character/CharacterBase.h"

class Player;
class EnemyBase;
class EnemyManager;
class FixedAttackCol;

//[GBSteal] 試作: ガードブレイクで敵の武器を奪って血殺(ボスのガトリングを投げ返すのと同じ流れ)
//割る → チャンス中にY(PlayerStateGuardBreakAttack) → 切り上げが当たると武器が手から外れてプレイヤーの左手へ
//→ 切り上げの後に PlayerStateGuardBreakSteal: 剣は投げる・バズーカは撃つ → 当たったら血殺(ボスは今まで通り PlayerStateBossPartThrow)
//消すときは [GBSteal] で検索して、このファイルと PlayerStateGuardBreakSteal を消す
class GuardBreakSteal
{
public:
	enum class Kind { None, Sword, Bazooka };

	static GuardBreakSteal& GetInstance();

	void Init(std::weak_ptr<Player> player, std::weak_ptr<EnemyManager> enemyManager);
	void Terminate();
	void Update();//EnemyManager::Update の後
	void Draw();//エフェクトの後

	void OnUpperHit(std::shared_ptr<EnemyBase> enemy);//ガードブレイクの切り上げが当たった(EnemyBase::OnDamage から)

	//PlayerStateGuardBreakAttack / PlayerStateGuardBreakSteal から
	bool HasTarget()const { return m_phase == Phase::ToHand || m_phase == Phase::Held; }
	std::weak_ptr<EnemyBase> GetTarget()const { return m_owner; }
	Kind GetKind()const { return m_kind; }
	void ThrowSword();//剣を割った敵へ投げる
	void FireBazooka();//割った敵(とまわり)へ5発
	bool IsKessatsuStarted()const { return m_isKessatsu; }
	void Release();//消す

private:
	enum class Phase { None, ToHand, Held, Thrown, Done };
	struct Missile { Vector3 from; Vector3 ctrl; std::weak_ptr<EnemyBase> target; Vector3 to; float t; bool isHit; int effect; Vector3 pos; };
	struct HitCol { std::shared_ptr<FixedAttackCol> col; int life; };

	void UpdateWeapon();
	void UpdateMissiles();
	void HitEnemy(const std::shared_ptr<EnemyBase>& enemy);
	std::vector<std::shared_ptr<EnemyBase>> PickTargets()const;//割った敵＋近くの敵2体まで
	Vector3 GetChestPos(const std::shared_ptr<EnemyBase>& enemy)const;
	Vector3 GetHandPos()const;
	void SetEnemyWeaponHidden(const std::shared_ptr<EnemyBase>& enemy, bool isHidden);
	MATRIX CalcWeaponMatrix()const;
	MATRIX AxisMatrix(const VECTOR& localAxis, const VECTOR& localUp, const Vector3& pos, const Vector3& dir, const Vector3& up, float scale)const;
	void UpdateAuto();//環境変数 GBSTEAL_AUTO で自動で試す

public:
	static Vector3 Lerp3(const Vector3& a, const Vector3& b, float t);
	static float EaseOut(float t);
	static Vector3 SafeNorm(const Vector3& v, const Vector3& def);
	static Vector3 FramePos(int model, const char* name);
	static std::string GetEnv(const char* name);

private:
	std::weak_ptr<Player> m_player;
	std::weak_ptr<EnemyManager> m_enemyManager;
	std::weak_ptr<EnemyBase> m_owner;//武器を奪われた敵
	Kind m_kind = Kind::None;
	Phase m_phase = Phase::None;
	Vector3 m_start;//外れたときの位置(敵の手)
	Vector3 m_pos;//武器の握り
	Vector3 m_dir = Vector3(0, 1, 0);//刃・筒の向き
	float m_timer = 0.0f;
	int m_swordHandle = -1;//奪った剣(剣兵から切り出した Sword.mv1)
	int m_bazookaHandle = -1;//奪ったRPG7
	std::vector<Missile> m_missiles;
	std::vector<HitCol> m_hitCols;
	bool m_isKessatsu = false;
	int m_autoFrame = 0;
	std::weak_ptr<EnemyBase> m_autoTarget;
	std::string m_autoMode;//GBSTEAL_AUTO(sword / baz)
	std::string m_shotDir;//GBSTEAL_SHOT
};
