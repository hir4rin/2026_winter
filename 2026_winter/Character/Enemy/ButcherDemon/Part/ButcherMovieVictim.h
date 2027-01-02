#pragma once
#include "Character/Animation.h"
#include "Math/Vector3.h"

//登場ムービーで鬼に殴られる剣兵役//見た目だけ(敵として数えない・当たり判定なし)
//時間は ButcherAppear から受け取る//ムービーの後も死体として残り、鬼と一緒に消える
class ButcherMovieVictim
{
public:
	ButcherMovieVictim(const Vector3& origin, bool hasCar);//hasCar: ぶつかる車があるか//無ければ床を滑る
	~ButcherMovieVictim();

	void Update(float time);
	void Draw();
	void SetOpacity(float rate);

private:
	enum class Phase
	{
		Walk,//歩いてくる
		Turn,//止まって、後ろの鬼に振り向く
		Fly,//殴られて飛ぶ
		Crash,//車にぶつかって落ちる
		Slide,//床を滑って止まる(車が無いとき)
	};

	void UpdatePhase(float time);//時間が来たら次のPhaseへ
	void ChangePhase(Phase phase);//アニメも切り替える

	void UpdateWalk(float time);
	void UpdateTurn(float time);
	void UpdateFly(float time);
	void UpdateCrash(float time);
	void UpdateSlide(float time);

	void UpdateMatrix();//位置と向きをモデルに入れる

private:
	Animation m_anim;//モデルの解放もする
	int m_modelHandle = -1;
	Phase m_phase = Phase::Walk;
	Vector3 m_origin;//台本の原点
	Vector3 m_pos;//原点から見た位置
	float m_rotY = 0.0f;//向き(度)
	float m_pitch = 0.0f;//縦の回転(度)
	bool m_hasCar = true;
};
