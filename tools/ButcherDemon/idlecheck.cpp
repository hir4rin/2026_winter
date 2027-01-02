// 待機の動く量を比べる(Idle3 と Butcher_Idle)。骨ごとの動く幅(cm)・つなぎ目・足のずれ
// idlecheck.exe ログ モデル 出力.png
#include "DxLib.h"
#include <cstdio>
#include <cmath>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	const int W = 260, H = 330, N = 7;
	ChangeWindowMode(TRUE); SetGraphMode(W * N, H * 2, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	FILE* log = nullptr; fopen_s(&log, __argv[1], "w");
	const int h = MV1LoadModel(__argv[2]);
	const char* bones[] = { "DEF-spine", "DEF-spine.003", "DEF-shoulder.L", "DEF-spine.006", "DEF-hand.L", "DEF-hand.R", "DEF-foot.L", "DEF-foot.R" };
	const char* anims[] = { "Idle3", "Butcher_Idle" };
	SetGlobalAmbientLight(GetColorF(0.75f, 0.75f, 0.75f, 1.0f));
	SetBackgroundColor(75, 75, 90); SetDrawScreen(DX_SCREEN_BACK); ClearDrawScreen();
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	VECTOR base[2][8];
	for (int a = 0; a < 2; ++a)
	{
		const int index = MV1GetAnimIndex(h, anims[a]);
		if (index < 0) { fprintf(log, "%s none\n", anims[a]); continue; }
		const int at = MV1AttachAnim(h, index, -1, FALSE);
		const int len = (int)MV1GetAttachAnimTotalTime(h, at);
		fprintf(log, "%s len=%d\n", anims[a], len);
		for (int b = 0; b < 8; ++b)
		{
			const int f = MV1SearchFrame(h, bones[b]);
			VECTOR lo = VGet(1e9f, 1e9f, 1e9f), hi = VGet(-1e9f, -1e9f, -1e9f), prev{}, first{}, last{};
			float step = 0.0f; VECTOR sum = VGet(0, 0, 0);
			for (int t = 0; t <= len; ++t)
			{
				MV1SetAttachAnimTime(h, at, (float)t);
				const VECTOR p = MV1GetFramePosition(h, f);
				lo = VGet(min(lo.x, p.x), min(lo.y, p.y), min(lo.z, p.z)); hi = VGet(max(hi.x, p.x), max(hi.y, p.y), max(hi.z, p.z));
				if (t > 0) step = max(step, VSize(VSub(p, prev)));
				if (t == 0) first = p;
				prev = last = p; sum = VAdd(sum, p);
			}
			base[a][b] = VScale(sum, 1.0f / (len + 1));
			fprintf(log, "  %-16s range=(%5.1f %5.1f %5.1f) maxStep=%.2f seam=%.3f", bones[b], hi.x - lo.x, hi.y - lo.y, hi.z - lo.z, step, VSize(VSub(first, last)));
			if (a == 1) fprintf(log, " meanDiff=%.2f", VSize(VSub(base[1][b], base[0][b])));
			fprintf(log, "\n");
		}
		for (int i = 0; i < N; ++i)
		{
			MV1SetAttachAnimTime(h, at, (float)(i * 9));
			SetDrawArea(W * i, H * a, W * (i + 1), H * (a + 1));
			SetCameraScreenCenter(W * i + W * 0.5f, H * a + H * 0.5f);
			SetupCamera_Perspective(0.6f); SetCameraNearFar(10.0f, 5000.0f);
			SetCameraPositionAndTarget_UpVecY(VGet(480.0f, 190.0f, -900.0f), VGet(0.0f, 130.0f, 0.0f));
			MV1DrawModel(h);
			DrawFormatString(W * i + 4, H * a + 4, GetColor(255, 255, 255), "%s %d", anims[a], i * 9);
		}
		MV1DetachAnim(h, at);
	}
	SaveDrawScreenToPNG(0, 0, W * N, H * 2, __argv[3]);
	fclose(log); DxLib_End(); return 0;
}
