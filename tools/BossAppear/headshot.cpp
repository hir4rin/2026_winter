// ボスの頭を正面から大きく撮る(目の位置を決める)
// headshot.exe 出力.png ログ モデル アニメ名 時間 [目のX Y Z(head の骨から見た位置・モデルの単位。Zが左右)]
// 立ち(Idle3)の head の骨は X≒上・Y≒後ろ・Z≒横。正面(-Z)から撮る
#include "DxLib.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	const int W = 500, H = 500, C = 3;
	ChangeWindowMode(TRUE); SetGraphMode(W * C, H, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	SetDrawScreen(DX_SCREEN_BACK);
	ClearDrawScreen(); DrawBox(0, 0, W * C, H, GetColor(60, 60, 75), TRUE);
	SetGlobalAmbientLight(GetColorF(0.4f, 0.4f, 0.4f, 1.0f));
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	FILE* log = nullptr; fopen_s(&log, __argv[2], "w");
	const int h = MV1LoadModel(__argv[3]);
	const int anim = MV1GetAnimIndex(h, __argv[4]);
	if (anim < 0) return 2;
	const int at = MV1AttachAnim(h, anim, -1, FALSE);
	MV1SetAttachAnimTime(h, at, static_cast<float>(atof(__argv[5])));
	MV1RefreshCollInfo(h);
	const int head = MV1SearchFrame(h, "head");
	const MATRIX m = MV1GetFrameLocalWorldMatrix(h, head);
	const VECTOR hp = VTransform(VGet(0, 0, 0), m);
	fprintf(log, "head pos=%.1f,%.1f,%.1f\n", hp.x, hp.y, hp.z);
	fprintf(log, "axisX=%.3f,%.3f,%.3f axisY=%.3f,%.3f,%.3f axisZ=%.3f,%.3f,%.3f\n", m.m[0][0], m.m[0][1], m.m[0][2], m.m[1][0], m.m[1][1], m.m[1][2], m.m[2][0], m.m[2][1], m.m[2][2]);
	VECTOR eyes[2] = {};
	const bool hasEye = __argc >= 9;
	if (hasEye)
	{
		const float x = static_cast<float>(atof(__argv[6])), y = static_cast<float>(atof(__argv[7])), z = static_cast<float>(atof(__argv[8]));
		//head の骨から見た位置(骨のZが左右なので、Zを反転させてもう片方の目)
		eyes[0] = VTransform(VGet(x, y, z), m);
		eyes[1] = VTransform(VGet(x, y, -z), m);
		fprintf(log, "eyeL=%.1f,%.1f,%.1f eyeR=%.1f,%.1f,%.1f\n", eyes[0].x, eyes[0].y, eyes[0].z, eyes[1].x, eyes[1].y, eyes[1].z);
	}
	const VECTOR dirs[C] = { VGet(0.0f, 0.0f, -1.0f), VGet(-0.7f, 0.0f, -0.7f), VGet(0.0f, -0.5f, -1.0f) };
	const float dists[C] = { 90.0f, 90.0f, 160.0f };
	for (int i = 0; i < C; ++i)
	{
		SetDrawArea(W * i, 0, W * (i + 1), H);
		SetCameraScreenCenter(W * i + W * 0.5f, H * 0.5f);
		SetupCamera_Perspective(0.8f);
		SetCameraNearFar(1, 2000);
		const VECTOR look = VAdd(hp, VGet(0, -20, 0));//目のあたり
		SetCameraPositionAndTarget_UpVecY(VAdd(look, VScale(VNorm(dirs[i]), dists[i])), look);
		MV1DrawModel(h);
		SetUseZBuffer3D(FALSE);
		DrawSphere3D(hp, 0.8f, 8, GetColor(0, 255, 0), GetColor(0, 255, 0), TRUE);
		if (hasEye) for (auto& e : eyes) DrawSphere3D(e, 1.2f, 8, GetColor(255, 0, 0), GetColor(255, 0, 0), TRUE);
		SetUseZBuffer3D(TRUE);
	}
	SetDrawArea(0, 0, W * C, H);
	SaveDrawScreenToPNG(0, 0, W * C, H, __argv[1]);
	fclose(log);
	DxLib_End();
	return 0;
}
