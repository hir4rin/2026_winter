#pragma once
#include <memory>
#include "../../Math/Vector3.h"
#include "../../Math/Easing.h"
#include "DxLib.h"
#include <memory>
#include <algorithm>

class Input;
class CameraManager;
struct CameraContext;
class Stage;


class CameraStateBase
{
public:

	//自分で設定するもの
	struct BlendSetting
	{
		enum class Mode { None, Lerp, Slerp };
		//イージングの種類(実体はMath/Easing.h。Vector3のEaseLerp等からも使うため、あちらに定義している)
		using EasingMode = ::EasingMode;
		Mode mode = Mode::None;
		float duration = 0.0f;   //何フレームでtargetに到達させるか
		EasingMode easingMode = EasingMode::EaseIn;//イージングの種類
		float easingPower = 1.0f;//EaseIn/EaseOut/EaseInOutの指数
		Vector3 pivot = Vector3();//Slerp時の基軸(回転の中心)
		OrbitDirection orbitDirection = OrbitDirection::Shortest;//Slerp時に水平にどちら向きに回すか(基本は最短)
		bool isChase = false;//trueだとイージングの点を毎フレームchaseRateずつ追いかける(最後はたどり着かず追い続ける)。どのEasingModeでも使える
		float chaseRate = 0.15f;//isChase時、1フレームで残り距離の何割詰めるか(0~1。小さいほど遅れて追いかける)
		EasingMode fovEasingMode = EasingMode::EaseOut;//視野角のイージング(位置とは別)
		float fovEasingPower = 2.0f;//視野角のイージングの指数
		float fovDuration = -1.0f;//視野角を何フレームで目標にするか(負の値ならdurationと同じ)

		float GetFovDuration()const { return (fovDuration < 0.0f) ? duration : fovDuration; }
	};

	static constexpr float kDefaultFov = DX_PI_F / 3.0f;//標準の視野角(60度)
	static constexpr float kChaseArriveDistance = 0.1f;//isChase時、目標とこれ以下の距離になったら追いついたとみなす

	//isChase用:pos/targetを、goalPos/goalTargetに向けてchaseRate分だけ近づける(Slerpならpivot中心に回り込みながら)
	//imguiAppのカメラアニメーターからも使うためstatic
	static void ChaseStep(Vector3& pos, Vector3& target, const Vector3& goalPos, const Vector3& goalTarget, const BlendSetting& setting);

	//受け渡し用
	struct CameraData
	{
		Vector3 pos;
		Vector3 target;
		float angleH;
		float angleV;
		float fov = kDefaultFov;

		BlendSetting overrideSetting = {};
	};
	
	
	enum class Type
	{
		None = -1,
		PlayerCamera = 0,
		Movie1Camera = 1,
		UltCamera = 2,
		LockOnCamera = 3,
		GateOpenCamera = 5,//扉が開くところを見せる
		BossAppearCamera = 6,
		Stage2FazeCamera = 7,
		FinishingSecondCamera = 9,
		AssasinCamera = 11,
		AssasinCameraStart = 12,
		PartBrokenCameraA = 13,
		PartBrokenCameraAStart = 14,
		PartBrokenCameraB = 15,
		PartBrokenCameraBStart = 16,
		PartBrokenCameraAEnd = 17,
		SkillKessatuCamera = 19,
		AirAssasinCamera = 20,
		AirAssasinCameraStart = 21,
		BattleSmoothCamera = 22,
		BossPartThrowCamera = 23,
		BossFinisherCamera = 24,
		EndingCamera = 25,
		TitleCamera = 26,
		PlayerStartMovieCutCamera = 27,
		PlayerStartMovieLandCamera = 28,
		PlayerStartMovieTurnCamera = 30,
		UltChargeCamera = 31,
		LookingNextCamera = 32,
		GuardBreakCamera = 33,//ガードブレイクで奪った武器を使う間(雑魚)
		BossAppearRiseCamera = 34,//ボスの登場演出 起き上がりを見上げる
		ButcherAppearCamera = 35,//中ボスの登場ムービー

		

		//他のカメラもここに追加していく
	};
public:
	CameraStateBase(std::weak_ptr<CameraManager> owner);
	virtual ~CameraStateBase() = 0;
	

	virtual void Enter(CameraData data) = 0;
	virtual void Update() = 0;
	virtual void Exit() = 0;

	virtual void Draw();
	virtual void FixCameraPos();//カメラの位置を調整する

	Vector3 GetPos()const { return m_pos; }
	Vector3 GetTarget()const { return m_target; }
	float GetFov()const { return IsBlending() ? m_fov : m_goalFov; }//ブレンドが終わっていたら目標の視野角
	void SetStartFov(float fov) { m_startFov = fov; m_fov = fov; }//Enterの前に呼ぶ

	// 現在blend中かどうか
	//isChase時はduration経過後も、追いつく(ほぼ重なる)まではblend中扱い
	//視野角のほうが長いときは、視野角が目標に着くまでblend中扱い
	bool IsBlending()const { return m_blendElapsed < (std::max)(m_activeBlend.duration, m_activeBlend.GetFovDuration()) || (m_activeBlend.isChase && !m_isChaseArrived); }
	float GetBlendElapsed()const { return m_blendElapsed; }//デバッグ表示用
	float GetBlendLength()const { return (std::max)(m_activeBlend.duration, m_activeBlend.GetFovDuration()); }//デバッグ表示用

	virtual Type GetCameraType()const = 0;//各Stateが自分の種類を返す(実装を強制する)

	virtual BlendSetting GetBlendSetting()const = 0;//カメラのブレンドセット
	//BlendModeによって、posとかを変更したりする
	virtual BlendSetting GetOverrideBlendSetting()const { return {}; }//上書き用のブレンドデータ//何もないならいらない




	void SetCameraAngle(float angleH, float angleV) { m_angleH = angleH; m_angleV = angleV; }//引き渡しのときにカメラの角度を設定
	float GetCameraAngleH()const { return m_angleH; }
	float GetCameraAngleV()const { return m_angleV; }

	//カメラデータを渡す//この時、場合によっては初期化
	virtual void SetCameraData(const CameraData& data) { m_cameraData = data; }
	const CameraData& GetCameraData()const { return m_cameraData; }

	/// <summary>
	/// カメラを揺らす
	/// </summary>
	/// <param name="camera">カメラのポインタ</param>
	/// <param name="power">揺れの強さ</param>
	/// <param name="time">揺らす時間</param>
	void StartCameraShake(float power, float time);
	Vector3 CameraShakeUpdate();



	virtual void CameraSetting();

	void SetStage(std::weak_ptr<Stage> stage) { m_stage = stage; }
protected:
	void UpdateBlend(const Vector3& rawPos, const Vector3& rawTarget);//毎フレーム呼ぶ
	void ResetBlend(const Vector3& startPos, const Vector3& startTarget);//Enterの最初に呼ぶ
protected:
	//ステートの親
	std::weak_ptr<CameraManager> m_owner;

	bool m_isChangeCamera = false;//カメラを切り変えるかどうかのフラグ

	Vector3 m_target;//注視点//ターゲット座標
	Vector3 m_startTarget;////注視点//初期ターゲット座標
	Vector3 m_goalTarget;//注視点//目的ターゲット座標
	Vector3 m_pos;//カメラの位置//現座標
	Vector3 m_startPos;//カメラの位置//初期座標
	Vector3 m_goalPos;//カメラの位置//目的座標
	float m_fov = kDefaultFov;//視野角//現在
	float m_startFov = kDefaultFov;//視野角//初期
	float m_goalFov = kDefaultFov;//視野角//目的

	float m_angleH = 0.0f;// 水平方向の回転角度
	float m_angleV = 0.0f;// 垂直方向の回転角度
	CameraData m_cameraData;

	float m_blendElapsed = 0.0f;//経過フレーム数
	BlendSetting m_activeBlend;//Enter時に確定させた、この遷移用のブレンド設定
	bool m_isChaseArrived = false;//isChase時、目標にほぼ追いついたらtrue(ここでblend終了)

	//カメラ揺れ用
	float m_shakePower = 0.0f;
	float m_shakeTimer = 0.0f;
	float m_shakeTimerMax = 0.0f;//減衰用のコピー
	bool m_isShaking = false;//今カメラが揺れているかどうか

	//blend設定
	//BlendSetting m_blendSetting;

	//ライト
	int m_lightHandle = -1;//ライトのハンドル

	//カメラマネージャーの弱参照

	//ステージの弱参照
	std::weak_ptr<Stage> m_stage;//ステージのハンドルを取得するために使う
};

