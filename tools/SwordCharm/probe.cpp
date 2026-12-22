// 刀のモデルの外形を測る(Y を長さとして、柄のあたりの断面の幅を書き出す)
// 使い方: probe.exe モデル.mv1 → probe_log.txt
#include "DxLib.h"
#include <cstdio>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(320, 240, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	FILE* log = nullptr; fopen_s(&log, "probe_log.txt", "w");
	int h = MV1LoadModel(__argv[1]);
	MV1SetupReferenceMesh(h, -1, TRUE);
	MV1_REF_POLYGONLIST ref = MV1GetReferenceMesh(h, -1, TRUE);
	fprintf(log, "frames=%d meshes=%d polys=%d min=(%.2f %.2f %.2f) max=(%.2f %.2f %.2f)\n", MV1GetFrameNum(h), MV1GetMeshNum(h), ref.PolygonNum,
		ref.MinPosition.x, ref.MinPosition.y, ref.MinPosition.z, ref.MaxPosition.x, ref.MaxPosition.y, ref.MaxPosition.z);
	const int N = 50; const float y0 = -24.0f, step = 1.0f;
	float mn[N][2], mx[N][2];
	for (int i = 0; i < N; ++i) { mn[i][0] = mn[i][1] = 1e9f; mx[i][0] = mx[i][1] = -1e9f; }
	for (int p = 0; p < ref.PolygonNum; ++p) for (int k = 0; k < 3; ++k)
	{
		VECTOR v = ref.Vertexs[ref.Polygons[p].VIndex[k]].Position;
		int i = (int)((v.y - y0) / step);
		if (i < 0 || i >= N) continue;
		if (v.x < mn[i][0]) mn[i][0] = v.x;
		if (v.x > mx[i][0]) mx[i][0] = v.x;
		if (v.z < mn[i][1]) mn[i][1] = v.z;
		if (v.z > mx[i][1]) mx[i][1] = v.z;
	}
	for (int i = 0; i < N; ++i) fprintf(log, "y=%.1f x[%.2f %.2f] z[%.2f %.2f]\n", y0 + i * step, mn[i][0], mx[i][0], mn[i][1], mx[i][1]);
	fclose(log); DxLib_End(); return 0;
}
