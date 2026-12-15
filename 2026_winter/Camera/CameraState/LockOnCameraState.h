#pragma once
#include "CameraStateBase.h"

class EnemyBase;

class LockOnCameraState : public CameraStateBase
{
public:
	LockOnCameraState(std::weak_ptr<CameraManager> owner);
	virtual ~LockOnCameraState();
	virtual void Enter(CameraData data)override;
	virtual void Update()override;
	virtual void Exit()override;

	void Draw() override;

	void FixCameraPos() override;
	void CameraSetting() override;

	Type GetCameraType()const override { return Type::LockOnCamera; }
	virtual BlendSetting GetBlendSetting()const override
	{
		return BlendSetting{
			.mode = BlendSetting::Mode::Lerp,
			.duration = kBlendDuration,
			.easingPower = kBlendEasingPower,
			.pivot = Vector3()
		};
	}

private:
	//今のカメラ位置に近いほうへ回るように、回転方向(m_rotateSign)を決める
	void DecideRotateSign(Vector3 playerPos, Vector3 enemyPos);

	//プレイヤーの移動でカメラを引きずる(スプリングアーム)
	void DragCameraByPlayerMove(const Vector3& focusPos);
	//m_angleHを目標の角度へ寄せる
	void ChaseGoalAngle();

private:
	static constexpr float kBlendDuration = 25.0f;//ブレンドにかけるフレーム数
	static constexpr float kBlendEasingPower = 0.3f;//ブレンドのイージング指数

	std::weak_ptr<EnemyBase> m_lastTargetEnemy;//前フレームでロックオンしていた敵(切り替え検知用)
	Vector3 m_posLerpStart;//座標lerpの開始位置
	Vector3 m_targetLerpStart;//注視点lerpの開始位置
	float m_rotateSign = 1.0f;//カメラを回転させる向き(+1 or -1)//対象切り替え時に決める
	float m_targetLerpElapsed = 0.0f;//注視点lerpの経過フレーム

	float m_goalAngleH = 0.0f;//目標の水平角度(m_angleHはこれを追いかける)
	Vector3 m_prevFocusPos;//前フレームのプレイヤーの注視位置(引きずり用)

	int m_raticleHandle = -1;//ロックオンレティクルの画像ハンドル
};

