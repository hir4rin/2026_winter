// ビューアーで変換した ButcherDemon.mv1 にテクスチャを貼って保存し、全アニメの骨の値を調べて、確認用の画像を出す
// build_mv1.exe 元のmv1 テクスチャ(png) 出力フォルダ 確認用のフォルダ   ※出力フォルダに ButcherDemon.mv1・Texture/、確認用に log.txt・shot_*.png
#include "DxLib.h"
#include <cmath>
#include <cstdio>
#include <string>

static const char* kTexName = "ButcherDemon_BaseColor";
static const float kDif = 0.1f;//拡散・反射の色(他の体のモデルと同じ)
static const float kAmb = 0.9f;//環境色

// 時間を並べて撮る(上段: 斜め前、下段: 横)
static void Shot(int h, const char* anim, const std::string& path)
{
	const int kCount = 6, W = 240, H = 300;
	SetDrawArea(0, 0, 1440, 600);
	DrawBox(0, 0, 1440, 600, GetColor(60, 60, 75), TRUE);
	const int at = MV1AttachAnim(h, MV1GetAnimIndex(h, anim), -1, FALSE);
	const VECTOR dirs[2] = { VGet(0.5f, 0.1f, -1.0f), VGet(1.0f, 0.05f, 0.0f) };
	const VECTOR target = VGet(0.0f, 120.0f, 0.0f);
	for (int i = 0; i < kCount; ++i)
	{
		MV1SetAttachAnimTime(h, at, MV1GetAttachAnimTotalTime(h, at) * i / (kCount - 1));
		for (int d = 0; d < 2; ++d)
		{
			SetDrawArea(W * i, H * d, W * (i + 1), H * (d + 1));
			ClearDrawScreenZBuffer();
			SetCameraScreenCenter(W * i + W * 0.5f, H * d + H * 0.5f);
			SetupCamera_Perspective(2.0f * atanf(tanf(0.3f) * 2.0f));
			SetCameraNearFar(10.0f, 3000.0f);
			SetCameraPositionAndTarget_UpVecY(VAdd(target, VScale(VNorm(dirs[d]), 550.0f)), target);
			MV1DrawModel(h);
		}
	}
	MV1DetachAnim(h, at);
	SetDrawArea(0, 0, 1440, 600);
	DrawString(4, 4, anim, GetColor(255, 255, 255));
	SaveDrawScreenToPNG(0, 0, 1440, 600, path.c_str());
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(1440, 600, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (__argc < 5 || DxLib_Init() == -1) return 1;
	const std::string src = __argv[1], tex = __argv[2], outDir = std::string(__argv[3]) + "/", chkDir = std::string(__argv[4]) + "/";
	CreateDirectoryA(outDir.c_str(), nullptr);
	CreateDirectoryA((outDir + "Texture").c_str(), nullptr);
	FILE* log = nullptr;
	fopen_s(&log, (chkDir + "log.txt").c_str(), "w");
	setvbuf(log, nullptr, _IONBF, 0);

	const std::string texRel = std::string("Texture/") + kTexName + ".png";
	CopyFileA(tex.c_str(), (outDir + texRel).c_str(), FALSE);
	CopyFileA(src.c_str(), (outDir + "_src.mv1").c_str(), FALSE);
	SetCurrentDirectoryA(outDir.c_str());//テクスチャのパスを mv1 からの相対にする
	int h = MV1LoadModel("_src.mv1");
	if (h < 0) { fprintf(log, "load failed\n"); return 2; }
	MV1AddTexture(h, kTexName, texRel.c_str());
	int texIndex = -1;
	for (int i = 0; i < MV1GetTextureNum(h); ++i)
	{
		const char* path = MV1GetTextureColorFilePath(h, i);
		if (path && strstr(path, kTexName)) texIndex = i;
	}
	for (int i = 0; i < MV1GetMaterialNum(h); ++i)
	{
		MV1SetMaterialDifMapTexture(h, i, texIndex);
		MV1SetMaterialDifColor(h, i, GetColorF(kDif, kDif, kDif, 1.0f));
		MV1SetMaterialSpcColor(h, i, GetColorF(kDif, kDif, kDif, 1.0f));
		MV1SetMaterialAmbColor(h, i, GetColorF(kAmb, kAmb, kAmb, 1.0f));
	}
	fprintf(log, "save=%d\n", MV1SaveModelToMV1File(h, "ButcherDemon.mv1"));
	MV1DeleteModel(h);
	DeleteFileA("_src.mv1");

	// 読み直して確認
	h = MV1LoadModel("ButcherDemon.mv1");
	const int frames = MV1GetFrameNum(h), anims = MV1GetAnimNum(h);
	fprintf(log, "frames=%d meshes=%d tris=%d materials=%d anims=%d\n", frames, MV1GetMeshNum(h), MV1GetTriangleListNum(h), MV1GetMaterialNum(h), anims);
	for (int i = 0; i < MV1GetMaterialNum(h); ++i)
	{
		const int t = MV1GetMaterialDifMapTexture(h, i);
		fprintf(log, "mat[%d] %s tex=%s\n", i, MV1GetMaterialName(h, i), t >= 0 ? MV1GetTextureColorFilePath(h, t) : "-");
	}
	MV1SetupReferenceMesh(h, -1, TRUE);
	const MV1_REF_POLYGONLIST ref = MV1GetReferenceMesh(h, -1, TRUE);
	fprintf(log, "polygons=%d min=(%.1f %.1f %.1f) max=(%.1f %.1f %.1f)\n", ref.PolygonNum, ref.MinPosition.x, ref.MinPosition.y, ref.MinPosition.z, ref.MaxPosition.x, ref.MaxPosition.y, ref.MaxPosition.z);
	for (int i = 0; i < frames; ++i) fprintf(log, "frame[%d] %s\n", i, MV1GetFrameName(h, i));

	// 全アニメ: 骨の値が壊れていないか、腰の XZ が動いていないか、骨の一番低い所
	const int hips = MV1SearchFrame(h, "DEF-spine");
	int bad = 0;
	for (int a = 0; a < anims; ++a)
	{
		const int at = MV1AttachAnim(h, a, -1, FALSE);
		const float len = MV1GetAttachAnimTotalTime(h, at);
		float maxDist = 0.0f, minY = 1e9f, hipMove = 0.0f, step = 0.0f;
		VECTOR hip0 = VGet(0, 0, 0), prevHand = VGet(0, 0, 0);
		const int hand = MV1SearchFrame(h, "DEF-hand.R");
		for (int f = 0; f <= (int)len; ++f)
		{
			MV1SetAttachAnimTime(h, at, (float)f);
			const VECTOR hip = MV1GetFramePosition(h, hips);
			if (f == 0) hip0 = hip;
			hipMove = fmaxf(hipMove, hypotf(hip.x - hip0.x, hip.z - hip0.z));
			for (int i = 0; i < frames; ++i)
			{
				const VECTOR p = MV1GetFramePosition(h, i);
				const float d = VSize(VSub(p, hip));
				if (!(d < 400.0f) && i >= hips) maxDist = 1e9f;
				if (i >= hips) { maxDist = fmaxf(maxDist, d); minY = fminf(minY, p.y); }
			}
			const VECTOR hp = MV1GetFramePosition(h, hand);
			if (f > 0) step = fmaxf(step, VSize(VSub(hp, prevHand)));
			prevHand = hp;
		}
		MV1DetachAnim(h, at);
		const bool isBad = maxDist > 250.0f;
		if (isBad) ++bad;
		fprintf(log, "anim[%d] %-58s len=%6.1f maxDist=%.0f minY=%.0f hipXZ=%.2f handStep=%.0f%s\n", a, MV1GetAnimName(h, a), len, maxDist, minY, hipMove, step, isBad ? " BAD" : "");
	}
	fprintf(log, "bad=%d\n", bad);

	SetDrawScreen(DX_SCREEN_BACK);
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	for (const char* n : { "Idle3", "Walk_F", "Attack1", "Attack3", "Attack4", "Attack5", "Roar", "KnockStart" }) Shot(h, n, chkDir + "shot_" + n + ".png");
	fclose(log);
	DxLib_End();
	return 0;
}
