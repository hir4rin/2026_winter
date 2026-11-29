// Enemy.mv1 のフレーム・メッシュ・テクスチャ、剣のメッシュがついてくる骨を調べる
#include "DxLib.h"
#include <cstdio>
#include <vector>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(320, 240, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (__argc < 4 || DxLib_Init() == -1) return 1;
	FILE* log = nullptr; fopen_s(&log, __argv[3], "w");
	int h = MV1LoadModel(__argv[1]);
	fprintf(log, "load %d frames %d meshes %d mats %d tex %d\n", h, MV1GetFrameNum(h), MV1GetMeshNum(h), MV1GetMaterialNum(h), MV1GetTextureNum(h));
	for (int i = 0; i < MV1GetFrameNum(h); ++i)
	{
		VECTOR p = MV1GetFramePosition(h, i);
		fprintf(log, "frame %d %s parent %d meshes %d pos(%.1f %.1f %.1f)\n", i, MV1GetFrameName(h, i), MV1GetFrameParent(h, i), MV1GetFrameMeshNum(h, i), p.x, p.y, p.z);
	}
	for (int t = 0; t < MV1GetTextureNum(h); ++t) fprintf(log, "tex %d %s\n", t, MV1GetTextureColorFilePath(h, t));
	for (int m = 0; m < MV1GetMaterialNum(h); ++m) fprintf(log, "mat %d %s dif tex %d\n", m, MV1GetMaterialName(h, m), MV1GetMaterialDifMapTexture(h, m));
	const int mf = MV1SearchFrame(h, __argv[2]);
	MV1SetupReferenceMesh(h, mf, TRUE);
	MV1_REF_POLYGONLIST r0 = MV1GetReferenceMesh(h, mf, TRUE);
	std::vector<VECTOR> v0(r0.VertexNum);
	for (int v = 0; v < r0.VertexNum; ++v) v0[v] = r0.Vertexs[v].Position;
	fprintf(log, "meshFrame %d verts %d polys %d min(%.1f %.1f %.1f) max(%.1f %.1f %.1f)\n", mf, r0.VertexNum, r0.PolygonNum, r0.MinPosition.x, r0.MinPosition.y, r0.MinPosition.z, r0.MaxPosition.x, r0.MaxPosition.y, r0.MaxPosition.z);
	for (int b = 0; b < MV1GetFrameNum(h); ++b)
	{
		VECTOR a = MV1GetFramePosition(h, b);
		MV1SetFrameUserLocalMatrix(h, b, MMult(MV1GetFrameBaseLocalMatrix(h, b), MGetTranslate(VGet(3, 4, 5))));
		VECTOR d = VSub(MV1GetFramePosition(h, b), a);
		MV1RefreshReferenceMesh(h, mf, TRUE);
		MV1_REF_POLYGONLIST r1 = MV1GetReferenceMesh(h, mf, TRUE);
		float mn = 1e9f, mx = -1e9f, sum = 0;
		for (int v = 0; v < r0.VertexNum; ++v) { float f = VDot(VSub(r1.Vertexs[v].Position, v0[v]), d) / VDot(d, d); mn = min(mn, f); mx = max(mx, f); sum += f; }
		MV1ResetFrameUserLocalMatrix(h, b);
		if (mx > 0.01f) fprintf(log, "follow bone %d %s min %.3f max %.3f avg %.3f\n", b, MV1GetFrameName(h, b), mn, mx, sum / r0.VertexNum);
	}
	fclose(log); DxLib_End(); return 0;
}
