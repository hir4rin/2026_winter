#pragma once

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
	int m_ownerModelHandle = -1;//持ち主のモデル
	int m_modelHandle = -1;//ハンマーのモデルのハンドル
	int m_slotIndex = -1;//装備しているボーン(右手)のフレーム番号
};
