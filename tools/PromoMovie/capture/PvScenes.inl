StageType PartStage(int p) { return p == 0 || p == 1 || p == 10 ? StageType::Train : StageType::Cyber; }
std::shared_ptr<EnemyBase> Boss() { for (auto& e : T().m_enemyManager->GetEnemies()) if (e->IsBoss()) return e; return nullptr; }
int gn = 0; Vector3 gp;
std::vector<Sc> PartScs(int p)
{
	const float HX = 8650, HY = -400, HZ = 20300;//紫のホロ広場
	const float RX = -2150, RY = 500, RZ = 32000;//赤い部屋
	const float IX = -2150, IY = -100, IZ = 28200;//緑の倉庫
	const float VX = 6950, VY = 0, VZ = 35300;//谷
	switch (p)
	{
	case 0: return {//街が開ける(後ろ姿・前を向く) → ミサイル → 飛び出す
		{ "endA", 520, [] { EndSetup(); P().SetPos(Vector3(0, 0, 22700)); }, [] { if (!EndFace()) return;
			const float t = std::clamp((f - 60) / 420.f, 0.f, 1.f);
			if (f >= 30) Orbit(180 + mix(-7, 7, t), mix(300, 215, ease(t)), mix(70, 105, t), mix(150, 165, t), 46, gT, mix(28, 40, t)); } },
		{ "leap", 460, [] { gn = 0; T().m_ending->StartAmbush(); }, [] { if (!P().IsEndingJumping()) P().SetFacing(0); } } };
	case 1: return { { "endB", 520, [] { EndSetup(); P().SetPos(Vector3(0, 0, 23000)); }, [] { if (!EndFace()) return; const float t = std::clamp((f - 100) / 400.f, 0.f, 1.f);
		Orbit(mix(16, 4, t), mix(215, 120, ease(t)), mix(118, 142, t), mix(142, 150, t), 34, gT, 0); } } };
	case 2: return { { "start", 330, [] {}, [] {} } };
	case 3: return {
		{ "combo", 300, [=] { Free(); Put(IX, IY, IZ - 420, 0); Five(IX, IY, IZ - 150, TA::Normal); }, [] { P().RestoreHp(); B("X", Tap(10, 290, 8)); } },
		{ "heavy", 260, [=] { Free(); Put(VX, VY, VZ - 420, 0); Five(VX, VY, VZ - 150, TA::Normal); }, [] { P().RestoreHp(); B("Y", Tap(10, 250, 9)); } },
		{ "air", 330, [=] { Free(); Put(HX, HY, HZ - 420, 0); Spawn(SW, HX, HY, HZ - 170, 180, TA::Stand, true); Spawn(SW, HX - 240, HY, HZ + 60, 180, TA::Stand); Spawn(SW, HX + 240, HY, HZ + 60, 180, TA::Stand); },
			[] { B("X", In(10, 13) || In(25, 28) || In(55, 58) || Tap(140, 240, 9)); B("Y", In(95, 98) || In(262, 265)); } },
	};
	case 4: return {
		{ "skillx", 240, [=] { Free(); Put(RX, RY, RZ - 420, 0); Five(RX, RY, RZ - 150, TA::Stand); }, [] { B("LB"); B("X", Tap(10, 230, 8)); P().MaxSkillGauge(); } },
		{ "skilly", 260, [=] { Free(); Put(HX, HY, HZ - 420, 0); Five(HX, HY, HZ - 150, TA::Stand); }, [] { B("LB"); B("Y", Tap(10, 250, 8)); P().MaxSkillGauge(); } },
		{ "charge", 200, [=] { Free(); Put(VX, VY, VZ - 480, 0); Five(VX, VY, VZ - 150, TA::Stand); }, [] { B("Y", In(10, 95) || Tap(110, 190, 1, 1)); } },
		{ "partk", 320, [=] { Free(); Put(IX, IY, IZ - 420, 0); Spawn(SW, IX, IY, IZ - 150, 180, TA::Stand, false, TP::Always); Spawn(GN, IX + 170, IY, IZ - 60, 180, TA::Stand, false, TP::Always); Spawn(SW, IX - 170, IY, IZ - 60, 180, TA::Stand, false, TP::Always); },
			[] { if (f > 10) B(P().CanPartBrokenFinish() ? "Y" : "X", f % 8 < 3); } },
	};
	case 5: return {//壁走り: 谷の4枚
		{ "wrun", 330, [] { Free(); Put(6950, 0, 37000, 0); P().SetPos(Vector3(6810, 0, 37000)); gn = 0; }, [] {
			B("Up"); B("A", In(6, 9)); const float zs[] = { 38260, 39460, 40460 }; if (gn < 3 && PS() == "PlayerStateWallRun" && Foot().z > zs[gn]) { B("A"); gn++; } } },
		{ "wrunf", 330, [] { Free(); Put(6950, 0, 37000, 0); P().SetPos(Vector3(6810, 0, 37000)); gn = 0; gp = Foot(); }, [] {
			B("Up"); B("A", In(6, 9)); const float zs[] = { 38260, 39460, 40460 }; if (gn < 3 && PS() == "PlayerStateWallRun" && Foot().z > zs[gn]) { B("A"); gn++; }
			gp.x += (6930 - gp.x) * .1f; gp.y += (Foot().y - gp.y) * .12f; gp.z = Foot().z;
			cam = { true, gp + Vector3(0, 30, 300), Vector3(gp.x * .4f + Foot().x * .6f, gp.y + 100, Foot().z), 58 }; } },
		{ "wkick", 200, [] { Free(); Put(0, 0, 2925, 90); gp = Foot(); }, [] {
			B("Up"); B("A", In(8, 11)); B("A", PS() == "PlayerStateWallStay" && f % 4 < 2);
			gp.y += (Foot().y - gp.y) * .12f; cam = { true, Vector3(0, std::max(gp.y - 120, 30.f), 2640), Vector3(0, gp.y + 150, 2925), 70 }; } },
	};
	case 11:
	case 6: { std::vector<Sc> v = {
		{ "appear", 420, [] { Free(); T().m_phaseManager->DebugSkipToBossPrevPhase(); P().SetPos(Vector3(9900, 0, 44090)); P().SetFacing(DX_PI_F / 2); T().m_cameraManager->Init(T().m_player, T().m_stage, DX_PI_F / 2); }, [] {} } };
		if (p == 6) {
			v.push_back({ "bfight", 300, [] { auto b = Boss(); const Vector3 q = b->m_rb.m_pos; P().SetPos(Vector3(q.x - 380, 0, q.z)); P().SetFacing(DX_PI_F / 2); T().m_cameraManager->Init(T().m_player, T().m_stage, DX_PI_F / 2); }, [] { P().RestoreHp(); P().MaxSkillGauge(); auto b = Boss(); if (!b) return; const Vector3 q = b->m_rb.m_pos; B("LB", f > 90); B("X", f % 9 < 3);
				if (f == 0) gp = Foot(); gp = gp + (Foot() - gp) * .08f; const Vector3 d = (q - gp).Normalize(); const Vector3 r(d.z, 0, -d.x); cam = { true, gp + d * -230 + r * 210 + Vector3(0, 45, 0), gp + d * 170 + Vector3(0, 190, 0), 64 }; } });
			v.push_back({ "bsteal", 420, [] { auto b = Boss(); const Vector3 q = b->m_rb.m_pos; P().ForceIdleState(); P().SetPos(Vector3(q.x - 330, 0, q.z)); P().SetFacing(DX_PI_F / 2); T().m_cameraManager->Init(T().m_player, T().m_stage, DX_PI_F / 2); }, [] { P().RestoreHp(); auto b = Boss(); B("X", In(5, 8)); if (f == 14 && b) b->ChangeState(std::make_shared<EnemyGuardBreak>(b)); B("Y", Tap(38, 90, 9) ); } });
		}
		else v.push_back({ "fin", 560, [] { auto b = Boss(); const Vector3 q = b->m_rb.m_pos; P().ForceIdleState(); P().SetPos(Vector3(q.x - 420, 0, q.z)); std::dynamic_pointer_cast<BossEnemyKingmech>(b)->StartFinisher(); }, [] {} });
		return v; }
	case 7: return {
		{ "dodge", 230, [=] { Free(); Put(RX, RY, RZ - 350, 0); Spawn(SW, RX, RY, RZ - 170, 180, TA::Attack, true); }, [] {
			P().RestoreHp(); bool atk = false; for (auto& w : mine) if (auto e = w.lock()) { auto& st = *e->GetCurrentState(); atk |= !strcmp(Nm(typeid(st).name()), "EnemyAttack"); }
			static int a = 0; a = atk ? a + 1 : 0; B("B", a >= 6 && a < 9); B("Down", atk); if (f == 0) gp = Foot();
			gp = gp + (Foot() - gp) * .06f; cam = { true, gp + Vector3(430, 110, 60), gp + Vector3(0, 95, 90), 50 }; } },
		{ "ult", 420, [=] { Free(); Put(VX, VY, VZ - 420, 0); Five(VX, VY, VZ - 150, TA::Stand); P().MaxUltGauge(); }, [] { B("LT", In(12, 15) || (f > 110 && f < 200 && f % 10 < 3)); if (f < 105) { const float t = f / 105.f; Orbit(mix(35, 12, t), mix(330, 230, ease(t)), 70, 110, 50, 0); } } },
		{ "assa", 170, [=] { Free(); Put(RX, RY, RZ - 500, 0); Spawn(SW, RX, RY, RZ + 150, 0, TA::Stand, false, TP::Never, true); }, [] { static bool d = false; if (f == 0) d = false; if (!d) { B("Up", !P().CanAssasin()); if (P().CanAssasin()) { B("Y", f % 8 < 3); } if (P().GetIsAssasinating()) d = true; } } },
	};
	case 9: return {
		{ "steal", 270, [=] { Free(); Put(VX, VY, VZ - 420, 0); Spawn(SW, VX, VY, VZ - 170, 180, TA::Guard); Spawn(SW, VX - 230, VY, VZ + 150, 180, TA::Stand); Spawn(GN, VX + 230, VY, VZ + 150, 180, TA::Stand); Spawn(SW, VX + 40, VY, VZ + 330, 180, TA::Stand); }, [] { B("Y", In(10, 62) || Tap(100, 130, 10)); } },
		{ "stealb", 290, [=] { Free(); Put(IX, IY, IZ - 420, 0); Spawn(BZ, IX, IY, IZ - 170, 180, TA::Guard); Spawn(SW, IX - 200, IY, IZ + 100, 180, TA::Stand); Spawn(SW, IX + 200, IY, IZ + 100, 180, TA::Stand); Spawn(SW, IX + 40, IY, IZ + 260, 180, TA::Stand); }, [] { B("Y", In(10, 62) || Tap(100, 130, 10)); } },
	};
	case 10: return {//列車の中
		{ "train", 260, [] { Free(); Put(0, 0, 18700, 0); Five(0, 0, 18970, TA::Normal); }, [] { P().RestoreHp(); B("X", Tap(10, 250, 8)); B("LB", f > 90); P().MaxSkillGauge(); } },
		{ "trainr", 200, [] { Free(); Put(0, 0, 21900, 0); Spawn(SW, 0, 0, 22700, 180, TA::Stand); Spawn(GN, -170, 0, 22800, 180, TA::Stand); Spawn(SW, 170, 0, 22800, 180, TA::Stand); }, [] { B("Up", f < 60); B("X", Tap(48, 190, 8)); } },
	};
	case 8: return { { "title", 520, [] {}, [] {} } };
	}
	return {};
}
