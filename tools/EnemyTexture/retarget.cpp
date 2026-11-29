// mv1 のテクスチャのうち、ファイル名に「探す文字」を含むものの画像を替えて保存する
// retarget.exe 元.mv1 出力.mv1 新しい画像 探す文字 ログ
// 元の mv1 は出力と同じフォルダに置くこと(画像のパスは mv1 のフォルダからの相対で保存されるため)
#include "DxLib.h"
#include <cstdio>
#include <cstring>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(320, 240, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	FILE* log = nullptr;
	fopen_s(&log, __argv[5], "w");
	const int h = MV1LoadModel(__argv[1]);
	fprintf(log, "load=%d mats=%d texs=%d anims=%d\n", h, MV1GetMaterialNum(h), MV1GetTextureNum(h), MV1GetAnimNum(h));
	for (int t = 0; t < MV1GetTextureNum(h); ++t)
	{
		const bool hit = strstr(MV1GetTextureColorFilePath(h, t), __argv[4]) != nullptr;
		fprintf(log, "  T%d %s %s\n", t, MV1GetTextureColorFilePath(h, t), hit ? "-> new" : "");
		if (hit) MV1SetTextureColorFilePath(h, t, __argv[3]);
	}
	//圧縮しない(今の敵のモデルと同じ)
	const int ret = MV1SaveModelToMV1File(h, __argv[2], MV1_SAVETYPE_NORMAL, -1, TRUE, FALSE, FALSE, FALSE, FALSE);
	MV1DeleteModel(h);
	const int r = MV1LoadModel(__argv[2]);
	fprintf(log, "save=%d reload=%d mats=%d texs=%d anims=%d\n", ret, r, MV1GetMaterialNum(r), MV1GetTextureNum(r), MV1GetAnimNum(r));
	for (int t = 0; t < MV1GetTextureNum(r); ++t)
	{
		int w = 0, hh = 0; GetGraphSize(MV1GetTextureGraphHandle(r, t), &w, &hh);
		fprintf(log, "  T%d %s %dx%d\n", t, MV1GetTextureColorFilePath(r, t), w, hh);
	}
	fclose(log);
	DxLib_End();
	return 0;
}
