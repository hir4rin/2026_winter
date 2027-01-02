// 台本(テキスト)どおりにモデルとカメラを動かして1コマずつ保存する
#include "Render/CharacterLook.h"
#include "Render/BloodDecalManager.h"
#include "Character/Enemy/ButcherDemon/Part/ButcherHammer.h"
struct MMAnim { float w; std::string name; float t0, sp; int loop; float blend; };
struct MMPos { float w; VECTOR p; float yaw, ease; };
struct MMActor
{
	int model = -1; float scale = 1.0f; bool isBoss = false; bool isPlayer = false; std::shared_ptr<ButcherHammer> hammer;
	std::vector<MMAnim> an; std::vector<MMPos> ps; float show0 = -1e9f, show1 = 1e9f;
	float flyW = 1e9f; VECTOR flyV{}; float flyG = 0, spin = 0, pitch = 0;
};
struct MMCam { float w; VECTOR p, t; float fov, ease; bool cut; };
struct MMEv { float w; std::string type; std::vector<float> a; bool done = false; };
struct MovieMock
{
	std::map<std::string, MMActor> ac; std::vector<MMCam> cams; std::vector<MMEv> evs; VECTOR o = VGet(-2150, -100, 28100); float oyaw = 0;
	float w = -30, end = 300, ts = 1; int real = 0, hs = 0; float hsTs = 0.02f; float shP = 0, shT = 0, shL = 1; float fpA = 0, fpT = 0, fpL = 1; bool init = false; CharacterLook look; std::vector<int> only; VECTOR cp{}, ct{}; float cf = 60;
	float slow = 1; int sword = -1, hr = -1;
	VECTOR W(float x, float y, float z) { float c = cosf(oyaw), s = sinf(oyaw); return VAdd(o, VGet(x * c + z * s, y, -x * s + z * c)); }
	void Load(const char* path)
	{
		auto& sys = System::GetInstance();
		auto mk = [&](const char* n, AsyncData d, float sc) { MMActor a; a.model = MV1DuplicateModel(sys.GetHandle(d)); a.scale = sc; ac[n] = a; };
		mk("b", AsyncData::ButcherModel, 1.4f); ac["b"].isBoss = true; ac["b"].hammer = std::make_shared<ButcherHammer>(ac["b"].model);
		mk("s0", AsyncData::EnemyModel, 1); mk("s1", AsyncData::EnemyModel, 1); mk("s2", AsyncData::EnemyModel, 1);
		mk("p", AsyncData::PlayerModel, 1); ac["p"].isPlayer = true; sword = MV1DuplicateModel(sys.GetHandle(AsyncData::PlayerWeaponModel)); hr = MV1SearchFrame(ac["p"].model, "hand_r"); look.Load(ac["p"].model, "data/Player/Look/PlayerLook.csv");
		for (auto& kv : ac)kv.second.show0 = 1e9f;
		std::ifstream f(path); if (!f)TLog("no script %s\n", path); std::string line;
		while (std::getline(f, line))
		{
			if (!line.empty() && line.back() == '\r')line.pop_back();
			std::istringstream ss(line); std::string c; if (!(ss >> c) || c[0] == '#')continue;
			if (c == "origin") { ss >> o.x >> o.y >> o.z >> oyaw; oyaw *= DX_PI_F / 180; }
			else if (c == "end")ss >> end;
			else if (c == "start")ss >> w;
			else if (c == "show") { std::string n; ss >> n; ss >> ac[n].show0 >> ac[n].show1; }
			else if (c == "anim") { std::string n; MMAnim a; ss >> n >> a.w >> a.name >> a.t0 >> a.sp >> a.loop >> a.blend; for (auto& ch : a.name)if (ch == '~')ch = ' '; ac[n].an.push_back(a); }
			else if (c == "pos") { std::string n; MMPos p; ss >> n >> p.w >> p.p.x >> p.p.y >> p.p.z >> p.yaw >> p.ease; ac[n].ps.push_back(p); }
			else if (c == "fly") { std::string n; ss >> n; auto& a = ac[n]; ss >> a.flyW >> a.flyV.x >> a.flyV.y >> a.flyV.z >> a.flyG >> a.spin >> a.pitch; }
			else if (c == "cam" || c == "cut") { MMCam k; k.cut = c == "cut"; ss >> k.w >> k.p.x >> k.p.y >> k.p.z >> k.t.x >> k.t.y >> k.t.z >> k.fov >> k.ease; cams.push_back(k); }
			else if (c == "ev") { MMEv e; ss >> e.w >> e.type; float v; while (ss >> v)e.a.push_back(v); evs.push_back(e); }
		}
		if (const char* mf = getenv("MF")) { std::stringstream s2(mf); std::string k; while (std::getline(s2, k, ','))only.push_back(atoi(k.c_str())); }
	}
	static float Ease(float t, float e) { if (t <= 0)return 0; if (t >= 1)return 1; if (e == 0)return t; if (e > 0)return 1 - powf(1 - t, e); return t * t * (3 - 2 * t); }
	static VECTOR L(VECTOR a, VECTOR b, float t) { return VAdd(a, VScale(VSub(b, a), t)); }
	void PosAt(MMActor& a, float ww, VECTOR& p, float& yaw)
	{
		p = VGet(0, 0, 0); yaw = 0; if (a.ps.empty())return;
		size_t i = 0; while (i + 1 < a.ps.size() && a.ps[i + 1].w <= ww)i++;
		p = a.ps[i].p; yaw = a.ps[i].yaw;
		if (i + 1 < a.ps.size() && ww > a.ps[i].w) { float t = Ease((ww - a.ps[i].w) / (a.ps[i + 1].w - a.ps[i].w), a.ps[i + 1].ease); p = L(p, a.ps[i + 1].p, t); yaw += (a.ps[i + 1].yaw - yaw) * t; }
	}
	static float ATime(const MMAnim& a, float ww, float tot) { float t = a.t0 + a.sp * (ww - a.w); if (a.loop) { t = fmodf(t, tot); if (t < 0)t += tot; } else { if (t > tot)t = tot; if (t < 0)t = 0; } return t; }
	// 骨を今の場所のまま、ワールドの軸で回す
	static void Turn(int m, const char* name, VECTOR axis, float deg)
	{
		int f = MV1SearchFrame(m, name); MATRIX l = MV1GetFrameLocalWorldMatrix(m, f), p = MV1GetFrameLocalWorldMatrix(m, MV1GetFrameParent(m, f)); VECTOR o = VGet(l.m[3][0], l.m[3][1], l.m[3][2]);
		MV1SetFrameUserLocalMatrix(m, f, MMult(MMult(MMult(MMult(l, MGetTranslate(VScale(o, -1))), MGetRotAxis(axis, deg * DX_PI_F / 180)), MGetTranslate(o)), MInverse(p)));
	}
	// 待機の息と体の揺れ(Idle3だけだと2.6cmしか動かず止まって見える)
	void Breath(int m, float wt)
	{
		for (auto n : { "DEF-spine.001","DEF-spine.002","DEF-spine.003","DEF-shoulder.L","DEF-shoulder.R","DEF-upper_arm.L","DEF-upper_arm.R","DEF-forearm.L","DEF-forearm.R","DEF-spine.005" })MV1ResetFrameUserLocalMatrix(m, MV1SearchFrame(m, n));
		if (wt <= 0)return;
		const float T = 110, k = 2 * DX_PI_F / T; auto br = [&](float lag) { float q = (w - lag) * k; return sinf(q + 0.35f * sinf(q)) * wt; };
		MATRIX M = MV1GetMatrix(m); VECTOR X = VNorm(VTransformSR(VGet(1, 0, 0), M)), Y = VGet(0, 1, 0), Z = VNorm(VTransformSR(VGet(0, 0, 1), M));
		float sway = sinf(w * 2 * DX_PI_F / 260) * wt;
		Turn(m, "DEF-spine.001", Z, sway * 1.2f); Turn(m, "DEF-spine.002", X, br(0) * 2.0f); Turn(m, "DEF-spine.003", X, br(4) * 2.4f);
		Turn(m, "DEF-shoulder.L", Z, br(6) * 4); Turn(m, "DEF-shoulder.R", Z, br(6) * -4);
		Turn(m, "DEF-upper_arm.L", Z, br(12) * 2); Turn(m, "DEF-upper_arm.R", Z, br(12) * -2);
		Turn(m, "DEF-forearm.L", X, br(18) * 3); Turn(m, "DEF-forearm.R", X, br(18) * 3);
		Turn(m, "DEF-spine.005", X, br(8) * -3.2f); Turn(m, "DEF-spine.005", Y, sinf((w - 40) * 2 * DX_PI_F / 230) * 5 * wt);
	}
	void Pose(MMActor& a)
	{
		VECTOR p; float yaw; PosAt(a, (std::min)(w, a.flyW), p, yaw);
		float roll = 0, pit = 0;
		if (w > a.flyW) { float t = w - a.flyW; p = VAdd(p, VAdd(VScale(a.flyV, t), VGet(0, 0.5f * a.flyG * t * t, 0))); roll = a.spin * t * DX_PI_F / 180; pit = a.pitch * t * DX_PI_F / 180; if (p.y < 0)p.y = 0; }
		MATRIX m = MMult(MGetScale(VGet(a.scale, a.scale, a.scale)), MMult(MGetTranslate(VGet(0, -100, 0)), MMult(MGetRotX(pit), MMult(MGetRotZ(roll), MGetTranslate(VGet(0, 100, 0))))));
		m = MMult(m, MMult(MGetRotY(yaw * DX_PI_F / 180 + oyaw + DX_PI_F), MGetTranslate(W(p.x, p.y, p.z))));
		MV1SetMatrix(a.model, m);
		for (int i = 0; i < 4; ++i)MV1DetachAnim(a.model, i);
		if (a.an.empty())return;
		size_t i = 0; while (i + 1 < a.an.size() && a.an[i + 1].w <= w)i++;
		auto& c = a.an[i]; int n = MV1GetAnimIndex(a.model, c.name.c_str());
		if (n < 0) { if (real == 0)TLog("no anim %s\n", c.name.c_str()); return; }
		int at = MV1AttachAnim(a.model, n, -1, FALSE); MV1SetAttachAnimTime(a.model, at, ATime(c, w, MV1GetAnimTotalTime(a.model, n)));
		if (i > 0 && c.blend > 0 && w < c.w + c.blend)
		{
			auto& q = a.an[i - 1]; int m2 = MV1GetAnimIndex(a.model, q.name.c_str()); float r = (w - c.w) / c.blend;
			int a2 = MV1AttachAnim(a.model, m2, -1, FALSE); MV1SetAttachAnimTime(a.model, a2, ATime(q, w, MV1GetAnimTotalTime(a.model, m2)));
			MV1SetAttachAnimBlendRate(a.model, at, r); MV1SetAttachAnimBlendRate(a.model, a2, 1 - r);
		}
		if (a.isBoss)
		{
			float wt = c.name.rfind("Idle", 0) == 0 ? 1.f : 0.f;
			if (i > 0 && c.blend > 0 && w < c.w + c.blend) { float r = (w - c.w) / c.blend, q = a.an[i - 1].name.rfind("Idle", 0) == 0 ? 1.f : 0.f; wt = wt * r + q * (1 - r); }
			Breath(a.model, wt); a.hammer->Update();
		}
	}
	void Cam()
	{
		if (cams.empty())return; size_t i = 0; while (i + 1 < cams.size() && cams[i + 1].w <= w)i++;
		static size_t lastCut = 999; size_t c0 = i; while (c0 > 0 && !cams[c0].cut)c0--; if (c0 != lastCut && real > 0) { lastCut = c0; TLog("%s cut %d %d\n", getenv("MN"), real, (int)w); }
		auto& a = cams[i]; cp = a.p; ct = a.t; cf = a.fov;
		if (i + 1 < cams.size() && !cams[i + 1].cut && w > a.w) { auto& b = cams[i + 1]; float t = Ease((w - a.w) / (b.w - a.w), b.ease); cp = L(a.p, b.p, t); ct = L(a.t, b.t, t); cf = a.fov + (b.fov - a.fov) * t; }
		VECTOR P = W(cp.x, cp.y, cp.z), T = W(ct.x, ct.y, ct.z); float f = cf;
		if (shT > 0) { float k = shP * shT / shL; VECTOR d = VGet((GetRand(200) - 100) / 100.f * k, (GetRand(200) - 100) / 100.f * k, (GetRand(200) - 100) / 100.f * k); P = VAdd(P, d); T = VAdd(T, d); shT--; }
		if (fpT > 0) { f += fpA * fpT / fpL; fpT--; }
		SetupCamera_Perspective(f * DX_PI_F / 180); SetCameraNearFar(w > 335 ? 100.0f : 10.0f, 5000); SetCameraPositionAndTarget_UpVecY(P, T);
	}
	VECTOR Frame(const std::string& n, const char* bone) { auto& a = ac[n]; return MV1GetFramePosition(a.model, MV1SearchFrame(a.model, bone)); }
	void Update(float& tsOut)
	{
		if (auto bd = System::GetInstance().GetBattleMgr()->GetBloodDecalMgr().lock())bd->Update();
		ts = slow; if (hs > 0) { ts = hsTs; hs--; } w += ts; tsOut = ts;
		for (auto& kv : ac)Pose(kv.second);
		auto& ef = EffectManager::GetInstance();
		for (auto& e : evs) if (!e.done && w >= e.w)
		{
			e.done = true; TLog("%s ev %d %s\n", getenv("MN"), real, e.type.c_str()); auto A = [&](size_t i, float d = 0) { return i < e.a.size() ? e.a[i] : d; };
			auto fx = [&](AsyncData d) { VECTOR q = W(A(0), A(1), A(2)); ef.Play(d, Vector3(q.x, q.y, q.z), A(4) * DX_PI_F / 180 + oyaw, A(3)); };
			if (e.type == "shake") { shP = A(0); shT = shL = A(1); }
			else if (e.type == "punch") { fpA = A(0); fpT = fpL = A(1); }
			else if (e.type == "stop") { hs = (int)A(0); hsTs = A(1, 0.02f); }
			else if (e.type == "slow")slow = A(0);
			else if (e.type == "dust")fx(AsyncData::KingmechDustEffect);
			else if (e.type == "ground")fx(AsyncData::KingmechGroundPunchEffect);
			else if (e.type == "wind")fx(AsyncData::KingmechSweepWindEffect);
			else if (e.type == "decal") { VECTOR q = W(A(0), A(1), A(2)); float y = A(3) * DX_PI_F / 180 + oyaw; if (auto bd = System::GetInstance().GetBattleMgr()->GetBloodDecalMgr().lock())bd->Spawn(Vector3(q.x, q.y, q.z), Vector3(sinf(y), 0, cosf(y)), A(4) > 0 ? BloodAmount::Large : BloodAmount::Small); }
			else if (e.type == "blood")fx(AsyncData::BloodHitEffect);
			else if (e.type == "bloodbig")fx(AsyncData::BloodKillEffect);
			else if (e.type == "roar") { VECTOR h = Frame("b", "DEF-spine.006"); System::GetInstance().GetBattleMgr()->RequestRoarFx(Vector3(h.x, h.y, h.z)); }
			else if (e.type == "hud")System::GetInstance().GetBattleMgr()->SetIsEventPlaying(false);
		}
	}
	void Draw()
	{
		auto& ms = ModelShaderManager::GetInstance();
		for (auto& kv : ac)
		{
			auto& a = kv.second; if (w < a.show0 || w > a.show1)continue;
			if (a.isPlayer){ look.Draw(a.model); MATRIX r = MMult(MMult(MGetRotX(DX_PI_F / 2), MGetRotY(DX_PI_F)), MGetRotZ(-DX_PI_F / 2)); MV1SetMatrix(sword, MMult(MMult(MGetScale(VGet(0.6f, 0.6f, 0.6f)), r), MV1GetFrameLocalWorldMatrix(a.model, hr))); ms.DrawModel(sword); } else ms.DrawModel(a.model);
			if (a.hammer)a.hammer->Draw();
		}
	}
};
static MovieMock g_mm;
