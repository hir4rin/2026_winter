// ジャスト回避モック用の素材を撮る(背景・剣兵とプレイヤーを別々に透過のシートで)
// dodgeshot.exe 出力 Player03.mv1 刀.mv1 ステージ.mv1 Enemy.mv1 攻撃アニメ 当たる時間 [preview | cx cy cw ch]
#include "DxLib.h"
#include <cstdio>
#include <string>
#include <vector>
#include <cstdlib>
#include <cmath>

namespace
{
	constexpr int kW = 960, kH = 540;
	constexpr int kCols = 10;
	constexpr int kRoll = 7;//回避(転がり)のコマ数
	constexpr int kFlip = 42;//ジャスト回避の宙返り(0〜41)
	constexpr float kBackDist = 0.0f;//宙返りで下がる距離(アニメの動きに足す)
	constexpr float kRollDist = 0.0f;
}

static MATRIX WeaponMat(int model, int hand)
{
	MATRIX rot = MGetRotX(90.0f * DX_PI_F / 180.0f);
	rot = MMult(rot, MGetRotY(90.0f * DX_PI_F / 180.0f + DX_PI_F / 2));
	rot = MMult(rot, MGetRotZ(0.0f - DX_PI_F / 2));
	return MMult(MMult(MGetScale(VGet(0.6f, 0.6f, 0.6f)), rot), MV1GetFrameLocalWorldMatrix(model, hand));
}

static void SetCam()
{
	SetupCamera_Perspective(56.0f * DX_PI_F / 180.0f);
	SetCameraNearFar(50.0f, 8000.0f);
	SetCameraPositionAndTarget_UpVecY(VGet(300.0f, 170.0f, 215.0f), VGet(-30.0f, 150.0f, 40.0f));
}

//プレイヤーの後ろ向き(剣兵から離れる向き)
static const VECTOR kBack = VNorm(VGet(120.0f, 0.0f, -125.0f));

struct PFrame { int anim; float time; float dist; };

static std::vector<PFrame> PlayerFrames(int idle, int roll, int flip)
{
	std::vector<PFrame> v;
	v.push_back({idle, 0.0f, 0.0f});
	for (int i = 0; i < kRoll; ++i) v.push_back({roll, (float)i, kRollDist * i / (kRoll - 1)});
	for (int i = 0; i < kFlip; ++i)
	{
		const float t = (float)i / (kFlip - 1);
		const float e = 1.0f - (1.0f - t) * (1.0f - t);
		v.push_back({flip, (float)i, kRollDist + kBackDist * e});
	}
	v.push_back({idle, 0.0f, kRollDist + kBackDist});
	return v;
}

//剣兵のアニメ時間(0.5ずつ)。ゲームでは 0.35/F で再生する
static std::vector<float> EnemyTimes()
{
	std::vector<float> v;
	for (int i = 0; i <= 48; ++i) v.push_back(i * 0.5f);
	return v;
}

static void Pose(int player, int enemy, const PFrame& p, int eAtk, float et)
{
	const int pa = MV1AttachAnim(player, p.anim, -1, FALSE);
	MV1SetAttachAnimTime(player, pa, p.time);
	MV1SetPosition(player, VScale(kBack, p.dist));
	const int ea = MV1AttachAnim(enemy, eAtk, -1, FALSE);
	if (et > MV1GetAnimTotalTime(enemy, eAtk)) et = MV1GetAnimTotalTime(enemy, eAtk);
	if (et < 0.0f) et = 0.0f;
	MV1SetAttachAnimTime(enemy, ea, et);
}

static void Unpose(int player, int enemy)
{
	MV1DetachAnim(player, 0);
	MV1DetachAnim(enemy, 0);
}

//黒と白で撮って透明度を出し、シートに書く
static void Capture(int sheet, int ox, int oy, int cx, int cy, int cw, int ch, void(*draw)(void*), void* arg)
{
	int img[2];
	for (int k = 0; k < 2; ++k)
	{
		ClearDrawScreen();
		const int c = k * 255;
		DrawBox(0, 0, kW, kH, GetColor(c, c, c), TRUE);
		SetCam();
		draw(arg);
		img[k] = MakeXRGB8ColorSoftImage(kW, kH);
		GetDrawScreenSoftImage(0, 0, kW, kH, img[k]);
	}
	for (int y = 0; y < ch; ++y)
	{
		for (int x = 0; x < cw; ++x)
		{
			int r0, g0, b0, a0, r1, g1, b1, a1;
			GetPixelSoftImage(img[0], cx + x, cy + y, &r0, &g0, &b0, &a0);
			GetPixelSoftImage(img[1], cx + x, cy + y, &r1, &g1, &b1, &a1);
			int a = 255 - ((r1 - r0) + (g1 - g0) + (b1 - b0)) / 3;
			if (a <= 0) continue;
			if (a > 255) a = 255;
			int r = r0 * 255 / a, g = g0 * 255 / a, b = b0 * 255 / a;
			if (r > 255) r = 255;
			if (g > 255) g = 255;
			if (b > 255) b = 255;
			DrawPixelSoftImage(sheet, ox + x, oy + y, r, g, b, a);
		}
	}
	DeleteSoftImage(img[0]); DeleteSoftImage(img[1]);
}

struct Models { int player, sword, enemy, hand; };
static void DrawEnemy(void* p) { MV1DrawModel(((Models*)p)->enemy); }
static void DrawPlayer(void* p)
{
	Models* m = (Models*)p;
	MV1DrawModel(m->player);
	MV1SetMatrix(m->sword, WeaponMat(m->player, m->hand));
	MV1DrawModel(m->sword);
}
static void DrawBoth(void* p) { DrawEnemy(p); DrawPlayer(p); }

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	const std::string out = __argv[1];
	ChangeWindowMode(TRUE); SetGraphMode(kW, kH, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	SetDrawScreen(DX_SCREEN_BACK);
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	SetLightDirection(VNorm(VGet(0.4f, -1.0f, 0.6f)));
	SetGlobalAmbientLight(GetColorF(0.35f, 0.35f, 0.38f, 1.0f));

	Models m;
	m.player = MV1LoadModel(__argv[2]);
	m.sword = MV1LoadModel(__argv[3]);
	const int stage = MV1LoadModel(__argv[4]);
	m.enemy = MV1LoadModel(__argv[5]);
	m.hand = MV1SearchFrame(m.player, "hand_r");
	const int eAtk = MV1GetAnimIndex(m.enemy, __argv[6]);
	const float hitTime = (float)atof(__argv[7]);
	const bool preview = __argc > 8 && std::string(__argv[8]) == "preview";

	MV1SetRotationXYZ(m.player, VGet(0.0f, DX_PI_F - 0.8f, 0.0f));
	MV1SetPosition(m.enemy, VGet(-120.0f, 0.0f, 125.0f));
	MV1SetRotationXYZ(m.enemy, VGet(0.0f, -0.8f, 0.0f));
	const int pIdle = MV1GetAnimIndex(m.player, "Ninja_Idle_Standing_SwordDrawn");
	const int pRoll = MV1GetAnimIndex(m.player, "Roll_B_180");
	const int pFlip = MV1GetAnimIndex(m.player, "Ninja_Acrobatic_Backflip");
	const auto pf = PlayerFrames(pIdle, pRoll, pFlip);
	const auto et = EnemyTimes();

	//背景
	ClearDrawScreen();
	DrawBox(0, 0, kW, kH, GetColor(10, 10, 14), TRUE);
	SetCam();
	MV1DrawModel(stage);
	SaveDrawScreenToPNG(0, 0, kW, kH, (out + "\\bg.png").c_str());

	if (preview)
	{
		//場面を何枚か重ねて撮る(切り抜く範囲を決める用)
		const int idx[] = {0, 1, 8, 18, 30, 49};
		for (int k = 0; k < 6; ++k)
		{
			const int i = idx[k];
			const PFrame& p = pf[i];
			Pose(m.player, m.enemy, p, eAtk, hitTime + (i >= 8 ? (i - 8) * 0.2f : i - 8));
			ClearDrawScreen();
			SetCam();
			MV1DrawModel(stage);
			DrawBoth(&m);
			char name[64]; sprintf_s(name, "\\preview_%02d.png", i);
			SaveDrawScreenToPNG(0, 0, kW, kH, (out + name).c_str());
			Unpose(m.player, m.enemy);
		}
		//剣兵の攻撃・プレイヤーの宙返りを半分の大きさで4ずつ並べる
		for (int w = 0; w < 2; ++w)
		{
			const int strip = MakeXRGB8ColorSoftImage(kW / 2 * 5, kH / 2 * 3);
			FillSoftImage(strip, 0, 0, 0, 255);
			for (int k = 0; k < 15; ++k)
			{
				int pi = 0;
				float t = hitTime - 20.0f + k * 4.0f;
				if (w == 1)
				{
					pi = k * 4;
					if (pi >= (int)pf.size()) break;
					t = hitTime;
				}
				Pose(m.player, m.enemy, pf[pi], eAtk, t);
				ClearDrawScreen();
				SetCam();
				MV1DrawModel(stage);
				if (w == 0) DrawEnemy(&m);
				else DrawPlayer(&m);
				DrawFormatString(10, 10, GetColor(255, 255, 0), "%d", w == 0 ? -20 + k * 4 : pi);
				const int one = MakeXRGB8ColorSoftImage(kW, kH);
				GetDrawScreenSoftImage(0, 0, kW, kH, one);
				for (int y = 0; y < kH / 2; ++y)
				{
					for (int x = 0; x < kW / 2; ++x)
					{
						int r, g, b, a;
						GetPixelSoftImage(one, x * 2, y * 2, &r, &g, &b, &a);
						DrawPixelSoftImage(strip, (k % 5) * kW / 2 + x, (k / 5) * kH / 2 + y, r, g, b, 255);
					}
				}
				DeleteSoftImage(one);
				Unpose(m.player, m.enemy);
			}
			SaveSoftImageToPng((out + (w == 0 ? "\\enemy_strip.png" : "\\player_strip.png")).c_str(), strip, 1);
			DeleteSoftImage(strip);
		}
		FILE* fp = fopen((out + "\\frames.txt").c_str(), "w");
		for (int i = 0; i < MV1GetFrameNum(m.enemy); ++i) fprintf(fp, "%d %s parent=%d\n", i, MV1GetFrameName(m.enemy, i), MV1GetFrameParent(m.enemy, i));
		fprintf(fp, "eAtk=%d\n", eAtk);
		for (int i = 0; i < MV1GetAnimNum(m.enemy); ++i) fprintf(fp, "anim %d %s %.1f\n", i, MV1GetAnimName(m.enemy, i), MV1GetAnimTotalTime(m.enemy, i));
		fclose(fp);
		DxLib_End();
		return 0;
	}

	const int cx = atoi(__argv[8]), cy = atoi(__argv[9]), cw = atoi(__argv[10]), ch = atoi(__argv[11]);
	const int swordJ = MV1SearchFrame(m.enemy, "mixamorig:Sword_joint");
	const int swordTip = MV1SearchFrame(m.enemy, "mixamorig:RightHand");
	const int chest = MV1SearchFrame(m.player, "spine_03");
	const int head = MV1SearchFrame(m.player, "head");
	const int pelvis = MV1SearchFrame(m.player, "pelvis");

	FILE* pos = fopen((out + "\\pos.js").c_str(), "w");
	fprintf(pos, "const SHOT = {crop:[%d,%d,%d,%d], cols:%d, hitTime:%.1f,\n", cx, cy, cw, ch, kCols, hitTime);

	//プレイヤー
	{
		const int n = (int)pf.size(), rows = (n + kCols - 1) / kCols;
		const int sheet = MakeARGB8ColorSoftImage(cw * kCols, ch * rows);
		FillSoftImage(sheet, 0, 0, 0, 0);
		fprintf(pos, "player:{n:%d, roll:%d, flip:%d, pos:[", n, kRoll, kFlip);
		for (int i = 0; i < n; ++i)
		{
			Pose(m.player, m.enemy, pf[i], eAtk, 0.0f);
			Capture(sheet, (i % kCols) * cw, (i / kCols) * ch, cx, cy, cw, ch, DrawPlayer, &m);
			const VECTOR a = ConvWorldPosToScreenPos(MV1GetFramePosition(m.player, chest));
			const VECTOR b = ConvWorldPosToScreenPos(MV1GetFramePosition(m.player, head));
			const VECTOR c = ConvWorldPosToScreenPos(MV1GetFramePosition(m.player, pelvis));
			const VECTOR g = ConvWorldPosToScreenPos(VScale(kBack, pf[i].dist));
			fprintf(pos, "%s[%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f]", i ? "," : "", a.x, a.y, b.x, b.y, c.x, c.y, g.x, g.y);
			Unpose(m.player, m.enemy);
		}
		fprintf(pos, "]},\n");
		SaveSoftImageToPng((out + "\\player.png").c_str(), sheet, 9);
		DeleteSoftImage(sheet);
	}
	//剣兵
	{
		const int n = (int)et.size(), rows = (n + kCols - 1) / kCols;
		const int sheet = MakeARGB8ColorSoftImage(cw * kCols, ch * rows);
		FillSoftImage(sheet, 0, 0, 0, 0);
		fprintf(pos, "enemy:{times:[");
		for (int i = 0; i < n; ++i) fprintf(pos, "%s%.2f", i ? "," : "", et[i]);
		fprintf(pos, "], sword:[");
		for (int i = 0; i < n; ++i)
		{
			Pose(m.player, m.enemy, pf[0], eAtk, et[i]);
			Capture(sheet, (i % kCols) * cw, (i / kCols) * ch, cx, cy, cw, ch, DrawEnemy, &m);
			VECTOR a = VGet(-1, -1, 0), b = VGet(-1, -1, 0);
			if (swordJ >= 0) a = ConvWorldPosToScreenPos(MV1GetFramePosition(m.enemy, swordJ));
			if (swordTip >= 0) b = ConvWorldPosToScreenPos(MV1GetFramePosition(m.enemy, swordTip));
			fprintf(pos, "%s[%.0f,%.0f,%.0f,%.0f]", i ? "," : "", a.x, a.y, b.x, b.y);
			Unpose(m.player, m.enemy);
		}
		fprintf(pos, "]}};\n");
		SaveSoftImageToPng((out + "\\enemy.png").c_str(), sheet, 9);
		DeleteSoftImage(sheet);
	}
	fclose(pos);
	DxLib_End();
	return 0;
}
