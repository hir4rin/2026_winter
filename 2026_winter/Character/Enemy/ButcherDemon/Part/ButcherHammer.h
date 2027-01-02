#pragma once
#include "DxLib.h"

//中ボスの右手に持たせる石のハンマー
//毎フレーム、右手のボーンの行列に合わせてハンマーのモデルを動かす
class ButcherHammer
{
public:
	ButcherHammer(int ownerModelHandle);
	virtual ~ButcherHammer();

	void Update();
	void Draw();

	void SetOpacity(float rate);//本体と一緒に消えるように不透明度を設定する

private:
	void SetGripFinger();//右手の指を、柄を握った形に固定する

	int m_ownerModelHandle = -1;//持ち主のモデル
	int m_modelHandle = -1;//ハンマーのモデルのハンドル
	int m_slotIndex = -1;//装備しているボーン(右手)のフレーム番号
	MATRIX m_gripMatrix = MGetIdent();//右手のボーンから見た持つ位置
};
