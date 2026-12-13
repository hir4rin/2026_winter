// アイコン用にプレイヤーの横顔・全身を透過の PNG で撮る
// profileshot.exe 出力フォルダ Player03.mv1 刀.mv1 list
// profileshot.exe 出力フォルダ Player03.mv1 刀.mv1 名前 アニメ名 時間 向き(度) 寄り(head/bust/body) [刀 0/1] [上下の角度(度)]
#include "DxLib.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>

namespace
{
	constexpr int kS = 1024;
}

static MATRIX WeaponMat(int model, int hand)
{
	MATRIX rot = MGetRotX(90.0f * DX_PI_F / 180.0f);
	rot = MMult(rot, MGetRotY(90.0f * DX_PI_F / 180.0f + DX_PI_F / 2));
	rot = MMult(rot, MGetRotZ(0.0f - DX_PI_F / 2));
	return MMult(MMult(MGetScale(VGet(0.6f, 0.6f, 0.6f)), rot), MV1GetFrameLocalWorldMatrix(model, hand));
}

struct Shot { int player, sword, hand; bool useSword; VECTOR eye, target; float size; };

static void Draw(const Shot& s)
{
	SetupCamera_Ortho(s.size);
	SetCameraNearFar(10.0f, 4000.0f);
	SetCameraPositionAndTarget_UpVecY(s.eye, s.target);
	MV1DrawModel(s.player);
	if (s.useSword)
	{
		MV1SetMatrix(s.sword, WeaponMat(s.player, s.hand));
		MV1DrawModel(s.sword);
	}
}

//黒と白の背景で撮って透明度を出す
static void Capture(const Shot& s, const std::string& path)
{
	int img[2];
	for (int k = 0; k < 2; ++k)
	{
		ClearDrawScreen();
		const int c = k * 255;
		DrawBox(0, 0, kS, kS, GetColor(c, c, c), TRUE);
		Draw(s);
		img[k] = MakeXRGB8ColorSoftImage(kS, kS);
		GetDrawScreenSoftImage(0, 0, kS, kS, img[k]);
	}
	const int out = MakeARGB8ColorSoftImage(kS, kS);
	FillSoftImage(out, 0, 0, 0, 0);
	for (int y = 0; y < kS; ++y)
	{
		for (int x = 0; x < kS; ++x)
		{
			int r0, g0, b0, a0, r1, g1, b1, a1;
			GetPixelSoftImage(img[0], x, y, &r0, &g0, &b0, &a0);
			GetPixelSoftImage(img[1], x, y, &r1, &g1, &b1, &a1);
			int a = 255 - ((r1 - r0) + (g1 - g0) + (b1 - b0)) / 3;
			if (a <= 0) continue;
			if (a > 255) a = 255;
			int r = r0 * 255 / a, g = g0 * 255 / a, b = b0 * 255 / a;
			if (r > 255) r = 255;
			if (g > 255) g = 255;
			if (b > 255) b = 255;
			DrawPixelSoftImage(out, x, y, r, g, b, a);
		}
	}
	SaveSoftImageToPng(path.c_str(), out, 9);
	DeleteSoftImage(out);
	DeleteSoftImage(img[0]);
	DeleteSoftImage(img[1]);
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	const std::string out = __argv[1];
	ChangeWindowMode(TRUE); SetGraphMode(kS, kS, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	SetDrawScreen(DX_SCREEN_BACK);
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	SetLightDirection(VNorm(VGet(0.4f, -1.0f, 0.6f)));
	SetGlobalAmbientLight(GetColorF(0.4f, 0.4f, 0.42f, 1.0f));

	Shot s;
	s.player = MV1LoadModel(__argv[2]);
	s.sword = MV1LoadModel(__argv[3]);
	s.hand = MV1SearchFrame(s.player, "hand_r");

	if (std::string(__argv[4]) == "list")
	{
		FILE* fp = fopen((out + "\\anims.txt").c_str(), "w");
		for (int i = 0; i < MV1GetAnimNum(s.player); ++i) fprintf(fp, "%d %s %.1f\n", i, MV1GetAnimName(s.player, i), MV1GetAnimTotalTime(s.player, i));
		for (int i = 0; i < MV1GetFrameNum(s.player); ++i) fprintf(fp, "frame %d %s\n", i, MV1GetFrameName(s.player, i));
		fclose(fp);
		DxLib_End();
		return 0;
	}

	const std::string name = __argv[4];
	const int anim = MV1GetAnimIndex(s.player, __argv[5]);
	const float time = (float)atof(__argv[6]);
	const float yaw = (float)atof(__argv[7]) * DX_PI_F / 180.0f;
	const std::string zoom = __argv[8];
	s.useSword = __argc > 9 && atoi(__argv[9]) != 0;
	float pitch = 0.0f;
	if (__argc > 10) pitch = (float)atof(__argv[10]) * DX_PI_F / 180.0f;

	if (anim >= 0)
	{
		const int a = MV1AttachAnim(s.player, anim, -1, FALSE);
		MV1SetAttachAnimTime(s.player, a, time);
	}
	MV1SetPosition(s.player, VGet(0.0f, 0.0f, 0.0f));

	//首を回す(アニメの姿勢に足す。X・Y・Z 度)
	if (__argc > 13)
	{
		const int neck = MV1SearchFrame(s.player, "head");
		MV1RefreshCollInfo(s.player);
		const MATRIX base = MV1GetFrameLocalMatrix(s.player, neck);
		const float k = DX_PI_F / 180.0f;
		MATRIX r = MGetRotX((float)atof(__argv[11]) * k);
		r = MMult(r, MGetRotY((float)atof(__argv[12]) * k));
		r = MMult(r, MGetRotZ((float)atof(__argv[13]) * k));
		MV1SetFrameUserLocalMatrix(s.player, neck, MMult(r, base));
	}

	//寄りごとに見る所と大きさ
	VECTOR target = MV1GetFramePosition(s.player, MV1SearchFrame(s.player, "head"));
	s.size = 40.0f;
	if (zoom == "bust")
	{
		target = VAdd(target, VGet(0.0f, -12.0f, 0.0f));
		s.size = 80.0f;
	}
	else if (zoom == "body")
	{
		target = MV1GetFramePosition(s.player, MV1SearchFrame(s.player, "pelvis"));
		s.size = 230.0f;
	}
	else
	{
		target = VAdd(target, VGet(0.0f, 6.0f, 0.0f));
	}
	s.target = target;
	const VECTOR dir = VGet(sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch));
	s.eye = VAdd(target, VScale(dir, 1000.0f));
	Capture(s, out + "\\" + name + ".png");

	//目と頭の画面の位置(アイコンで目を光らせる用)
	FILE* fp = fopen((out + "\\" + name + ".txt").c_str(), "w");
	const char* frames[] = {"cng_eye_l", "cng_eye_r", "head"};
	for (const char* f : frames)
	{
		const VECTOR p = ConvWorldPosToScreenPos(MV1GetFramePosition(s.player, MV1SearchFrame(s.player, f)));
		fprintf(fp, "%s %.1f %.1f %.4f\n", f, p.x, p.y, p.z);
	}
	fclose(fp);
	DxLib_End();
	return 0;
}
