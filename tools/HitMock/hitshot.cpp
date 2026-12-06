// 被弾モック用の素材を撮る(背景だけ・プレイヤーと剣兵を透過で時間順に並べたシート)
// hitshot.exe 出力フォルダ Player03.mv1 刀.mv1 ステージ.mv1 Enemy.mv1
#include "DxLib.h"
#include <cstdio>
#include <string>
#include <cstdlib>

namespace
{
	constexpr int kW = 960, kH = 540;
	constexpr int kPre = 10;//当たる前のコマ
	constexpr int kPost = 26;//当たった後のコマ
	constexpr int kCols = 6;
	constexpr float kStep = 2.0f;//1コマのアニメの時間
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
	SetupCamera_Perspective(DX_PI_F / 3.0f);
	SetCameraNearFar(50.0f, 8000.0f);
	SetCameraPositionAndTarget_UpVecY(VGet(90.0f, 175.0f, -240.0f), VGet(-60.0f, 105.0f, 40.0f));
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	const std::string out = __argv[1];
	ChangeWindowMode(TRUE); SetGraphMode(kW, kH, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	SetDrawScreen(DX_SCREEN_BACK);
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	SetLightDirection(VNorm(VGet(0.4f, -1.0f, 0.6f)));
	SetGlobalAmbientLight(GetColorF(0.35f, 0.35f, 0.38f, 1.0f));

	const int player = MV1LoadModel(__argv[2]);
	const int sword = MV1LoadModel(__argv[3]);
	const int stage = MV1LoadModel(__argv[4]);
	const int enemy = MV1LoadModel(__argv[5]);
	const int hand = MV1SearchFrame(player, "hand_r");

	//背景
	ClearDrawScreen();
	DrawBox(0, 0, kW, kH, GetColor(10, 10, 14), TRUE);
	SetCam();
	MV1DrawModel(stage);
	SaveDrawScreenToPNG(0, 0, kW, kH, (out + "\\bg.png").c_str());

	//プレイヤーは原点で奥を向く・剣兵は左奥からこちらを向く
	MV1SetRotationXYZ(player, VGet(0.0f, DX_PI_F - 0.8f, 0.0f));
	MV1SetPosition(enemy, VGet(-120.0f, 0.0f, 125.0f));
	MV1SetRotationXYZ(enemy, VGet(0.0f, -0.8f, 0.0f));
	const int pIdle = MV1GetAnimIndex(player, "Ninja_Idle_Standing_SwordDrawn");
	const int pHit = MV1GetAnimIndex(player, "Hit_Combat_F");
	const int eAtk = MV1GetAnimIndex(enemy, __argv[6]);
	const float kHitTime = (float)atof(__argv[7]);//剣兵の攻撃が当たる時間
	const float hitLen = MV1GetAnimTotalTime(player, pHit);

	const int total = kPre + kPost;
	const int rows = (total + kCols - 1) / kCols;
	const int sheet = MakeARGB8ColorSoftImage(kW * kCols, kH * rows);
	FillSoftImage(sheet, 0, 0, 0, 0);
	const int mask = MakeXRGB8ColorSoftImage(kW / 2 * kCols, kH / 2 * rows);
	FillSoftImage(mask, 0, 0, 0, 255);
	const int chest = MV1SearchFrame(player, "spine_03");
	const int head = MV1SearchFrame(player, "head");
	const int pelvis = MV1SearchFrame(player, "pelvis");
	const int eHand = MV1SearchFrame(enemy, "hand_r");
	FILE* pos = fopen((out + "\\pos.txt").c_str(), "w");
	fprintf(pos, "[");
	for (int i = 0; i < total; ++i)
	{
		const bool post = i >= kPre;
		const int pa = MV1AttachAnim(player, post ? pHit : pIdle, -1, FALSE);
		float pt = post ? (i - kPre) * kStep : i * kStep;
		if (post && pt > hitLen) pt = hitLen;
		MV1SetAttachAnimTime(player, pa, pt);
		const int ea = MV1AttachAnim(enemy, eAtk, -1, FALSE);
		float et = kHitTime + (i - kPre) * kStep;
		if (et > MV1GetAnimTotalTime(enemy, eAtk)) et = MV1GetAnimTotalTime(enemy, eAtk);
		if (et < 0.0f) et = 0.0f;
		MV1SetAttachAnimTime(enemy, ea, et);

		//黒と白の地で撮って透明度を出す
		int img[2];
		for (int k = 0; k < 2; ++k)
		{
			ClearDrawScreen();
			const int c = k * 255;
			DrawBox(0, 0, kW, kH, GetColor(c, c, c), TRUE);
			SetCam();
			MV1DrawModel(enemy);
			MV1DrawModel(player);
			MV1SetMatrix(sword, WeaponMat(player, hand));
			MV1DrawModel(sword);
			img[k] = MakeXRGB8ColorSoftImage(kW, kH);
			GetDrawScreenSoftImage(0, 0, kW, kH, img[k]);
		}
		const int ox = (i % kCols) * kW, oy = (i / kCols) * kH;
		for (int y = 0; y < kH; ++y)
		{
			for (int x = 0; x < kW; ++x)
			{
				int r0, g0, b0, a0, r1, g1, b1, a1;
				GetPixelSoftImage(img[0], x, y, &r0, &g0, &b0, &a0);
				GetPixelSoftImage(img[1], x, y, &r1, &g1, &b1, &a1);
				int a = 255 - ((r1 - r0) + (g1 - g0) + (b1 - b0)) / 3;
				if (a <= 0) continue;
				if (a > 255) a = 255;
				DrawPixelSoftImage(sheet, ox + x, oy + y, r0 * 255 / a, g0 * 255 / a, b0 * 255 / a, a);
			}
		}
		DeleteSoftImage(img[0]); DeleteSoftImage(img[1]);

		//プレイヤーだけの形(半分の大きさ)
		for (int k = 0; k < 2; ++k)
		{
			ClearDrawScreen();
			const int c = k * 255;
			DrawBox(0, 0, kW, kH, GetColor(c, c, c), TRUE);
			SetCam();
			MV1DrawModel(player);
			MV1DrawModel(sword);
			img[k] = MakeXRGB8ColorSoftImage(kW, kH);
			GetDrawScreenSoftImage(0, 0, kW, kH, img[k]);
		}
		const int mx = (i % kCols) * (kW / 2), my = (i / kCols) * (kH / 2);
		for (int y = 0; y < kH / 2; ++y)
		{
			for (int x = 0; x < kW / 2; ++x)
			{
				int sum = 0;
				for (int d = 0; d < 4; ++d)
				{
					int r0, g0, b0, a0, r1, g1, b1, a1;
					GetPixelSoftImage(img[0], x * 2 + d % 2, y * 2 + d / 2, &r0, &g0, &b0, &a0);
					GetPixelSoftImage(img[1], x * 2 + d % 2, y * 2 + d / 2, &r1, &g1, &b1, &a1);
					sum += 255 - ((r1 - r0) + (g1 - g0) + (b1 - b0)) / 3;
				}
				int a = sum / 4;
				if (a < 0) a = 0;
				if (a > 255) a = 255;
				DrawPixelSoftImage(mask, mx + x, my + y, a, a, a, 255);
			}
		}
		DeleteSoftImage(img[0]); DeleteSoftImage(img[1]);

		//体の位置(画面)
		const VECTOR pc = ConvWorldPosToScreenPos(MV1GetFramePosition(player, chest));
		const VECTOR ph = ConvWorldPosToScreenPos(MV1GetFramePosition(player, head));
		const VECTOR pf = ConvWorldPosToScreenPos(MV1GetFramePosition(player, pelvis));
		const VECTOR es = ConvWorldPosToScreenPos(MV1GetFramePosition(enemy, eHand));
		fprintf(pos, "%s[%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f]", i ? "," : "", pc.x, pc.y, ph.x, ph.y, pf.x, pf.y, es.x, es.y);
		MV1DetachAnim(player, pa);
		MV1DetachAnim(enemy, ea);
	}
	SaveSoftImageToPng((out + "\\actors.png").c_str(), sheet, 9);
	SaveSoftImageToPng((out + "\\pmask.png").c_str(), mask, 9);
	fprintf(pos, "]\n");
	fprintf(pos, "frames chest=%d head=%d pelvis=%d eHand=%d\n", chest, head, pelvis, eHand);
	fclose(pos);
	FILE* fp = fopen((out + "\\info.txt").c_str(), "w");
	if (fp) { fprintf(fp, "pre=%d post=%d cols=%d hitLen=%.1f\n", kPre, kPost, kCols, hitLen); fclose(fp); }
	DxLib_End();
	return 0;
}
