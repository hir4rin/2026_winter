#include "SoftLine3D.h"
#include "DxLib.h"
#include <algorithm>

void SoftLine3D::Draw(const Vector3& start, const Vector3& end, float width, unsigned int color, float startAlpha, float endAlpha)
{
	const Vector3 line = end - start;
	if (line.Magnitude() <= 0.0f)return;
	const Vector3 dir = line.Normalize();
	const Vector3 cameraPos = Vector3::FromDxLibVector(GetCameraPosition());

	int r = 0, g = 0, b = 0;
	GetColor2(color, &r, &g, &b);

	auto makeVertex = [&](const Vector3& pos, float alpha)
		{
			VERTEX3D vertex = {};
			vertex.pos = pos.ToDxLibVector();
			vertex.norm = VGet(0.0f, 1.0f, 0.0f);
			vertex.dif = GetColorU8(r, g, b, static_cast<int>((std::clamp)(alpha, 0.0f, 255.0f)));
			vertex.spc = GetColorU8(0, 0, 0, 0);
			return vertex;
		};

	//線とカメラの両方に直角な向きへ広げる
	const Vector3 startSide = dir.Cross(cameraPos - start).Normalize() * (width * 0.5f);
	const Vector3 endSide = dir.Cross(cameraPos - end).Normalize() * (width * 0.5f);

	//真ん中は濃く、ふちは透明
	const VERTEX3D startCenter = makeVertex(start, startAlpha);
	const VERTEX3D endCenter = makeVertex(end, endAlpha);
	const VERTEX3D startLeft = makeVertex(start - startSide, 0.0f);
	const VERTEX3D startRight = makeVertex(start + startSide, 0.0f);
	const VERTEX3D endLeft = makeVertex(end - endSide, 0.0f);
	const VERTEX3D endRight = makeVertex(end + endSide, 0.0f);

	const VERTEX3D vertices[] = {
		startLeft, endLeft, startCenter,
		endLeft, endCenter, startCenter,
		startCenter, endCenter, startRight,
		endCenter, endRight, startRight,
	};

	SetUseLighting(FALSE);
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);
	SetUseBackCulling(FALSE);
	SetDrawBlendMode(DX_BLENDMODE_ADD, 255);

	DrawPolygon3D(vertices, 4, DX_NONE_GRAPH, TRUE);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	SetUseBackCulling(TRUE);
	SetWriteZBuffer3D(TRUE);
	SetUseLighting(TRUE);
}
