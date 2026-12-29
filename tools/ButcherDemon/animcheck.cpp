// アニメごとに、最後の1コマで手が飛ぶ量・一番低い骨とその高さを出す
// animcheck.exe ログ モデル 腰の骨 右手の骨
#include "DxLib.h"
#include <cstdio>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(320, 240, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	FILE* log = nullptr; fopen_s(&log, __argv[1], "w");
	const int h = MV1LoadModel(__argv[2]);
	const int hips = MV1SearchFrame(h, __argv[3]), hand = MV1SearchFrame(h, __argv[4]);
	for (int a = 0; a < MV1GetAnimNum(h); ++a)
	{
		const int at = MV1AttachAnim(h, a, -1, FALSE);
		const int len = (int)MV1GetAttachAnimTotalTime(h, at);
		VECTOR prev = VGet(0, 0, 0); float last = 0, inner = 0, minY = 1e9f; int low = -1, lowF = 0;
		for (int f = 0; f <= len; ++f)
		{
			MV1SetAttachAnimTime(h, at, (float)f);
			const VECTOR p = VSub(MV1GetFramePosition(h, hand), MV1GetFramePosition(h, hips));
			const float d = f ? VSize(VSub(p, prev)) : 0.0f;
			if (f == len) last = d; else if (d > inner) inner = d;
			prev = p;
			for (int i = hips; i < MV1GetFrameNum(h); ++i) { const float y = MV1GetFramePosition(h, i).y; if (y < minY) { minY = y; low = i; lowF = f; } }
		}
		MV1DetachAnim(h, at);
		fprintf(log, "%-56s last=%4.0f inner=%4.0f low=%4.0f %s @%d/%d\n", MV1GetAnimName(h, a), last, inner, minY, MV1GetFrameName(h, low), lowF, len);
	}
	fclose(log); DxLib_End(); return 0;
}
