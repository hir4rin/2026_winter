// mv1 のマテリアルとテクスチャを書き出す
// texdump.exe ログ 出力フォルダ モデル...
#include "DxLib.h"
#include <cstdio>
#include <string>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(320, 240, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	FILE* log = nullptr;
	fopen_s(&log, __argv[1], "w");
	for (int i = 3; i < __argc; ++i)
	{
		const int h = MV1LoadModel(__argv[i]);
		fprintf(log, "== %s h=%d mats=%d texs=%d\n", __argv[i], h, MV1GetMaterialNum(h), MV1GetTextureNum(h));
		for (int m = 0; m < MV1GetMaterialNum(h); ++m)
		{
			const COLOR_F d = MV1GetMaterialDifColor(h, m);
			fprintf(log, "  M%d %s dif=%d spc=%d nrm=%d col=%.2f,%.2f,%.2f\n", m, MV1GetMaterialName(h, m),
				MV1GetMaterialDifMapTexture(h, m), MV1GetMaterialSpcMapTexture(h, m), MV1GetMaterialNormalMapTexture(h, m), d.r, d.g, d.b);
		}
		for (int t = 0; t < MV1GetTextureNum(h); ++t)
		{
			const int g = MV1GetTextureGraphHandle(h, t);
			int w = 0, hh = 0; GetGraphSize(g, &w, &hh);
			fprintf(log, "  T%d %s col=%s %dx%d\n", t, MV1GetTextureName(h, t), MV1GetTextureColorFilePath(h, t), w, hh);
			// 画面に描いて保存
			const int scr = MakeScreen(w, hh, TRUE);
			SetDrawScreen(scr); ClearDrawScreen(); DrawGraph(0, 0, g, TRUE);
			char path[512]; sprintf_s(path, "%s\\m%d_t%d.png", __argv[2], i - 3, t);
			SaveDrawScreenToPNG(0, 0, w, hh, path);
			DeleteGraph(scr);
		}
	}
	fclose(log);
	DxLib_End();
	return 0;
}
