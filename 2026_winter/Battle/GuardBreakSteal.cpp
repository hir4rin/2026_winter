//[GBSteal] 試作: ガードブレイクで敵の武器を奪って血殺
#include "GuardBreakSteal.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Enemy/EnemyManager.h"
#include "Character/Enemy/Swordman/EnemySwordman.h"
#include "Character/Enemy/Bazooka/EnemyBazooka.h"
#include "Character/Enemy/State/Defence/EnemyGuardBreak.h"
#include "Character/Player/State/Attack/PlayerStateGuardBreakSteal.h"
#include "Collision/FixedAttackCol.h"
#include "Collision/SphereShape.h"
#include "Render/EffectManager.h"
#include "Render/ModelShaderManager.h"
#include "EffekseerForDXLib.h"
#include "Main/System.h"
#include "Battle/BattleManager.h"
#include "Sound/SoundManager.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <typeinfo>
#include <algorithm>

namespace
{
	constexpr float kChestHeight = 100.0f;//敵の胸の高さ
	constexpr float kToHandTime = 16.0f;//外れてから左手に来るまで
	constexpr float kToHandRise = 120.0f;//手に来るまでに跳ね上がる高さ
	constexpr float kSpinSpeed = 0.45f;//回る速さ
	const char* kSwordModelPath = "data/Enemy/Part/Swordman/Sword.mv1";
	const VECTOR kSwordTipLocal = VGet(0.0f, 0.0f, -1.0f);//刃の向き(原点は握り)
	const VECTOR kSwordCenter = VGet(-6.104f, -0.666f, -30.365f);//回すときの中心
	constexpr float kSwordScale = 1.0f;
	constexpr float kThrowTime = 9.0f;//投げた剣が届くまで
	constexpr float kMissileFlyTime = 16.0f;//ミサイルが届くまで
	constexpr int kMissileNum = 5;
	constexpr float kEffectScale = 20.0f;//エフェクトは1/20で作っている
	constexpr float kExplodeScale = 9.0f;//爆発の大きさ
	constexpr float kNeighborRange = 1500.0f;//巻き込む敵の距離
	constexpr float kKillPower = 99999.0f;
	constexpr float kHitRadius = 80.0f;
	//雑魚用の血殺(モックの K2)
	constexpr int kKessatsuFrame = 40;//赤い画面・黒い敵の長さ(スロー中も1Fに1ずつ減る)
	constexpr int kKessatsuSlowFrame = 30;//スローの長さ(実フレーム)
	constexpr float kKessatsuTimeScale = 0.3f;
}

Vector3 GuardBreakSteal::Lerp3(const Vector3& a, const Vector3& b, float t) { return a + (b - a) * t; }
float GuardBreakSteal::EaseOut(float t) { t = (std::clamp)(t, 0.0f, 1.0f); return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t); }
Vector3 GuardBreakSteal::SafeNorm(const Vector3& v, const Vector3& def) { return (v.Magnitude() > 0.0001f) ? v.Normalize() : def; }
Vector3 GuardBreakSteal::FramePos(int model, const char* name)
{
	const int f = MV1SearchFrame(model, name);
	return (f >= 0) ? Vector3(MV1GetFramePosition(model, f)) : Vector3(0, 0, 0);
}
std::string GuardBreakSteal::GetEnv(const char* name)
{
	char* buf = nullptr;
	size_t len = 0;
	std::string s;
	if (_dupenv_s(&buf, &len, name) == 0 && buf) s = buf;
	free(buf);
	return s;
}

GuardBreakSteal& GuardBreakSteal::GetInstance()
{
	static GuardBreakSteal instance;
	return instance;
}

void GuardBreakSteal::Init(std::weak_ptr<Player> player, std::weak_ptr<EnemyManager> enemyManager)
{
	Terminate();
	m_player = player;
	m_enemyManager = enemyManager;
	m_autoFrame = 0;
	m_autoMode = GetEnv("GBSTEAL_AUTO");
	m_shotDir = GetEnv("GBSTEAL_SHOT");
	//剣兵から切り出した剣(tools/EnemySwordExtract)
	m_swordHandle = MV1LoadModel(kSwordModelPath);
	const int rpg = System::GetInstance().GetHandle(AsyncData::EnemyBazookaWeaponModel);
	if (rpg >= 0) m_bazookaHandle = MV1DuplicateModel(rpg);
}

void GuardBreakSteal::Terminate()
{
	Release();
	if (m_swordHandle >= 0) MV1DeleteModel(m_swordHandle);
	if (m_bazookaHandle >= 0) MV1DeleteModel(m_bazookaHandle);
	m_swordHandle = m_bazookaHandle = -1;
	m_player.reset();
	m_enemyManager.reset();
}

void GuardBreakSteal::Release()
{
	//倒せなかったら敵の手に戻す
	if (auto owner = m_owner.lock()) SetEnemyWeaponHidden(owner, owner->GetIsLifeZero() || m_isKessatsu);
	for (auto& m : m_missiles) if (m.effect >= 0) GetEffekseer3DManager()->StopRoot(m.effect);
	m_missiles.clear();
	m_owner.reset();
	m_kind = Kind::None;
	m_phase = Phase::None;
	m_isKessatsu = false;
}

void GuardBreakSteal::OnUpperHit(std::shared_ptr<EnemyBase> enemy)
{
	if (!enemy || m_phase != Phase::None) return;
	Kind kind = Kind::None;
	if (std::dynamic_pointer_cast<EnemySwordman>(enemy)) kind = Kind::Sword;
	else if (std::dynamic_pointer_cast<EnemyBazooka>(enemy)) kind = Kind::Bazooka;
	if (kind == Kind::None) return;
	if (kind == Kind::Sword && m_swordHandle < 0) return;
	if (kind == Kind::Bazooka && m_bazookaHandle < 0) return;
	m_hitCols.clear();
	m_owner = enemy;
	m_kind = kind;
	m_phase = Phase::ToHand;
	m_timer = 0.0f;
	m_isKessatsu = false;
	m_start = FramePos(enemy->GetModelHandle(), "mixamorig:RightHand");
	if (m_start.Magnitude() < 0.001f) m_start = GetChestPos(enemy);
	m_pos = m_start;
	SetEnemyWeaponHidden(enemy, true);
}

void GuardBreakSteal::SetEnemyWeaponHidden(const std::shared_ptr<EnemyBase>& enemy, bool isHidden)
{
	enemy->m_gbStealWeaponHidden = isHidden;
	if (std::dynamic_pointer_cast<EnemySwordman>(enemy))
	{
		//Enemy.mv1 はフレームの名前と中身がずれている(.001=剣、Helmet.001=盾、Shield=兜、Sword=体)
		const int f = MV1SearchFrame(enemy->GetModelHandle(), "Paladin_J_Nordstrom.001");
		if (f >= 0) MV1SetFrameVisible(enemy->GetModelHandle(), f, isHidden ? FALSE : TRUE);
	}
}

Vector3 GuardBreakSteal::GetChestPos(const std::shared_ptr<EnemyBase>& enemy) const
{
	return enemy->GetRigidBody().GetPos() + Vector3(0, kChestHeight, 0);
}

Vector3 GuardBreakSteal::GetHandPos() const
{
	auto player = m_player.lock();
	return player ? FramePos(player->GetModelHandle(), "hand_l") : m_pos;
}

void GuardBreakSteal::Update()
{
	UpdateAuto();
	UpdateWeapon();
	UpdateMissiles();
	for (auto& h : m_hitCols) --h.life;
	m_hitCols.erase(std::remove_if(m_hitCols.begin(), m_hitCols.end(), [](const HitCol& h) { return h.life <= 0; }), m_hitCols.end());
}

void GuardBreakSteal::UpdateWeapon()
{
	if (m_phase == Phase::None || m_phase == Phase::Done) return;
	auto owner = m_owner.lock();
	auto player = m_player.lock();
	if (!owner || !player) { Release(); return; }
	//切り上げ・奪う演出から外れたら(被弾など)手放す
	if ((m_phase == Phase::ToHand || m_phase == Phase::Held) &&
		!std::dynamic_pointer_cast<PlayerStateGuardBreakAttack>(player->m_currentState) &&
		!std::dynamic_pointer_cast<PlayerStateGuardBreakSteal>(player->m_currentState))
	{
		Release();
		return;
	}
	const float ts = System::GetInstance().GetTimeScale();
	m_timer += ts;
	const float spin = m_timer * kSpinSpeed;
	if (m_phase == Phase::ToHand)
	{
		//跳ね上がって回りながら左手へ(ガトリングを切り落としたときと同じ)
		const float k = EaseOut(m_timer / kToHandTime);
		m_pos = Lerp3(m_start, GetHandPos(), k) + Vector3(0, sinf(k * DX_PI_F) * kToHandRise, 0);
		m_dir = SafeNorm(Vector3(cosf(spin), sinf(spin), 0.3f), Vector3(0, 1, 0));
		if (m_timer >= kToHandTime) m_phase = Phase::Held;
	}
	else if (m_phase == Phase::Thrown)
	{
		//回しながら胸へ
		const Vector3 to = GetChestPos(owner);
		const float k = (std::min)(m_timer / kThrowTime, 1.0f);
		m_pos = Lerp3(m_start, to, k * k);
		const Vector3 fwd = SafeNorm(to - m_start, Vector3(0, 0, 1));
		const Vector3 side = SafeNorm(fwd.Cross(Vector3(0, 1, 0)), Vector3(1, 0, 0));
		const Vector3 up = side.Cross(fwd);
		m_dir = SafeNorm(fwd * cosf(spin * 2.5f) + up * sinf(spin * 2.5f), fwd);
		if (k >= 1.0f)
		{
			HitEnemy(owner);
			m_phase = Phase::Done;
		}
	}
}

void GuardBreakSteal::ThrowSword()
{
	if (m_kind != Kind::Sword || (m_phase != Phase::Held && m_phase != Phase::ToHand)) return;
	m_start = GetHandPos();
	m_pos = m_start;
	m_timer = 0.0f;
	m_phase = Phase::Thrown;
}

void GuardBreakSteal::FireBazooka()
{
	if (m_kind != Kind::Bazooka || (m_phase != Phase::Held && m_phase != Phase::ToHand)) return;
	m_phase = Phase::Held;//撃った後も担いだまま
	const std::vector<std::shared_ptr<EnemyBase>> targets = PickTargets();
	if (targets.empty()) return;
	const Vector3 muzzle(VTransform(VGet(0, 9.0f, 70.0f), CalcWeaponMatrix()));
	//割った敵に多め、まわりにも
	const int order[kMissileNum] = { 0, 1, 0, 2, 0 };
	for (int i = 0; i < kMissileNum; ++i)
	{
		const auto& target = targets[(order[i] < static_cast<int>(targets.size())) ? order[i] : 0];
		Vector3 to = GetChestPos(target) + Vector3(((i % 3) - 1) * 40.0f, ((i % 2) ? -25.0f : 10.0f), ((i % 2) ? 25.0f : -20.0f));
		const Vector3 dir = SafeNorm(to - muzzle, Vector3(0, 0, 1));
		const Vector3 side = SafeNorm(Vector3(0, 1, 0).Cross(dir), Vector3(1, 0, 0));
		//一度ふくらんでから落ちる
		const Vector3 ctrl = Lerp3(muzzle, to, 0.35f) + Vector3(0, 160.0f + (i % 3) * 60.0f, 0) + side * ((i - 2) * 90.0f);
		Missile m{ muzzle, ctrl, target, to, 0.0f, false, -1, muzzle };
		m.effect = EffectManager::GetInstance().Play(AsyncData::EnemyBazookaMissileEffect, muzzle, 0.0f, kEffectScale);
		m_missiles.push_back(m);
	}
}

std::vector<std::shared_ptr<EnemyBase>> GuardBreakSteal::PickTargets() const
{
	std::vector<std::shared_ptr<EnemyBase>> out;
	auto owner = m_owner.lock();
	if (!owner) return out;
	out.push_back(owner);
	auto mgr = m_enemyManager.lock();
	if (!mgr) return out;
	std::vector<std::pair<float, std::shared_ptr<EnemyBase>>> nearList;
	for (auto& e : mgr->GetEnemies())
	{
		if (!e || e == owner || e->GetIsLifeZero() || e->GetIsExecuted()) continue;
		const float d = (e->GetRigidBody().GetPos() - owner->GetRigidBody().GetPos()).Magnitude();
		if (d < kNeighborRange) nearList.push_back({ d, e });
	}
	std::sort(nearList.begin(), nearList.end(), [](auto& a, auto& b) { return a.first < b.first; });
	for (size_t i = 0; i < nearList.size() && i < 2; ++i) out.push_back(nearList[i].second);
	return out;
}

void GuardBreakSteal::UpdateMissiles()
{
	const float ts = System::GetInstance().GetTimeScale();
	for (auto& m : m_missiles)
	{
		if (m.isHit) continue;
		m.t += ts;
		if (auto t = m.target.lock()) m.to = GetChestPos(t);
		const float k = (std::min)(m.t / kMissileFlyTime, 1.0f);
		const float q = k * k * (0.6f + 0.4f * k);//だんだん速く
		const Vector3 prev = m.pos;
		m.pos = (m.from * ((1 - q) * (1 - q))) + (m.ctrl * (2 * (1 - q) * q)) + (m.to * (q * q));
		if (m.effect >= 0)
		{
			const Vector3 dir = SafeNorm(m.pos - prev, SafeNorm(m.to - m.from, Vector3(0, 0, 1)));
			SetPosPlayingEffekseer3DEffect(m.effect, m.pos.x, m.pos.y, m.pos.z);
			SetRotationPlayingEffekseer3DEffect(m.effect, -asinf((std::clamp)(dir.y, -1.0f, 1.0f)), atan2f(dir.x, dir.z), 0.0f);
		}
		if (k >= 1.0f)
		{
			m.isHit = true;
			if (m.effect >= 0) GetEffekseer3DManager()->StopRoot(m.effect);
			m.effect = -1;
			EffectManager::GetInstance().Play(AsyncData::KingmechMissileExplodeEffect, m.pos, 0.0f, kExplodeScale);
			if (auto t = m.target.lock()) HitEnemy(t);
		}
	}
	m_missiles.erase(std::remove_if(m_missiles.begin(), m_missiles.end(), [](const Missile& m) { return m.isHit; }), m_missiles.end());
}

void GuardBreakSteal::HitEnemy(const std::shared_ptr<EnemyBase>& enemy)
{
	auto player = m_player.lock();
	if (!player || enemy->GetIsLifeZero()) return;
	const Vector3 pos = GetChestPos(enemy);
	//最初の一撃で血殺を始める(敵を黒く・白い血にするため、当てる前に)
	//雑魚用(モックの K2): カメラはそのまま、スロー0.3を30F、赤い画面は40F
	if (!m_isKessatsu)
	{
		m_isKessatsu = true;
		auto battleMgr = System::GetInstance().GetBattleMgr();
		battleMgr->SetUltStart(kKessatsuFrame, pos);
		System::GetInstance().SetTimeScaleForFrames(kKessatsuTimeScale, kKessatsuSlowFrame);
	}
	//空中では HP が1残るので、下へ叩きつけて着地で死なせる
	CharacterBase::AttackData data = {
		.attackPower = kKillPower,
		.brokenRate = 0.0f,
		.knockBackPower = Vector3(6.0f, -14.0f, 0.0f),
		.knockBackFrame = 0.0f,
		.hitStopTime = 0.1f,
		.hitStopFrame = 3.0f,
		.kAttackColOffset = 0.0f,
		.isKirimomi = false
	};
	auto col = std::make_shared<FixedAttackCol>(player, data, pos);
	col->ColInit({
		.pos = pos,
		.offset = Vector3(0, 0, 0),
		.shape = std::make_unique<SphereShape>(kHitRadius),
		.tag = { Collider::Faction::Player, Collider::ColRole::Attack },
		.isActive = true,
		.isTrigger = true,
		.lifeTime = 3.0f
	});
	m_hitCols.push_back({ col, 20 });
}

MATRIX GuardBreakSteal::AxisMatrix(const VECTOR& localAxis, const VECTOR& localUp, const Vector3& pos, const Vector3& dir, const Vector3& up, float scale) const
{
	//モデルの (軸, 上) をワールドの (dir, up) に合わせる
	const VECTOR la = VNorm(localAxis);
	const VECTOR lc = VNorm(VCross(la, localUp));
	const VECTOR lb = VCross(lc, la);
	const Vector3 wa = SafeNorm(dir, Vector3(0, 0, 1));
	const Vector3 wc = SafeNorm(wa.Cross(up), SafeNorm(wa.Cross(Vector3(1, 0, 0)), Vector3(0, 0, 1)));
	const Vector3 wb = wc.Cross(wa);
	MATRIX L = MGetIdent(), W = MGetIdent();
	const VECTOR lr[3] = { la, lb, lc };
	const Vector3 wr[3] = { wa, wb, wc };
	for (int i = 0; i < 3; ++i)
	{
		L.m[0][i] = lr[i].x; L.m[1][i] = lr[i].y; L.m[2][i] = lr[i].z;//列が局所の軸 = 転置
		W.m[i][0] = wr[i].x; W.m[i][1] = wr[i].y; W.m[i][2] = wr[i].z;
	}
	MATRIX m = MMult(MMult(MGetScale(VGet(scale, scale, scale)), L), W);
	m.m[3][0] = pos.x; m.m[3][1] = pos.y; m.m[3][2] = pos.z;
	return m;
}

MATRIX GuardBreakSteal::CalcWeaponMatrix() const
{
	auto player = m_player.lock();
	const Vector3 freeUp = (fabsf(m_dir.y) < 0.9f) ? Vector3(0, 1, 0) : Vector3(1, 0, 0);
	if (m_kind == Kind::Sword)
	{
		const VECTOR axis = kSwordTipLocal;
		const VECTOR lup = VGet(0, 1, 0);
		if (m_phase == Phase::Held && player)
		{
			//左手: 前腕の向きに刃を伸ばす
			const int model = player->GetModelHandle();
			const Vector3 hand = FramePos(model, "hand_l"), elbow = FramePos(model, "lowerarm_l");
			const Vector3 fore = SafeNorm(hand - elbow, Vector3(0, 0, 1));
			const Vector3 dir = SafeNorm(fore + Vector3(0, 0.6f, 0), fore);
			return AxisMatrix(axis, lup, hand, dir, freeUp, kSwordScale);
		}
		//飛んでいる間は剣の真ん中を中心に回す
		MATRIX m = AxisMatrix(axis, lup, m_pos, m_dir, freeUp, kSwordScale);
		const VECTOR c = VTransformSR(kSwordCenter, m);
		m.m[3][0] -= c.x; m.m[3][1] -= c.y; m.m[3][2] -= c.z;
		return m;
	}
	//RPG7: +Zが前、原点は引き金
	if (m_phase == Phase::Held && player)
	{
		//肩の上から手の上へ(tools/PlayerAnim の bazshot と同じ)
		const int model = player->GetModelHandle();
		const Vector3 up0 = SafeNorm(FramePos(model, "neck_01") - FramePos(model, "spine_03"), Vector3(0, 1, 0));
		const Vector3 grip = FramePos(model, "hand_l");
		const Vector3 back = FramePos(model, "upperarm_l") + up0 * 9.0f;
		const Vector3 dir = SafeNorm((grip + up0 * 9.0f) - back, Vector3(0, 0, 1));
		return AxisMatrix(VGet(0, 0, 1), VGet(0, 1, 0), grip, dir, up0, 1.0f);
	}
	return AxisMatrix(VGet(0, 0, 1), VGet(0, 1, 0), m_pos, m_dir, freeUp, 1.0f);
}

void GuardBreakSteal::Draw()
{
	if (m_phase != Phase::None && m_phase != Phase::Done)
	{
		const int h = (m_kind == Kind::Sword) ? m_swordHandle : m_bazookaHandle;
		if (h >= 0)
		{
			MV1SetMatrix(h, CalcWeaponMatrix());
			ModelShaderManager::GetInstance().DrawModel(h);//敵が持っているときと同じ描き方
		}
		//投げた剣の光の尾
		if (m_phase == Phase::Thrown)
		{
			SetDrawBlendMode(DX_BLENDMODE_ADD, 200);
			DrawSphere3D(m_pos.ToDxLibVector(), 16.0f, 8, GetColor(255, 240, 220), GetColor(0, 0, 0), TRUE);
			DrawLine3D(m_start.ToDxLibVector(), m_pos.ToDxLibVector(), GetColor(255, 230, 200));
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
	}
	//確かめ用: 環境変数 GBSTEAL_SHOT=フォルダ で、自動の間だけ画面を保存
	if (!m_shotDir.empty() && !m_autoMode.empty() && m_autoFrame >= 95 && m_autoFrame <= 330 && (m_autoFrame % 5) == 0)
	{
		char path[512];
		sprintf_s(path, "%s\\gb_%03d.png", m_shotDir.c_str(), m_autoFrame);
		SaveDrawScreenToPNG(0, 0, 1280, 720, path);
	}
}

void GuardBreakSteal::UpdateAuto()
{
	if (m_autoMode.empty()) return;
	auto player = m_player.lock();
	auto mgr = m_enemyManager.lock();
	if (!player || !mgr) return;
	++m_autoFrame;
	//確かめのときは音を出さない
	System::GetInstance().GetSoundManager().SetBgmVolume(0);
	System::GetInstance().GetSoundManager().SetSEVolume(0);
	const Vector3 start(0, 1, -1700);//トレーニングの部屋のスタート
	if (m_autoFrame == 30)
	{
		const bool isBaz = m_autoMode == "baz";
		const Vector3 fwd(0, 0, 1);
		const Vector3 side = Vector3(0, 1, 0).Cross(fwd);
		const Vector3 base = start + fwd * 230.0f;
		const Vector3 pos[3] = { base, base + side * 330.0f + fwd * 250.0f, base - side * 330.0f + fwd * 250.0f };
		for (int i = 0; i < 3; ++i)
		{
			EnemySpawnData data;
			data.type = (i == 0 && isBaz) ? EnemyType::Bazooka : EnemyType::Swordman;
			data.position = pos[i];
			data.rotYDeg = 180.0f;
			data.initialState = EnemyInitialState::Idle;
			auto e = mgr->SpawnFromData(data);
			if (e) e->SetTraining(EnemyBase::TrainingAi::Stand, false, EnemyBase::TrainingPartBreak::Never);
			if (i == 0) m_autoTarget = e;
		}
	}
	//ほかで動いているゲームの入力が入ることがあるので、決まった位置に戻す
	if (m_autoFrame >= 60 && m_autoFrame < 100)
	{
		player->m_rb.m_pos = start;
		player->m_rb.m_vel = Vector3(0, 0, 0);
		player->m_targetVec = Vector3(0, 0, 1);
	}
	if (m_autoFrame == 70)
	{
		if (auto t = m_autoTarget.lock()) t->ChangeState(std::make_shared<EnemyGuardBreak>(t));
	}
	//チャンス中に Y を押したのと同じ
	if (m_autoFrame == 100)
	{
		player->ChangeState(std::make_shared<PlayerStateGuardBreakAttack>(player));
	}
	//確かめ用の記録
	if (!m_shotDir.empty() && m_autoFrame >= 60 && m_autoFrame <= 300 && (m_autoFrame % 5) == 0)
	{
		FILE* fp = nullptr;
		if (fopen_s(&fp, (m_shotDir + "\\log.txt").c_str(), m_autoFrame == 60 ? "w" : "a") == 0 && fp)
		{
			auto t = m_autoTarget.lock();
			Vector3 ep = t ? t->GetRigidBody().GetPos() : Vector3(0, 0, 0);
			const Vector3 pp = player->m_rb.m_pos;
			std::string vis;
			if (t) for (int fr = 1; fr <= 4; ++fr) vis += (MV1GetFrameVisible(t->GetModelHandle(), fr) ? '1' : '0');
			fprintf(fp, "f=%d kind=%d phase=%d missiles=%zu kessatsu=%d player=%s enemy=%s hp=%d epos=%.0f,%.0f,%.0f ppos=%.0f,%.0f,%.0f vis=%s\n", m_autoFrame, (int)m_kind, (int)m_phase, m_missiles.size(), m_isKessatsu ? 1 : 0,
				player->m_currentState ? typeid(*player->m_currentState).name() : "-", (t && t->m_currentState) ? typeid(*t->m_currentState).name() : "-",
				t ? (int)t->m_hp : -1, ep.x, ep.y, ep.z, pp.x, pp.y, pp.z, vis.c_str());
			fclose(fp);
		}
	}
}
