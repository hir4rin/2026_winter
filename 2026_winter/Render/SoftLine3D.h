#pragma once
#include "Math/Vector3.h"

//カメラを向く、ふちがぼけた光の線//照準線・弾に使う
class SoftLine3D
{
public:
	//startAlpha・endAlpha: 両端の濃さ(0〜255)
	static void Draw(const Vector3& start, const Vector3& end, float width, unsigned int color, float startAlpha, float endAlpha);
};
