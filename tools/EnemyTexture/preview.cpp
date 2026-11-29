// テクスチャを差し替えたモデルを並べて撮る(列=画像、行=前・横・後ろ)
// preview.exe 出力.png モデル アニメ名 画像...
#include "DxLib.h"
#include <cmath>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	const int count = __argc - 4;
	const int W = 360, H = 480, R = 3;
	ChangeWindowMode(TRUE); SetGraphMode(W * count, H * R, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	SetDrawScreen(DX_SCREEN_BACK);
	DrawBox(0, 0, W * count, H * R, GetColor(45, 45, 55), TRUE);
	SetGlobalAmbientLight(GetColorF(0.55f, 0.55f, 0.55f, 1.0f));
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	const int h = MV1LoadModel(__argv[2]);
	const int anim = MV1GetAnimIndex(h, __argv[3]);
	if (anim >= 0) MV1SetAttachAnimTime(h, MV1AttachAnim(h, anim, -1, FALSE), 0.0f);
	const VECTOR dirs[R] = { VGet(0.3f, 0.1f, -1.0f), VGet(1.0f, 0.05f, 0.0f), VGet(-0.3f, 0.1f, 1.0f) };
	for (int i = 0; i < count; ++i)
	{
		const int g = LoadGraph(__argv[4 + i]);
		for (int t = 0; t < MV1GetTextureNum(h); ++t) MV1SetTextureGraphHandle(h, t, g, FALSE);
		for (int d = 0; d < R; ++d)
		{
			SetDrawArea(W * i, H * d, W * (i + 1), H * (d + 1));
			SetCameraScreenCenter(W * i + W * 0.5f, H * d + H * 0.5f);
			const VECTOR target = VGet(0, 95, 0);
			SetupCamera_Perspective(2.0f * atanf(tanf(0.33f) * R));//1マスの縦の画角が0.66になるように
			SetCameraNearFar(10, 2000);
			SetCameraPositionAndTarget_UpVecY(VAdd(target, VScale(VNorm(dirs[d]), 215)), target);
			MV1DrawModel(h);
		}
	}
	SetDrawArea(0, 0, W * count, H * R);
	SaveDrawScreenToPNG(0, 0, W * count, H * R, __argv[1]);
	DxLib_End();
	return 0;
}
