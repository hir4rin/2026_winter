// mv1 を OBJ(位置・法線・UV)に書き出す。アニメ無しの姿勢
// objexport.exe モデル 出力.obj
#include "DxLib.h"
#include <cstdio>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(320, 240, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (DxLib_Init() == -1) return 1;
	const int h = MV1LoadModel(__argv[1]);
	MV1SetupReferenceMesh(h, -1, TRUE);
	const MV1_REF_POLYGONLIST ref = MV1GetReferenceMesh(h, -1, TRUE);
	FILE* fp = nullptr;
	fopen_s(&fp, __argv[2], "w");
	for (int i = 0; i < ref.VertexNum; ++i)
	{
		const MV1_REF_VERTEX& v = ref.Vertexs[i];
		fprintf(fp, "v %f %f %f\n", -v.Position.x / 100.0f, v.Position.y / 100.0f, v.Position.z / 100.0f);
		fprintf(fp, "vn %f %f %f\n", -v.Normal.x, v.Normal.y, v.Normal.z);
		fprintf(fp, "vt %f %f\n", v.TexCoord[0].u, 1.0f - v.TexCoord[0].v);
	}
	for (int i = 0; i < ref.PolygonNum; ++i)
	{
		const MV1_REF_POLYGON& p = ref.Polygons[i];
		// X を反転したので並びも逆にする
		const int a = p.VIndex[0] + 1, b = p.VIndex[2] + 1, c = p.VIndex[1] + 1;
		fprintf(fp, "f %d/%d/%d %d/%d/%d %d/%d/%d\n", a, a, a, b, b, b, c, c, c);
	}
	fclose(fp);
	DxLib_End();
	return 0;
}
