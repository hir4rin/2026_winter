#include "TestDriver.h"
#include "DxLib.h"
#include "Scene/SceneMain.h"
#include "Character/Player/Player.h"
#include "Character/Player/PlayerState.h"
#include "Character/Enemy/EnemyManager.h"
#include "Character/Enemy/EnemyBase.h"
#include "Character/Enemy/State/EnemyStateBase.h"
#include "Battle/TrainingManager.h"
#include "Battle/BattleManager.h"
#include "Battle/AttackTokenManager.h"
#include "Camera/CameraManager.h"
#include "Camera/CameraState/CameraStateBase.h"
#include "Stage/Phase/EnemySpawnData.h"
#include "Stage/Stage.h"
#include "Main/System.h"
#include "Main/Game.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <typeinfo>
#include <vector>
namespace
{
	struct Ev { int frame; const char* a; const char* b; };
	struct Opt
	{
		int ai = 0, count = 0, part = 2, hp = 0;//TrainingManager::Settings の番号
		bool noBlend = false, noAir = false, noBattle = false, noFlip = false, noToken = false;
		int label = 0;//1:攻撃権 2:気づいたか
		int group = 0;//1:2つのグループ 2:全員同じグループ
		float px = 0.0f, pz = -420.0f, ex = 0.0f, ez = -9999.0f, camH = 0.0f;
		int stick = -1;//このフレームで右スティック
		bool autoKill = false;//Yの確殺が出せたらY、それ以外はX
		bool reset = true;//カメラを後ろに戻す
	};
	struct Sc { const char* name; const char* csv; std::vector<Ev> ev; int len; Opt o; };
	std::vector<Ev> Mash(int from, int to, int step, const char* a, const char* b = nullptr)
	{ std::vector<Ev> v; for (int i = from; i < to; i += step) v.push_back({ i,a,b }); return v; }
	std::vector<Ev> Join(std::vector<Ev> a, const std::vector<Ev>& b) { a.insert(a.end(), b.begin(), b.end()); return a; }
	const std::vector<Ev> kRise = { {10,"X"},{25,"X"},{55,"X"},{95,"Y"} };
	const std::vector<Ev> kAir = { {10,"X"},{25,"X"},{55,"X"},{95,"Y"},{150,"X"},{172,"X"},{195,"Y"} };
	const std::vector<Ev> kKill = { {10,"X"},{45,"X"},{85,"Y"} };
	const Opt kOld = { .reset = false };//①はカメラを戻さずに撮った
	const std::vector<std::vector<Sc>> parts =
	{
		//① 手触り(0〜2)
		{
			{ "open","base", Join(kRise, Mash(140,330,8,"X")), 420, { .hp = 1, .reset = false } },
			{ "heavy","base", Mash(10,90,8,"Y"), 150, kOld },
			{ "skillh","base", {{10,"Y","LB"}}, 170, kOld },
			{ "charge","base", Mash(10,90,1,"Y"), 200, kOld },
		},
		{
			{ "live","base", Join(Mash(10,120,8,"X"), Mash(320,468,8,"X")), 540, kOld },
			{ "flow","base", {{10,"X"},{25,"X"},{42,"B"},{75,"X"},{90,"X"},{107,"A"},{120,"X"},{135,"X"},{155,"X"}}, 240, kOld },
		},
		{
			{ "rise_ok","base", kRise, 230, kOld },
			{ "rise_ng","norise", kRise, 230, kOld },
			{ "light","base", Mash(10,80,8,"X","LB"), 150, kOld },
			{ "dodge_ok","base", {{10,"X"},{30,"B"}}, 110, kOld },
			{ "dodge_ng","nododge", {{10,"X"},{30,"B"}}, 110, kOld },
			{ "combo_ok","base", {{10,"X"},{20,"X"}}, 110, kOld },
			{ "combo_ng","nocombo", {{10,"X"},{20,"X"}}, 110, kOld },
		},
		//② カメラ(3・4)
		{
			{ "trans_ok","base", kKill, 260, { .part = 1 } },
			{ "trans_ng","base", kKill, 260, { .part = 1, .noBlend = true } },
			{ "air_ok","base", kAir, 290, { .hp = 1 } },
			{ "air_ng","base", kAir, 290, { .hp = 1, .noAir = true } },
		},
		{
			{ "battle_ok","base", Mash(10,130,8,"X"), 190, { .hp = 1 } },
			{ "battle_ng","base", Mash(10,130,8,"X"), 190, { .hp = 1, .noBattle = true } },
			{ "wall_ok","base", Mash(10,100,8,"X"), 170, { .hp = 1, .px = -1800.0f, .ex = -1800.0f, .ez = -200.0f, .camH = 0.15f } },
			{ "wall_ng","base", Mash(10,100,8,"X"), 170, { .hp = 1, .noFlip = true, .px = -1800.0f, .ex = -1800.0f, .ez = -200.0f, .camH = 0.15f } },
			{ "stick","base", Mash(10,70,8,"X"), 180, { .hp = 1, .stick = 115 } },
		},
		//③ バトル設計(5・6)
		{
			{ "guard_ng","base", Mash(10,45,8,"X"), 200, { .ai = 1 } },
			{ "guard_ok","base", Join(Mash(10,62,1,"Y"), Mash(110,400,12,"Y")), 420, { .ai = 1 } },
			{ "part","base", {}, 480, { .count = 2, .part = 1, .autoKill = true } },
		},
		{
			{ "token_ng","base", {}, 420, { .ai = 3, .count = 2, .noToken = true, .label = 1, .pz = -200.0f } },
			{ "token_ok","base", {}, 420, { .ai = 3, .count = 2, .label = 1, .pz = -200.0f } },
			{ "group_ng","base", {}, 200, { .label = 2, .group = 2, .pz = -900.0f } },
			{ "group_ok","base", {}, 200, { .label = 2, .group = 1, .pz = -900.0f } },
		},
	};
	const std::vector<Sc>& Scs() { static const std::vector<Sc>& v = parts[atoi(strstr(GetCommandLineA(), "-part=") + 6)]; return v; }
	int s = -1, f = 0, wait = 0, total = 0, font = -1; bool shot = false; std::ofstream lg, se, en;
	const char* Nm(const char* n) { return strncmp(n, "class ", 6) ? n : n + 6; }

	void Setup(const Sc& sc)
	{
		const Opt& o = sc.o;
		auto& T = *TestDriver::scene;
		TestDriver::noBlend = o.noBlend; TestDriver::noAirCam = o.noAir; TestDriver::noBattleCam = o.noBattle; TestDriver::noFlip = o.noFlip; TestDriver::noToken = o.noToken;
		auto& set = T.m_training->m_settings;
		set.enemyAi = o.ai; set.enemyCount = o.count; set.partBreak = o.part; set.enemyHp = o.hp;
		SRand(7);
		if (auto t = System::GetInstance().GetBattleMgr()->GetAttackTokenMgr().lock()) t->AllClear();
		T.m_training->Respawn();
		if (o.group > 0)
		{
			T.m_enemyManager->DebugClearEnemies(); T.m_training->m_slots.clear();
			const Vector3 pos[] = { {-200,0,-430},{-480,0,-330},{-20,0,-150},{330,0,150},{560,0,330},{820,0,250} };
			for (int i = 0; i < 6; ++i)
			{
				EnemySpawnData d; d.type = EnemyType::Swordman; d.position = pos[i]; d.initialState = EnemyInitialState::Watch;
				d.rotYDeg = i < 3 ? 180.0f : 0.0f;
				d.groupId = (i < 3 || o.group == 2) ? "A" : "B";
				T.m_enemyManager->SpawnFromData(d);
			}
		}
		if (o.ez > -9000.0f) T.m_enemyManager->GetEnemies()[0]->m_rb.m_pos = Vector3(o.ex, 0, o.ez);
		T.m_player->SetPos(Vector3(o.px, 0, o.pz)); T.m_player->SetFacing(0); T.m_player->MaxSkillGauge();
		if (o.reset) T.m_cameraManager->Init(T.m_player, T.m_stage, o.camH);
	}
}
bool TestDriver::Tick()
{
	f8 = false; buttons.clear(); shot = false; stickX = 0.0f;
	if (++total > 60 * 180) return false;
	if (!scene) { buttons["A"] = (total % 20) < 2; return true; }
	if (!lg.is_open()) { lg.open("Log/test.csv"); lg << "scene,f,pstate,combo,anim,px,py,pz,estate,ehp,ey,ez,cam,cx,cy,cz,token,php\n"; }
	auto& P = *scene->m_player;
	if (++wait < 90) return true;
	const auto& scs = Scs();
	if (s < 0 || f >= scs[s].len)
	{
		if (++s >= (int)scs.size()) return false;
		f = 0;
		std::filesystem::copy_file(std::string("var/") + scs[s].csv + ".csv", "data/Player_CSV/ComboChain01.csv", std::filesystem::copy_options::overwrite_existing);
		std::filesystem::create_directories(std::string("Log/") + scs[s].name);
		f8 = true;
		Setup(scs[s]);
		wait = scs[s].o.group > 0 ? 88 : 30;
		return true;
	}
	const Sc& sc = scs[s];
	for (auto& e : sc.ev) if (f >= e.frame && f < e.frame + 3) { buttons[e.a] = true; if (e.b) buttons[e.b] = true; }
	for (auto& e : sc.ev) if (e.b) buttons[e.b] = f < 150;//LBは押したまま
	if (sc.o.autoKill && f >= 10 && f % 10 < 3) buttons[P.CanPartBrokenFinish() ? "Y" : "X"] = true;
	if (sc.o.group > 0 && f >= 20 && f < 60) buttons["Up"] = true;//近づいて見つかる
	if (sc.o.stick >= 0 && f >= sc.o.stick) stickX = 0.7f;
	if (!strcmp(sc.name, "live") && f == 290) { std::filesystem::copy_file("var/row5.csv", "data/Player_CSV/ComboChain01.csv", std::filesystem::copy_options::overwrite_existing); f8 = true; }
	auto& es = scene->m_enemyManager->GetEnemies();
	auto& ps = *P.m_currentState;
	auto token = System::GetInstance().GetBattleMgr()->GetAttackTokenMgr().lock();
	auto cam = scene->m_cameraManager->GetActiveCamera();
	lg << sc.name << ',' << f << ',' << Nm(typeid(ps).name()) << ',' << P.GetComboInfo().currentComboIndex << ',' << P.GetAnimation().GetNowAnimFrame() << ',' << P.m_rb.m_pos.x << ',' << P.m_rb.m_pos.y << ',' << P.m_rb.m_pos.z;
	if (!es.empty() && es[0]->GetCurrentState()) { auto& st = *es[0]->GetCurrentState(); lg << ',' << Nm(typeid(st).name()) << ',' << es[0]->GetHp() << ',' << es[0]->m_rb.m_pos.y << ',' << es[0]->m_rb.m_pos.z; }
	else lg << ",,,,";
	const Vector3 c = cam->GetPos(); auto& cr = *cam;
	lg << ',' << Nm(typeid(cr).name()) << ',' << c.x << ',' << c.y << ',' << c.z << ',' << token->GetUsedCost() << ',' << P.GetHp() << std::endl;
	if (sc.o.label)
	{
		if (!en.is_open()) en.open("Log/enemy.csv");
		en << sc.name << ',' << f;
		for (auto& e : es) { auto& st = *e->GetCurrentState(); en << ',' << Nm(typeid(st).name()) << ':' << token->HasToken(*e) << ':' << e->GetIsPlayerFound(); }
		en << std::endl;
	}
	shot = true;
	f++;
	return true;
}
void TestDriver::AfterDraw()
{
	if (!shot) return;
	const Sc& sc = Scs()[s];
	if (sc.o.label)
	{
		if (font < 0) font = CreateFontToHandle("Noto Sans JP", 34, 9, DX_FONTTYPE_ANTIALIASING_4X4);
		auto token = System::GetInstance().GetBattleMgr()->GetAttackTokenMgr().lock();
		for (auto& e : scene->m_enemyManager->GetEnemies())
		{
			if (e->GetIsLifeZero()) continue;
			const VECTOR p = ConvWorldPosToScreenPos(VGet(e->m_rb.m_pos.x, e->m_rb.m_pos.y + 165.0f, e->m_rb.m_pos.z));
			if (p.z <= 0.0f || p.z >= 1.0f) continue;
			const char* text = nullptr; unsigned int col = 0;
			if (sc.o.label == 1 && token->HasToken(*e)) { text = "攻撃権"; col = GetColor(198, 40, 40); }
			if (sc.o.label == 2 && e->GetIsPlayerFound()) { text = "気づいた"; col = GetColor(198, 40, 40); }
			if (sc.o.label == 2 && !e->GetIsPlayerFound()) { text = "未発見"; col = GetColor(29, 111, 165); }
			if (!text) continue;
			const int w = GetDrawStringWidthToHandle(text, (int)strlen(text), font);
			const int x = (int)p.x - w / 2, y = (int)p.y - 46;
			DrawBox(x - 14, y - 6, x + w + 14, y + 42, col, TRUE);
			DrawStringToHandle(x, y, text, GetColor(255, 255, 255), font);
		}
	}
	char n[256]; sprintf_s(n, "Log/%s/%04d.jpg", sc.name, f - 1);
	SaveDrawScreenToJPEG(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), n, 92);
}
void TestDriver::Se(const std::string& name)
{
	if (s < 0 || f <= 0) return;
	if (!se.is_open()) se.open("Log/se.csv");
	se << Scs()[s].name << ',' << f - 1 << ',' << name << std::endl;
}
