#include "TestDriver.h"
#include "DxLib.h"
#include "Scene/SceneMain.h"
#include "Character/Player/Player.h"
#include "Character/Player/PlayerState.h"
#include "Character/Player/State/Locomotion/PlayerStateFall.h"
#include "Character/Enemy/EnemyManager.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Enemy/State/EnemyStateBase.h"
#include "Battle/BattleManager.h"
#include "Battle/PhaseManager.h"
#include "Battle/AttackTokenManager.h"
#include "Camera/CameraManager.h"
#include "Camera/CameraState/CameraStateBase.h"
#include "Stage/Phase/EnemySpawnData.h"
#include "Stage/Stage.h"
#include "Stage/StageInfo.h"
#include "Stage/TunnelEnding.h"
#include "Character/Enemy/State/Defence/EnemyGuardBreak.h"
#include "Character/Enemy/Kingmech/BossEnemyKingmech.h"
#include "Main/System.h"
#include "Main/Game.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <typeinfo>
#include <vector>
using TA = EnemyBase::TrainingAi; using TP = EnemyBase::TrainingPartBreak;
namespace
{
	int s = -1, f = 0, wait = 0, total = 0; bool shot = false; std::ofstream lg, se;
	float gT = 0;
	struct Cam { bool on = false; Vector3 pos, tar; float fov = 60; } cam;
	std::vector<std::weak_ptr<EnemyBase>> mine;
	const char* Nm(const char* n) { return strncmp(n, "class ", 6) ? n : n + 6; }
	SceneMain& T() { return *TestDriver::scene; }
	Player& P() { return *T().m_player; }
	void B(const char* n, bool on = true) { if (on) TestDriver::buttons[n] = true; }
	bool Tap(int from, int to, int step, int len = 3) { return f >= from && f < to && (f - from) % step < len; }
	bool In(int a, int b) { return f >= a && f < b; }
	std::string PS() { auto& x = *P().m_currentState; return Nm(typeid(x).name()); }
	void Free() { T().m_phaseManager->DebugFinish(); T().m_enemyManager->DebugClearEnemies(); mine.clear(); }
	std::shared_ptr<EnemyBase> Spawn(EnemyType t, float x, float y, float z, float rot, TA ai, bool lock = false, TP pb = TP::Never, bool watch = false)
	{
		EnemySpawnData d; d.type = t; d.position = Vector3(x, y, z); d.rotYDeg = rot; d.groupId = "PV" + std::to_string(watch ? mine.size() : 0);
		d.initialState = watch ? EnemyInitialState::Watch : EnemyInitialState::Idle;
		auto e = T().m_enemyManager->SpawnFromData(d);
		if (!watch) e->SetTraining(ai, lock, pb);
		mine.push_back(e); return e;
	}
	void Put(float x, float y, float z, float deg)
	{
		P().SetPos(Vector3(x, y, z)); P().SetFacing(deg * DX_PI_F / 180); P().MaxSkillGauge(); P().RestoreHp();
		P().m_rb.ResetVel(); P().ForceIdleState();
		T().m_cameraManager->Init(T().m_player, T().m_stage, deg * DX_PI_F / 180);
	}
	Vector3 Foot() { return P().m_rb.m_pos; }
	//プレイヤーの向き基準の置き方(deg:0で正面から見る)
	void Orbit(float deg, float dist, float h, float th, float fov, float baseDeg, float side = 0)
	{
		const float r = (baseDeg + deg) * DX_PI_F / 180;
		const Vector3 o(sinf(r), 0, cosf(r)), rt(cosf(r), 0, -sinf(r));
		cam = { true, Foot() + o * dist + Vector3(0,h,0) + rt * side, Foot() + Vector3(0,th,0) + rt * side, fov };
	}
	struct Sc { const char* name; int len; std::function<void()> setup, step; };
	constexpr auto SW = EnemyType::Swordman; constexpr auto GN = EnemyType::Gunner; constexpr auto BZ = EnemyType::Bazooka;
	float ease(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); }
	float mix(float a, float b, float t) { return a + (b - a) * t; }
	//場所: ホロ広場(8650,-400) / 赤い部屋(-2150,500) / 谷(6950,0) / 紫の広場(3000,600)
	void Five(float x, float y, float z, TA ai, bool lock = false, TP pb = TP::Never)
	{
		Spawn(SW, x, y, z, 180, ai, lock, pb); Spawn(SW, x - 190, y, z + 60, 180, ai, lock, pb); Spawn(SW, x + 190, y, z + 60, 180, ai, lock, pb);
		Spawn(GN, x - 100, y, z + 230, 180, TA::Stand, lock, pb); Spawn(SW, x + 120, y, z + 240, 180, ai, lock, pb);
	}
	void EndSetup()
	{
		Free(); P().SetPos(Vector3(0, 0, 22000)); P().SetFacing(T().m_stage->GetTrainForwardZ() > 0 ? 0 : DX_PI_F); T().StartEnding();
	}
	bool EndFace()//トンネルを抜けた後ならtrue。体を進む向きに向け続ける
	{
		const float d = T().m_stage->GetTrainForwardZ() > 0 ? 0 : 180.f;
		P().SetFacing(d * DX_PI_F / 180); gT = d;
		const int ph = (int)T().m_ending->m_phase;
		if (ph < 2) { f = -1; return false; }//Wait・Approach は撮らない
		return true;
	}
	const std::vector<Sc>& Scs();
	#include "PvScenes.inl"
	int Part() { const char* p = strstr(GetCommandLineA(), "-part="); return p ? atoi(p + 6) : 0; }
	const std::vector<Sc>& Scs() { static const std::vector<Sc> v = PartScs(Part()); return v; }
}
bool TestDriver::IsTitle() { return Part() == 8; }
int TestDriver::Stage() { return (int)PartStage(Part()); }
bool TestDriver::Tick()
{
	buttons.clear(); shot = false; stickX = 0; cam.on = false;
	if (++total > 60 * 400) return false;
	if (Part() == 8) { if (s < 0) { s = 0; std::filesystem::create_directories("Log/title"); } if (f >= 2261) return false; f++; shot = true; return true; }
	if (!scene) { buttons["A"] = (total % 20) < 2; return true; }
	if (!lg.is_open()) { lg.open("Log/test.csv"); lg << "scene,f,pstate,combo,anim,px,py,pz,enemies,cam,ultgauge,event\n"; }
	auto battle = System::GetInstance().GetBattleMgr();
	const bool movie = !strcmp(Scs()[0].name, "start");
	if (!movie && s < 0 && battle->GetIsEventPlaying()) return true;
	if (!movie && ++wait < 40) return true;
	const auto& scs = Scs();
	if (s < 0 || f >= scs[s].len)
	{
		if (++s >= (int)scs.size()) return false;
		f = 0; wait = 0; SRand(7);
		std::filesystem::create_directories(std::string("Log/") + scs[s].name);
		if (auto t = battle->GetAttackTokenMgr().lock()) t->AllClear();
		scs[s].setup();
		return true;
	}
	for (auto& w : mine) if (auto e = w.lock()) if (!e->GetIsLifeZero() && !e->GetIsExecuted()) e->UpdateTraining();
	const int before = f;
	scs[s].step();
	if (f < 0) { f = 0; return true; }//まだ撮らない
	auto c = scene->m_cameraManager->GetActiveCamera(); auto& cr = *c;
	int alive = 0; for (auto& e : scene->m_enemyManager->GetEnemies()) alive += !e->GetIsLifeZero();
	lg << scs[s].name << ',' << f << ',' << PS() << ',' << P().GetComboInfo().currentComboIndex << ',' << P().GetAnimation().GetNowAnimFrame() << ',' << Foot().x << ',' << Foot().y << ',' << Foot().z << ',' << alive << ',' << Nm(typeid(cr).name()) << ',' << P().GetUltGauge() << ',' << battle->GetIsEventPlaying() << std::endl;
	shot = true; f++;
	return true;
}
void TestDriver::ApplyCam()
{
	if (!cam.on) return;
	SetupCamera_Perspective(cam.fov * DX_PI_F / 180);
	SetCameraNearFar(10, 5000);
	SetCameraPositionAndTarget_UpVecY(cam.pos.ToDxLibVector(), cam.tar.ToDxLibVector());
}
void TestDriver::AfterDraw()
{
	if (!shot) return;
	char n[256]; sprintf_s(n, "Log/%s/%04d.jpg", Scs()[s].name, f - 1);
	static const int every = strstr(GetCommandLineA(), "-every=") ? atoi(strstr(GetCommandLineA(), "-every=") + 7) : 1;
	if ((f - 1) % every == 0) SaveDrawScreenToJPEG(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), n, 95);
}
void TestDriver::Se(const std::string& name)
{
	if (s < 0) return;
	if (!se.is_open()) se.open("Log/se.csv");
	se << Scs()[s].name << ',' << f - 1 << ',' << name << std::endl;
}
