// ハンマーを持たせて撮る(上段: 斜め前、下段: 横)。床より上だけ見えるように床の板も描く
// holdshot.exe 体.mv1 ハンマー.mv1 出力.png アニメ名 コマ1 コマ2 ...(6個)
#include "DxLib.h"
#include <cmath>
#include <cstdlib>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	const int W = 240, H = 240, N = 6;
	ChangeWindowMode(TRUE); SetGraphMode(W * N, H * 2, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	const int body = MV1LoadModel(__argv[1]), ham = MV1LoadModel(__argv[2]);
	const int hand = MV1SearchFrame(body, "DEF-hand.R"), hips = MV1SearchFrame(body, "DEF-spine");
	SetGlobalAmbientLight(GetColorF(0.75f, 0.75f, 0.75f, 1.0f));
	SetDrawScreen(DX_SCREEN_BACK); SetBackgroundColor(75, 75, 90); ClearDrawScreen();
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	const int at = MV1AttachAnim(body, MV1GetAnimIndex(body, __argv[4]), -1, FALSE);
	const VECTOR dirs[2] = { VGet(0.8f, 0.22f, -1.0f), VGet(1.0f, 0.15f, 0.1f) };
	for (int i = 0; i < N; ++i)
	{
		MV1SetAttachAnimTime(body, at, (float)atoi(__argv[5 + i]));
		MV1SetMatrix(ham, MV1GetFrameLocalWorldMatrix(body, hand));
		VECTOR target = MV1GetFramePosition(body, hips); target.y = 125.0f;
		for (int d = 0; d < 2; ++d)
		{
			SetDrawArea(W * i, H * d, W * (i + 1), H * (d + 1));
			SetCameraScreenCenter(W * i + W * 0.5f, H * d + H * 0.5f);
			SetupCamera_Perspective(2.0f * atanf(tanf(0.366f) * 2.0f));
			SetCameraNearFar(10.0f, 5000.0f);
			SetCameraPositionAndTarget_UpVecY(VAdd(target, VScale(VNorm(dirs[d]), 620.0f)), target);
			const unsigned int col = GetColor(50, 50, 60);
			DrawTriangle3D(VGet(-600, 0, -600), VGet(-600, 0, 600), VGet(600, 0, 600), col, TRUE);
			DrawTriangle3D(VGet(-600, 0, -600), VGet(600, 0, 600), VGet(600, 0, -600), col, TRUE);
			MV1DrawModel(body); MV1DrawModel(ham);
		}
	}
	SetDrawArea(0, 0, W * N, H * 2);
	DrawString(4, 4, __argv[4], GetColor(255, 255, 255));
	SaveDrawScreenToPNG(0, 0, W * N, H * 2, __argv[3]);
	DxLib_End(); return 0;
}
