// Unity で書き出した石のハンマーの頂点(体の Idle3 の0コマ目、腰から見た位置)を、右手の骨から見た位置に直して mv1 にする
// hammer.exe 頂点.txt テクスチャ.png 体.mv1 出力フォルダ 比べる位置.txt ログ
// 出来た mv1 は、右手の骨(DEF-hand.R)の行列をそのまま入れれば正しく持つ
#include "DxLib.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

struct Vert { VECTOR p, n; float u, v; };

static VECTOR HipXZ(int body)
{
	VECTOR hip = MV1GetFramePosition(body, MV1SearchFrame(body, "DEF-spine"));
	hip.y = 0.0f;
	return hip;
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(320, 240, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (__argc < 7 || DxLib_Init() == -1) return 1;
	FILE* log = nullptr; fopen_s(&log, __argv[6], "w");
	const std::string outDir = std::string(__argv[4]) + "/";
	const int body = MV1LoadModel(__argv[3]);
	const int hand = MV1SearchFrame(body, "DEF-hand.R");
	const int at = MV1AttachAnim(body, MV1GetAnimIndex(body, "Idle3"), -1, FALSE);
	MV1SetAttachAnimTime(body, at, 0.0f);
	const VECTOR hip = HipXZ(body);
	const MATRIX inv = MInverse(MV1GetFrameLocalWorldMatrix(body, hand));

	FILE* in = nullptr; fopen_s(&in, __argv[1], "r");
	int vn = 0, tn = 0; fscanf_s(in, "%d %d", &vn, &tn);
	std::vector<Vert> v(vn);
	for (Vert& a : v)
	{
		fscanf_s(in, "%f %f %f %f %f %f %f %f", &a.p.x, &a.p.y, &a.p.z, &a.n.x, &a.n.y, &a.n.z, &a.u, &a.v);
		a.p = VTransform(VAdd(a.p, hip), inv);
		a.n = VNorm(VTransformSR(a.n, inv));
	}
	std::vector<int> t(tn * 3);
	for (int& i : t) fscanf_s(in, "%d", &i);
	fclose(in);
	MV1DetachAnim(body, at);

	CopyFileA(__argv[2], (outDir + "Texture/StoneHammer_BaseColor.png").c_str(), FALSE);
	FILE* x = nullptr; fopen_s(&x, (outDir + "_hammer.x").c_str(), "w");
	fprintf(x, "xof 0303txt 0032\nMaterial M0 {\n 1.0;1.0;1.0;1.0;;\n 10.0;\n 0.0;0.0;0.0;;\n 0.0;0.0;0.0;;\n TextureFilename { \"Texture/StoneHammer_BaseColor.png\"; }\n}\n");
	fprintf(x, "Frame StoneHammer {\n FrameTransformMatrix { 1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1;; }\n Mesh HammerMesh {\n %d;\n", vn);
	for (int i = 0; i < vn; ++i) fprintf(x, "%.4f;%.4f;%.4f;%s\n", v[i].p.x, v[i].p.y, v[i].p.z, i + 1 < vn ? "," : ";");
	const auto faces = [&]() { fprintf(x, "%d;\n", tn); for (int i = 0; i < tn; ++i) fprintf(x, "3;%d,%d,%d;%s\n", t[i * 3], t[i * 3 + 1], t[i * 3 + 2], i + 1 < tn ? "," : ";"); };
	faces();
	fprintf(x, " MeshNormals {\n %d;\n", vn);
	for (int i = 0; i < vn; ++i) fprintf(x, "%.4f;%.4f;%.4f;%s\n", v[i].n.x, v[i].n.y, v[i].n.z, i + 1 < vn ? "," : ";");
	faces();
	fprintf(x, " }\n MeshTextureCoords {\n %d;\n", vn);
	for (int i = 0; i < vn; ++i) fprintf(x, "%.5f;%.5f;%s\n", v[i].u, v[i].v, i + 1 < vn ? "," : ";");
	fprintf(x, " }\n MeshMaterialList {\n 1;\n %d;\n", tn);
	for (int i = 0; i < tn; ++i) fprintf(x, "0%s\n", i + 1 < tn ? "," : ";");
	fprintf(x, " {M0}\n }\n }\n}\n");
	fclose(x);

	SetCurrentDirectoryA(outDir.c_str());
	int h = MV1LoadModel("_hammer.x");
	for (int i = 0; i < MV1GetMaterialNum(h); ++i)
	{
		MV1SetMaterialDifColor(h, i, GetColorF(0.1f, 0.1f, 0.1f, 1.0f));
		MV1SetMaterialSpcColor(h, i, GetColorF(0.1f, 0.1f, 0.1f, 1.0f));
		MV1SetMaterialAmbColor(h, i, GetColorF(0.9f, 0.9f, 0.9f, 1.0f));
	}
	fprintf(log, "save=%d\n", MV1SaveModelToMV1File(h, "StoneHammer.mv1"));
	MV1DeleteModel(h);
	DeleteFileA("_hammer.x");
	h = MV1LoadModel("StoneHammer.mv1");
	MV1SetupReferenceMesh(h, -1, TRUE);
	const MV1_REF_POLYGONLIST ref = MV1GetReferenceMesh(h, -1, TRUE);
	fprintf(log, "polygons=%d tex=%s min=(%.1f %.1f %.1f) max=(%.1f %.1f %.1f)\n", ref.PolygonNum, MV1GetTextureColorFilePath(h, 0), ref.MinPosition.x, ref.MinPosition.y, ref.MinPosition.z, ref.MaxPosition.x, ref.MaxPosition.y, ref.MaxPosition.z);

	// Unity で持たせたときの2点と比べる
	FILE* c = nullptr; fopen_s(&c, __argv[5], "r");
	char line[512]; float worst = 0.0f; int num = 0;
	while (fgets(line, sizeof(line), c))
	{
		char* p1 = strchr(line, '|'); *p1 = 0; char* p2 = strchr(p1 + 1, '|'); *p2 = 0;
		VECTOR e[2]; sscanf_s(p2 + 1, "%f %f %f %f %f %f", &e[0].x, &e[0].y, &e[0].z, &e[1].x, &e[1].y, &e[1].z);
		const int a = MV1AttachAnim(body, MV1GetAnimIndex(body, line), -1, FALSE);
		MV1SetAttachAnimTime(body, a, (float)atoi(p1 + 1));
		const MATRIX m = MV1GetFrameLocalWorldMatrix(body, hand);
		const VECTOR hp = HipXZ(body);
		const int idx[2] = { 0, vn / 2 };
		for (int i = 0; i < 2; ++i)
		{
			const float d = VSize(VSub(VSub(VTransform(v[idx[i]].p, m), hp), e[i]));
			if (d > worst) { worst = d; fprintf(log, "  %s @%s d=%.2f\n", line, p1 + 1, d); }
			++num;
		}
		MV1DetachAnim(body, a);
	}
	fclose(c);
	fprintf(log, "compare num=%d worst=%.2fcm\n", num, worst);
	fclose(log); DxLib_End(); return 0;
}
