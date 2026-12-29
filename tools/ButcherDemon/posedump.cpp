// 全アニメの骨の位置(腰から見た位置)を書き出す。Unity で同じ形に書き出したものと比べる用(Unity とは X・Z の符号が逆)
// posedump.exe 出力.csv モデル 間隔(フレーム)
#include "DxLib.h"
#include <cstdio>
#include <cstdlib>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(320, 240, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	FILE* out = nullptr; fopen_s(&out, __argv[1], "w");
	const int h = MV1LoadModel(__argv[2]), step = atoi(__argv[3]);
	const int hips = MV1SearchFrame(h, "DEF-spine");
	for (int a = 0; a < MV1GetAnimNum(h); ++a)
	{
		const int at = MV1AttachAnim(h, a, -1, FALSE);
		const int len = (int)MV1GetAttachAnimTotalTime(h, at);
		for (int f = 0; f <= len; f += step)
		{
			MV1SetAttachAnimTime(h, at, (float)f);
			const VECTOR o = MV1GetFramePosition(h, hips);
			for (int i = hips; i < MV1GetFrameNum(h); ++i)
			{
				const VECTOR p = MV1GetFramePosition(h, i);
				fprintf(out, "%s|%d|%s,%.2f,%.2f,%.2f\n", MV1GetAnimName(h, a), f, MV1GetFrameName(h, i), p.x - o.x, p.y, p.z - o.z);
			}
		}
		MV1DetachAnim(h, at);
	}
	fclose(out); DxLib_End(); return 0;
}
