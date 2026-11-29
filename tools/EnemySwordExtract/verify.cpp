// 切り出した剣を Enemy の Sword_joint の行列で描いて、元の剣と重なるか撮る
// 使い方: verify.exe Enemy.mv1 Sword.mv1 出力フォルダ
// verify_<アニメ>.png: 左=元のまま / 真ん中=元の剣を消して切り出した剣(赤) / 右=切り出した剣だけ
#include "DxLib.h"
#include <cstdio>
#include <string>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	ChangeWindowMode(TRUE); SetGraphMode(1200, 500, 32); SetWindowVisibleFlag(FALSE); SetOutApplicationLogValidFlag(FALSE);
	if (__argc < 4 || DxLib_Init() == -1) return 1;
	SetDrawScreen(DX_SCREEN_BACK);
	SetUseZBuffer3D(TRUE); SetWriteZBuffer3D(TRUE);
	const std::string outDir = __argv[3];
	int enemy = MV1LoadModel(__argv[1]);
	int sword = MV1LoadModel(__argv[2]);
	const int swordMesh = MV1GetFrameMesh(enemy, MV1SearchFrame(enemy, "Paladin_J_Nordstrom.001"), 0);
	const int joint = MV1SearchFrame(enemy, "mixamorig:Sword_joint");
	const int animNum = MV1GetAnimNum(enemy);
	int anims[3] = { 0, animNum / 3, animNum * 2 / 3 };
	for (int a : anims)
	{
		int at = MV1AttachAnim(enemy, a);
		MV1SetAttachAnimTime(enemy, at, MV1GetAttachAnimTotalTime(enemy, at) * 0.4f);
		ClearDrawScreen();
		DrawBox(0, 0, 1200, 500, GetColor(60, 60, 70), TRUE);
		for (int i = 0; i < 3; ++i)
		{
			SetDrawArea(i * 400, 0, i * 400 + 400, 500);
			SetCameraScreenCenter(i * 400 + 200.0f, 250.0f);
			SetupCamera_Perspective(0.6f);
			SetCameraNearFar(10.0f, 2000.0f);
			SetCameraPositionAndTarget_UpVecY(VGet(-150, 140, -260), VGet(-20, 100, -30));
			MV1SetMeshVisible(enemy, swordMesh, i == 0);
			if (i < 2) MV1DrawModel(enemy);
			if (i > 0)
			{
				MV1SetMatrix(sword, MV1GetFrameLocalWorldMatrix(enemy, joint));
				MV1SetDifColorScale(sword, i == 1 ? GetColorF(1.0f, 0.3f, 0.3f, 1.0f) : GetColorF(1, 1, 1, 1));
				MV1DrawModel(sword);
			}
		}
		SetDrawArea(0, 0, 1200, 500);
		DrawFormatString(10, 10, GetColor(255, 255, 255), "anim %d %s", a, MV1GetAnimName(enemy, a));
		SaveDrawScreenToPNG(0, 0, 1200, 500, (outDir + "/verify_" + std::to_string(a) + ".png").c_str());
		MV1DetachAnim(enemy, at);
	}
	DxLib_End();
	return 0;
}
