// プレイヤーに刀と房飾りを持たせてアニメを1フレームずつ流し、房の揺れを並べて撮る
// 揺れの計算は ゲームの PlayerWeapon::DrawCharm と同じ
// charmshot.exe 出力.png Player03.mv1 刀.mv1 房飾り.mv1 アニメ名 フレーム数 枚数 [アニメの速さ] [カメラの向き side/front] [距離]
#include "DxLib.h"
#include <cstdlib>
#include <cstring>
#include <cfloat>
#include <cmath>

static const float kScale = 0.6f;
static const float kCordLen = 11.6f, kTasselLen = 10.0f, kGravity = 0.3f, kDamping = 0.9f;

static MATRIX WeaponMat(int model, int hand)
{
	MATRIX rot = MGetRotX(90.0f * DX_PI_F / 180.0f);
	rot = MMult(rot, MGetRotY(90.0f * DX_PI_F / 180.0f + DX_PI_F / 2));
	rot = MMult(rot, MGetRotZ(0.0f - DX_PI_F / 2));
	return MMult(MMult(MGetScale(VGet(kScale, kScale, kScale)), rot), MV1GetFrameLocalWorldMatrix(model, hand));
}
static MATRIX RotBetween(VECTOR from, VECTOR to)
{
	if (VDot(from, to) < -0.999f)
	{
		VECTOR axis = VCross(from, VGet(1, 0, 0));
		if (VSize(axis) < 0.001f) axis = VCross(from, VGet(0, 0, 1));
		return MGetRotAxis(VNorm(axis), DX_PI_F);
	}
	return MGetRotVec2(from, to);
}
static VECTOR DirOr(VECTOR v, VECTOR o) { return VSize(v) < 0.0001f ? o : VNorm(v); }

struct Charm
{
	int h, tasselFrame; VECTOR tasselPos, mid, midPrev, tip, tipPrev; bool init = false;
	void Update(const MATRIX& weaponMat, VECTOR pommelLocal, VECTOR tipLocal)
	{
		const VECTOR attach = VTransform(pommelLocal, weaponMat), down = VGet(0, -1, 0);
		const float cordLen = kCordLen * kScale, tasselLen = kTasselLen * kScale;
		if (!init) { mid = VAdd(attach, VScale(down, cordLen)); tip = VAdd(mid, VScale(down, tasselLen)); midPrev = mid; tipPrev = tip; init = true; }
		const VECTOR g = VScale(down, kGravity);
		const VECTOR mv = VScale(VSub(mid, midPrev), kDamping), tv = VScale(VSub(tip, tipPrev), kDamping);
		midPrev = mid; tipPrev = tip;
		mid = VAdd(VAdd(mid, mv), g); tip = VAdd(VAdd(tip, tv), g);
		const VECTOR cordDir = DirOr(VSub(mid, attach), down);
		mid = VAdd(attach, VScale(cordDir, cordLen));
		const VECTOR tasselDir = DirOr(VSub(tip, mid), down);
		tip = VAdd(mid, VScale(tasselDir, tasselLen));
		const VECTOR pdl = DirOr(VScale(tipLocal, -1.0f), down);
		const VECTOR pd = DirOr(VTransformSR(pdl, weaponMat), down);
		MATRIX wr = weaponMat; wr.m[3][0] = wr.m[3][1] = wr.m[3][2] = 0.0f;
		MATRIX mat = RotBetween(down, pdl);
		mat = MMult(mat, wr);
		mat = MMult(mat, RotBetween(pd, cordDir));
		mat = MMult(mat, MGetTranslate(attach));
		MV1SetMatrix(h, mat);
		if (tasselFrame >= 0)
		{
			const VECTOR ld = DirOr(VTransformSR(tasselDir, MInverse(mat)), down);
			MV1SetFrameUserLocalMatrix(h, tasselFrame, MMult(RotBetween(down, ld), MGetTranslate(tasselPos)));
		}
	}
};

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	const int frames = atoi(__argv[6]), count = atoi(__argv[7]);
	const float speed = __argc > 8 ? (float)atof(__argv[8]) : 1.0f;
	const bool front = __argc > 9 && strcmp(__argv[9], "front") == 0;
	const float zoom = __argc > 10 ? (float)atof(__argv[10]) : 1.0f;//カメラの距離(1=柄頭の寄り、4=全身)
	const int W = 260, H = 340;
	ChangeWindowMode(TRUE); SetGraphMode(W * count, H, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	SetDrawScreen(DX_SCREEN_BACK);
	DrawBox(0, 0, W * count, H, GetColor(40, 38, 46), TRUE);
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	SetGlobalAmbientLight(GetColorF(0.35f, 0.35f, 0.35f, 1.0f));
	const int player = MV1LoadModel(__argv[2]);
	const int sword = MV1LoadModel(__argv[3]);
	Charm c;
	c.h = MV1LoadModel(__argv[4]);
	c.tasselFrame = MV1SearchFrame(c.h, "CharmTassel");
	const MATRIX tl = MV1GetFrameLocalMatrix(c.h, c.tasselFrame);
	c.tasselPos = VGet(tl.m[3][0], tl.m[3][1], tl.m[3][2]);
	const VECTOR tipLocal = VGet(0, 160.76f, 0), pommelLocal = VGet(0, -23.19f, 0);//katana_blend
	const int hand = MV1SearchFrame(player, "hand_r");
	const int pelvis = MV1SearchFrame(player, "pelvis");
	const int a = MV1GetAnimIndex(player, __argv[5]);
	const int at = MV1AttachAnim(player, a, -1, FALSE);
	const float len = MV1GetAnimTotalTime(player, a);
	const int preRoll = 60;
	int shot = 0;
	for (int f = -preRoll; f < frames && shot < count; ++f)
	{
		float t = 0.0f;
		if (f > 0) t = fmodf(f * speed, len);
		MV1SetAttachAnimTime(player, at, t);
		MV1RefreshCollInfo(player);
		const MATRIX wm = WeaponMat(player, hand);
		c.Update(wm, pommelLocal, tipLocal);
		if (f < 0 || f != frames * shot / count) continue;
		const VECTOR hips = MV1GetFramePosition(player, pelvis);
		VECTOR target = VAdd(VTransform(pommelLocal, wm), VGet(0, -12, 0));
		if (zoom > 1.5f) target = VAdd(VScale(VAdd(VTransform(pommelLocal, wm), hips), 0.5f), VGet(0, -10, 0));
		VECTOR dir = VGet(1.0f, 0.15f, 0.0f);
		if (front) dir = VGet(0.0f, 0.15f, -1.0f);
		SetDrawArea(W * shot, 0, W * (shot + 1), H);
		SetCameraScreenCenter(W * shot + W * 0.5f, H * 0.5f);
		SetupCamera_Perspective(0.9f);
		SetCameraNearFar(10, 5000);
		SetCameraPositionAndTarget_UpVecY(VAdd(target, VScale(VNorm(dir), 70.0f * zoom)), target);
		MV1DrawModel(player);
		MV1SetMatrix(sword, wm);
		MV1DrawModel(sword);
		MV1DrawModel(c.h);
		DrawFormatString(W * shot + 4, 4, GetColor(255, 255, 0), "%dF", f);
		++shot;
	}
	SetDrawArea(0, 0, W * count, H);
	SaveDrawScreenToPNG(0, 0, W * count, H, __argv[1]);
	DxLib_End();
	return 0;
}
