#include "BossEnemyKingmech.h"
#include "DataLoader/DataManager.h"
#include "Main/System.h"
#include "Math/Matrix4x4.h"
#include "Collision/CapsuleShape.h"
#include "Collision/HitCol.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/State/Locomotion/EnemyIdle.h"
#include "Main/Input.h"
#include "Render/ModelShaderManager.h"
#include "Battle/BattleManager.h"
#include "Battle/AttackTokenManager.h"
#include "Character/Enemy/Kingmech/Part/KingmechGatling.h"
#include "Character/Enemy/Kingmech/Part/KingmechMissile.h"
#include "Character/Player/StolenWeapon/KingmechGatlingWeapon.h"
#include <algorithm>
#include "imgui.h"
#include "Character/Enemy/Kingmech/State/BossPartThrow.h"
#include "Character/Enemy/Kingmech/State/KingmechMissileTurn.h"
#include "Character/Enemy/Kingmech/State/KingmechArmorAoe.h"
#include "Camera/CameraManager.h"
#include "Character/Enemy/Kingmech/State/KingmechGatlingSupply.h"
#include "Character/Enemy/Kingmech/State/KingmechFinisher.h"
#include "Character/Enemy/Kingmech/State/KingmechAppear.h"
#include "Render/EffectManager.h"
#include "EffekseerForDXLib.h"



namespace
{
	const std::string kStatusType = "BossEnemyKingmech";//EnemyStatus.csvのtype

	constexpr float kModelScale = 3.45f;//モデルの大きさ//Tポーズで高さ約200なので約690
	constexpr float kModelOffsetY = -20.0f;//浮いて見えるので見た目だけ下げる


	constexpr float kToTargetPower = 3.0f;//プレイヤーの正面に行くようにknockBackする力


	constexpr float kEnemyDistance = 75.0f;

	constexpr int kNormalAttackIndex = 0;//横斬り
	constexpr int kLargeRangedAttackIndex = 5;
	constexpr int kComboAttackIndex = 3;//コンボの1撃目
	constexpr int kSweepAttackIndex = 2;//周囲薙ぎ払い
	constexpr int kRushAttackIndex = 6;//とびかかり(突進)


	constexpr int kSlashAttackIndex = 0;
	constexpr int kArmorAoeAttackIndex = 1;//アーマー地面パンチ//KingmechArmorAoeで出す
	constexpr int kMissileTurnIndex = 100;//ミサイルのターン//攻撃CSVには無い番号
	constexpr int kLandAttackIndex = 3;
	constexpr int kDashAttackIndex = 4;
	constexpr int kFireAttackIndex = 6;

	constexpr int kLargeAttackInterval = 3;//この回数攻撃したら必ずアーマー地面パンチ
	constexpr int kArmorAoeRate = 33;//それより前に出す確率(%)
	constexpr float kArmorBreakCoolTime = 120.0f;//割られた後は攻撃しない//ガトリングを奪うまで邪魔しない
	constexpr float kMissileTurnHpRate = 0.5f;//HPがこの割合以下になったらミサイルのターン
	constexpr int kGatlingSupplyInterval = 2;//ガトリングを失ってからこの回数攻撃したら補給
	constexpr float kBackDot = -0.5f;//正面との内積がこれより小さければ背後(120度より後ろ)
	constexpr float kRushMinDistance = 600.0f;//この距離より遠ければ突進
	constexpr float kRushMaxDistance = 1500.0f;//突進を出す最大の距離

	constexpr int kGatlingExplodeDamage = 300;//投げ返したガトリングの爆発のダメージ
	constexpr float kFinisherRimWidth = 14.0f;//切り口の光の幅
	constexpr float kFinisherPivotOffset = 120.0f;//半分が倒れる軸(足元の、切り口から外へずらした所)

	//攻撃のエフェクト//フレームは攻撃のアニメのフレーム
	constexpr float kAttackEffectScale = 20.0f;//1/20で作っている
	constexpr float kSweepEffectFrame = 44.5f;//横なぎ//腕を振り始める(47で前、50で右)
	constexpr float kGroundPunchEffectFrame = 29.0f;//地面パンチ//左手が地面に着く
	constexpr float kDashImpactFrame = 22.0f;//ダッシュアタック//ぶつかる(判定の始まり)
	const char* kPunchHandFrameName = "hand_l";//地面パンチの手

	//目(head の骨から見た位置。骨のXが上・Yが後ろ・Zが横。モデルの単位)//tools/BossAppear/headshot で決めた
	constexpr float kEyeUp = -16.4f;
	constexpr float kEyeFront = -21.0f;//仮面の少し前
	constexpr float kEyeSide = 9.0f;
	const char* kHeadFrameName = "head";
	constexpr float kEyeEffectScale = 30.0f;//1/20で作っている(20で等倍)
}


BossEnemyKingmech::BossEnemyKingmech(std::weak_ptr<Player> player, Vector3 startPos) :EnemyBase(player)
{

	//ステータス
	InitializeStatus(DataManager::GetInstance().GetEnemyStatusRawData(), kStatusType);
	//攻撃のデータ
	InitializeAttackList(DataManager::GetInstance().GetBossEnemyKingmechAttackRawData());

	m_rb.m_pos = startPos;
	m_arenaCenter = startPos;//出てくる位置を闘技場の中央とする
	m_hp = m_status.hp;

	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::KingmechModel));
	m_waistFrame = MV1SearchFrame(m_modelHandle, "pelvis");//腰のボーン
	m_modelScale = kModelScale;
	m_modelOffsetY = kModelOffsetY;

	//モデルの初期位置を設定する
	Matrix4x4 rotY = Matrix4x4::MakeRotationY(0);
	MATRIX transmat = MGetTranslate(m_rb.m_pos.ToDxLibVector());
	Matrix4x4 trans = Matrix4x4::FromDxLibMatrix(transmat);
	Matrix4x4 scale = Matrix4x4::FromDxLibMatrix(MGetScale(VGet(kModelScale, kModelScale, kModelScale)));
	Matrix4x4 mtx = trans * rotY * scale;
	MV1SetMatrix(m_modelHandle, Matrix4x4::ToDxLibMatrix(mtx));

	//アニメーションの名前のマップの初期化
	const auto& animData = DataManager::GetInstance().GetBossEnemyKingmechAnimData();

	m_animNames = animData.animNames;
	m_animSpeeds = animData.animSpeeds;//アニメCSVの再生速度
}

BossEnemyKingmech::~BossEnemyKingmech()
{
	if (m_currentState)
	{
		m_currentState->Exit();//状態を抜ける
	}
	StopEyes();
	m_gatling.reset();
	m_missiles.clear();//残りのミサイルは消す
	MV1DeleteModel(m_modelHandle);
}

void BossEnemyKingmech::Init()
{
	//初期状態をIdleにする//アニメーションの初期化
	m_anim.Init(m_modelHandle, GetAnimName("Idle"), true, GetAnimSpeed("Idle"));

	//当たり判定の初期化
	ColInit({
		.pos = m_rb.m_pos,
		.offset = Vector3(0, m_status.bodyColOffsetY, 0),
		.shape = std::make_unique<CapsuleShape>(Vector3(0,m_status.bodyColHeight,0),m_status.bodyColRadius),
		.tag = {Collider::Faction::Boss, Collider::ColRole::None},
		.isActive = true
		});

	//地面への吸着を行う
	SetUseGroundSnap(true);

	//やられ判定の初期化
	InitHitCol(GetWeakPtr());
	m_hitCol->ColInit({
		.pos = m_rb.m_pos,
		.offset = Vector3(0, m_status.bodyColOffsetY, 0),
		.shape = std::make_unique<CapsuleShape>(Vector3(0,m_status.bodyColHeight,0),m_status.bodyColRadius),
		.tag = {Collider::Faction::Enemy, Collider::ColRole::Hit},
		.isActive = true,
		.isTrigger = true
		});
	CharacterBase::ApplyPos();//座標の更新//モデルの座標を更新する
	ChangeState(std::make_shared<EnemyIdle>(GetWeakPtr()));

	m_gatling = std::make_shared<KingmechGatling>(std::static_pointer_cast<BossEnemyKingmech>(GetSharedPtr()));//右腕のガトリングの生成
}

void BossEnemyKingmech::Update()
{
	//押し戻しの処理が続かないように消す//縦の速度(重力)は空中のステート(HitAir,HitDrop,AirFall)が自分で作る
	m_rb.m_vel = Vector3(0, 0, 0);


	//デバッグ用//F8を押した瞬間だけBossEnemyKingmechAttack.csvを読み込み直して攻撃データを更新する
	bool isReloadPressed = CheckHitKey(KEY_INPUT_F8) != 0;
	if (isReloadPressed && !m_wasReloadPressed)
	{
		DataManager::GetInstance().ReloadBossEnemyKingmechAttackRawData();
		InitializeAttackList(DataManager::GetInstance().GetBossEnemyKingmechAttackRawData());
		DataManager::GetInstance().ReloadEnemyStatusRawData();
		InitializeStatus(DataManager::GetInstance().GetEnemyStatusRawData(), kStatusType);
	}
	m_wasReloadPressed = isReloadPressed;

	//デバッグ用//Iを押した瞬間だけBossEnemyKingmechAnim.csvを読み込み直す//次にアニメが切り替わったときから効く
	bool isIPressed = CheckHitKey(KEY_INPUT_I) != 0;
	if (isIPressed && !m_wasIPressed)
	{
		DataManager::GetInstance().ReloadBossEnemyKingmechAnimData();
		const auto& animData = DataManager::GetInstance().GetBossEnemyKingmechAnimData();
		m_animNames = animData.animNames;
		m_animSpeeds = animData.animSpeeds;
	}
	m_wasIPressed = isIPressed;

	//デバッグ用//Mを押した瞬間だけプレイヤーの足元にミサイルを1発撃つ
	bool isMPressed = CheckHitKey(KEY_INPUT_M) != 0;
	if (isMPressed && !m_wasMPressed)
	{
		if (auto player = m_player.lock())
		{
			FireMissile(player->GetRigidBody().GetPos());
		}
	}
	m_wasMPressed = isMPressed;

	//デバッグ用//Hを押した瞬間にHPを1にする//次の一撃でトドメ
	bool isHPressed = CheckHitKey(KEY_INPUT_H) != 0;
	if (isHPressed && !m_wasHPressed && !m_isLifeZero && !m_isExecuted)
	{
		m_hp = 1;
	}
	m_wasHPressed = isHPressed;

	for (auto& missile : m_missiles)
	{
		missile->Update();
	}
	std::erase_if(m_missiles, [](const std::unique_ptr<KingmechMissile>& missile) { return missile->IsFinished(); });

	//攻撃のクールタイムを減らす
	if (m_attackCoolTime > 0.0f)
	{
		m_attackCoolTime -= System::GetInstance().GetTimeScale() * m_ownTimeScale;
	}

	//もし被弾中で攻撃のクールタイムが上がったら攻撃に移行//腕がなかったら補充を先にする
	if (std::dynamic_pointer_cast<EnemyHitGround>(m_currentState))
	{
		if (m_attackCoolTime <= 0.0f)
		{
			//補填
			if (m_gatling->GetPhase() == KingmechGatling::Phase::Gone)
			{
				m_attackCountSinceCut = 0;
				ChangeState(std::make_shared<KingmechGatlingSupply>(GetWeakPtr()));
				return;
			}

			if (auto attack = CreateNextAttack())
			{
				ChangeState(attack);
				return;
			}
		}
	}

	//しばらく被弾しなければ確定ヒットを解除
	m_forceHitTimer += System::GetInstance().GetTimeScale() * m_ownTimeScale;
	if (m_forceHitTimer > m_status.forceHitResetTime)
	{
		m_forceHitCount = 0;
	}

	if (m_currentState)
	{
		m_currentState->Update();//状態の更新
	}
	//アニメーションの更新//ここで1回だけ行う(各Stateでは更新しない)
	if (!IsFinisherAnimStopped())m_anim.Update(m_ownTimeScale);
	//頭をプレイヤーの方に向ける//アニメーションの姿勢に回転を足すので、アニメーションの更新の後に呼ぶ
	UpdateLookAtPlayer(m_status.headFrame);

	//ガトリング//腕の位置を使うのでアニメーションの更新の後
	m_gatling->Update();

	//攻撃のエフェクト//手の位置を使うのでアニメーションの更新の後
	UpdateAttackEffect();
}

void BossEnemyKingmech::UpdateAttackEffect()
{
	auto attack = std::dynamic_pointer_cast<EnemyAttack>(m_currentState);
	if (!attack)
	{
		m_effectAttackState.reset();
		//中断されたら土煙を止める//出た分はその場に残って消える
		if (m_dashTrailHandle != -1)GetEffekseer3DManager()->StopRoot(m_dashTrailHandle);
		m_dashTrailHandle = -1;
		return;
	}

	auto& effect = EffectManager::GetInstance();
	const float rotY = GetModelFacingRotY();

	//新しい攻撃に入った
	if (m_effectAttackState.lock() != attack)
	{
		m_effectAttackState = attack;
		m_isAttackEffectPlayed = false;
		if (m_dashTrailHandle != -1)GetEffekseer3DManager()->StopRoot(m_dashTrailHandle);
		m_dashTrailHandle = -1;
		//ダッシュアタックは走り出しから土煙
		if (m_currentAttackIndex == kDashAttackIndex)
		{
			m_dashTrailHandle = effect.Play(AsyncData::KingmechDashTrailEffect, m_rb.m_pos, rotY, kAttackEffectScale);
			System::GetInstance().GetSoundManager().PlaySE("BossDash");
		}
	}

	const float frame = m_anim.GetNowAnimFrame();
	switch (m_currentAttackIndex)
	{
	case kSlashAttackIndex:
		//横なぎ//体を中心に、腕の通り道に風圧の弧
		if (!m_isAttackEffectPlayed && frame >= kSweepEffectFrame)
		{
			effect.Play(AsyncData::KingmechSweepWindEffect, m_rb.m_pos, rotY, kAttackEffectScale);
			m_isAttackEffectPlayed = true;
		}
		break;
	case kLandAttackIndex:
		//地面パンチ//左手の真下の地面
		if (!m_isAttackEffectPlayed && frame >= kGroundPunchEffectFrame)
		{
			const Vector3 hand(MV1GetFramePosition(m_modelHandle, MV1SearchFrame(m_modelHandle, kPunchHandFrameName)));
			const Vector3 pos(hand.x, m_rb.m_pos.y, hand.z);
			effect.Play(AsyncData::KingmechGroundPunchEffect, pos, rotY, kAttackEffectScale);
			m_isAttackEffectPlayed = true;
		}
		break;
	case kDashAttackIndex:
		//突進中は土煙をボスの足元についていかせる
		if (m_dashTrailHandle != -1)
		{
			SetPosPlayingEffekseer3DEffect(m_dashTrailHandle, m_rb.m_pos.x, m_rb.m_pos.y, m_rb.m_pos.z);
		}
		//ぶつかった衝撃
		if (!m_isAttackEffectPlayed && frame >= kDashImpactFrame)
		{
			effect.Play(AsyncData::KingmechDashImpactEffect, m_rb.m_pos, rotY, kAttackEffectScale);
			m_isAttackEffectPlayed = true;
			//突進が終わったので土煙を止める
			if (m_dashTrailHandle != -1)GetEffekseer3DManager()->StopRoot(m_dashTrailHandle);
			m_dashTrailHandle = -1;
		}
		break;
	default:
		break;
	}
}

bool BossEnemyKingmech::IsArmor()const
{
	auto armorAoe = std::dynamic_pointer_cast<KingmechArmorAoe>(m_currentState);
	if (!armorAoe)return false;
	return armorAoe->IsArmor();
}

const EnemyAttackNode& BossEnemyKingmech::GetArmorAoeNode()const
{
	return GetAttackNode(kArmorAoeAttackIndex);
}

void BossEnemyKingmech::StartArmorAoe()
{
	m_attackCountSinceLarge = 0;
	m_currentAttackIndex = kArmorAoeAttackIndex;
	ChangeState(std::make_shared<KingmechArmorAoe>(GetWeakPtr()));
}

void BossEnemyKingmech::DebugExecuteAttack(int index)
{
	//アーマー地面パンチだけ専用のステート
	if (index == kArmorAoeAttackIndex)
	{
		if (m_isLifeZero || m_isExecuted)return;
		StartArmorAoe();
		return;
	}
	EnemyBase::DebugExecuteAttack(index);
}

bool BossEnemyKingmech::CanArmorAoe()
{

	bool ans = false;

	//出した直後は出さない
	if (m_attackCountSinceLarge <= 0)return false;
	//1,2回目は確率で、3回目は必ず
	if (m_attackCountSinceLarge < kLargeAttackInterval && !Utility::IsHitRate(kArmorAoeRate))return false;
	//割った報酬のガトリングが無い間は出さない
	if (m_gatling->GetPhase() != KingmechGatling::Phase::Attached)return false;
	//届く距離だけ
	Vector3 toPlayer = TargetPlayerPos() - m_rb.m_pos;
	toPlayer.y = 0.0f;

	ans = toPlayer.Magnitude() <= GetArmorAoeNode().colRadius;
	return ans;
}

void BossEnemyKingmech::ShakeCamera(float power, float time)
{
	auto player = m_player.lock();
	if (!player)return;
	auto camera = player->GetCameraManager().lock();
	if (!camera)return;
	camera->StartCameraShake(power, time);
}

float BossEnemyKingmech::GetModelFacingRotY()const
{
	//モデルの前は-Z
	const VECTOR front = VTransformSR(VGet(0.0f, 0.0f, -1.0f), MV1GetMatrix(m_modelHandle));
	return atan2f(front.x, front.z);
}

void BossEnemyKingmech::Draw()
{
	if (m_isFinisherHidden)return;
	if (m_finisherCut.isActive)
	{
		DrawFinisherCut();
		return;
	}
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);//血殺中は黒く描く
	m_gatling->Draw();
}

void BossEnemyKingmech::DrawFinisherCut()
{
	const MATRIX baseMat = MV1GetMatrix(m_modelHandle);
	DrawFinisherHalf(1.0f, baseMat);
	DrawFinisherHalf(-1.0f, baseMat);
	MV1SetMatrix(m_modelHandle, baseMat);
	ModelShaderManager::GetInstance().ClearCutPlane();
}

void BossEnemyKingmech::DrawFinisherHalf(float sign, const MATRIX& baseMat)
{
	const FinisherCut& cut = m_finisherCut;
	const Vector3 normal = cut.normal * sign;
	const Vector3 pivot = cut.center + normal * kFinisherPivotOffset;

	//上が外へ倒れる向きに回す
	MATRIX rot = MGetRotAxis(cut.front.ToDxLibVector(), cut.tilt);
	if (Vector3(VTransformSR(VGet(0.0f, 1.0f, 0.0f), rot)).Dot(normal) < 0.0f)
	{
		rot = MGetRotAxis(cut.front.ToDxLibVector(), -cut.tilt);
	}
	const Vector3 movedPivot = pivot + normal * cut.slide;
	const MATRIX offset = MMult(MMult(MGetTranslate((pivot * -1.0f).ToDxLibVector()), rot), MGetTranslate(movedPivot.ToDxLibVector()));

	//面も一緒に動かす
	const Vector3 movedNormal(VTransformSR(normal.ToDxLibVector(), rot));
	const Vector3 movedCenter(VTransform(cut.center.ToDxLibVector(), offset));
	ModelShaderManager::GetInstance().SetCutPlane(movedNormal.ToDxLibVector(), movedNormal.Dot(movedCenter), kFinisherRimWidth);
	MV1SetMatrix(m_modelHandle, MMult(baseMat, offset));
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);
	m_gatling->Draw(offset);
}

void BossEnemyKingmech::ApplyPos()
{
	//ムービー中は落下ステートに行かない
	if (m_isFinisher)
	{
		CharacterBase::ApplyPos();
		UpdateEyes();
		return;
	}
	EnemyBase::ApplyPos();
	UpdateEyes();//モデルの位置が決まった後
}

void BossEnemyKingmech::LightEyes()
{
	if (m_eyeHandles[0] >= 0)return;
	auto& effect = EffectManager::GetInstance();
	m_eyeHandles[0] = effect.Play(AsyncData::KingmechEyeGlowEffect, GetEyePos(1.0f), 0.0f, kEyeEffectScale);
	m_eyeHandles[1] = effect.Play(AsyncData::KingmechEyeGlowEffect, GetEyePos(-1.0f), 0.0f, kEyeEffectScale);
}

void BossEnemyKingmech::UpdateEyes()
{
	//死んだら消す//トドメは真っ二つになるまで光らせる
	if (m_isLifeZero || m_finisherCut.isActive || m_isFinisherHidden)
	{
		StopEyes();
		return;
	}
	//登場演出が無いとき(ボス戦から再開など)は最初から光らせる//演出中は演出が光らせる
	if (!IsAppearMoviePlaying())LightEyes();

	for (int i = 0; i < 2; i++)
	{
		if (m_eyeHandles[i] < 0)continue;
		float side = 1.0f;
		if (i == 1)side = -1.0f;
		const Vector3 pos = GetEyePos(side);
		SetPosPlayingEffekseer3DEffect(m_eyeHandles[i], pos.x, pos.y, pos.z);
	}
}

void BossEnemyKingmech::StopEyes()
{
	for (int& handle : m_eyeHandles)
	{
		if (handle < 0)continue;
		StopEffekseer3DEffect(handle);
		handle = -1;
	}
}

Vector3 BossEnemyKingmech::GetEyePos(float side) const
{
	const int head = MV1SearchFrame(m_modelHandle, kHeadFrameName);
	if (head < 0)return m_rb.m_pos;
	const MATRIX mat = MV1GetFrameLocalWorldMatrix(m_modelHandle, head);
	const VECTOR pos = VTransform(VGet(kEyeUp, kEyeFront, kEyeSide * side), mat);
	return Vector3(pos.x, pos.y, pos.z);
}

bool BossEnemyKingmech::StartAppearMovie()
{
	ChangeState(std::make_shared<KingmechAppear>(GetWeakPtr()));
	return true;
}

bool BossEnemyKingmech::IsAppearMoviePlaying() const
{
	auto appear = std::dynamic_pointer_cast<KingmechAppear>(m_currentState);
	if (!appear)return false;
	return appear->IsPlaying();
}

void BossEnemyKingmech::StartFinisher()
{
	if (m_isFinisher)return;
	m_isFinisher = true;
	m_hp = 0;
	m_isExecuted = true;//被弾・処刑の対象から外す
	if (m_hitCol)m_hitCol->SetIsActive(false);
	SetIsGhost(true);
	ChangeState(std::make_shared<KingmechFinisher>(GetWeakPtr()));
	if (auto player = m_player.lock())player->RequestBossFinisher(GetSharedPtr());
}

void BossEnemyKingmech::StartFinisherCut(const Vector3& normal, const Vector3& center, const Vector3& front)
{
	m_finisherCut = { true, normal, center, front, 0.0f, 0.0f };
}

void BossEnemyKingmech::SetFinisherCutMove(float slide, float tilt)
{
	m_finisherCut.slide = slide;
	m_finisherCut.tilt = tilt;
}

void BossEnemyKingmech::HideForFinisher()
{
	m_isFinisherHidden = true;
	m_finisherCut.isActive = false;
	m_gatling->Vanish();
}

std::shared_ptr<StolenWeapon> BossEnemyKingmech::CreateStolenWeapon()
{
	//補給の前にもう一度切り上げられたとき
	if (m_gatling->GetPhase() != KingmechGatling::Phase::Attached)return nullptr;

	//外す前に腕の行列を取る
	const MATRIX mat = m_gatling->CalcArmMatrix();
	m_gatling->Detach();

	auto weapon = std::make_shared<KingmechGatlingWeapon>(GetWeakPtr(), m_player, mat);
	m_stolenGatling = weapon;
	return weapon;
}

void BossEnemyKingmech::OnStolenWeaponHit()
{
	if (m_isFinisher)return;
	m_hp -= kGatlingExplodeDamage;
	if (m_hp <= 0)
	{
		StartFinisher();
		return;
	}
	if (auto state = std::dynamic_pointer_cast<BossPartThrow>(m_currentState))
	{
		state->OnExploded();
	}
}

void BossEnemyKingmech::ThrowStolenGatling()
{
	if (auto weapon = m_stolenGatling.lock())
	{
		//ガトリングの ReturnToOwner は投げる
		weapon->ReturnToOwner();
		return;
	}
	//もう無い(プレイヤーが手放した)ので待たずに立ち上がる
	if (auto state = std::dynamic_pointer_cast<BossPartThrow>(m_currentState))
	{
		state->OnExploded();
	}
}

void BossEnemyKingmech::FireMissile(const Vector3& landPos)
{
	m_missiles.push_back(std::make_unique<KingmechMissile>(GetSharedPtr(), landPos));
}

void BossEnemyKingmech::DrawDebugWindowExtra()
{
	ImGui::SeparatorText("Kingmech");
	//死亡・処刑中は変えない
	const bool canChange = !m_isLifeZero && !m_isExecuted;
	if (!canChange)ImGui::BeginDisabled();
	if (ImGui::Button("Missile Turn"))
	{
		ChangeState(std::make_shared<KingmechMissileTurn>(GetWeakPtr()));
	}
	ImGui::SameLine();
	if (ImGui::Button("Armor AoE"))
	{
		StartArmorAoe();
	}
	ImGui::SameLine();
	if (ImGui::Button("Gatling Supply"))
	{
		m_gatling->DebugRemove();
		m_attackCountSinceCut = 0;
		ChangeState(std::make_shared<KingmechGatlingSupply>(GetWeakPtr()));
	}
	ImGui::SameLine();
	if (ImGui::Button("Finisher"))
	{
		StartFinisher();
	}
	ImGui::SameLine();
	//次の一撃でトドメになるようにする
	if (ImGui::Button("HP 1"))
	{
		m_hp = 1;
	}
	if (!canChange)ImGui::EndDisabled();
	const char* missileText = "Wait";
	if (m_isMissileTurnDone)
	{
		missileText = "Done";
	}
	const float hpRate = static_cast<float>(m_hp) / static_cast<float>(m_status.hp);
	ImGui::Text("Missile %s  HP %.0f%% / %.0f%%", missileText, hpRate * 100.0f, kMissileTurnHpRate * 100.0f);
	ImGui::Text("Supply %d / %d", m_attackCountSinceCut, kGatlingSupplyInterval);
	//アーマー地面パンチの条件//全部OKなら次のIdleの後に出る
	Vector3 toPlayer = TargetPlayerPos() - m_rb.m_pos;
	toPlayer.y = 0.0f;
	const char* gatlingText = "NG";
	if (m_gatling->GetPhase() == KingmechGatling::Phase::Attached)
	{
		gatlingText = "OK";
	}
	ImGui::Text("Armor AoE %d / %d  Gatling %s  Dist %.0f / %.0f", m_attackCountSinceLarge, kLargeAttackInterval,
		gatlingText, toPlayer.Magnitude(), GetArmorAoeNode().colRadius);
	if (IsArmor())
	{
		ImGui::Text("Armor ON");
	}
	else
	{
		ImGui::Text("Armor OFF");
	}
}


void BossEnemyKingmech::OnCollision(Collider& other)
{
}

int BossEnemyKingmech::SelectAttackIndex()
{
	//クールタイム中は攻撃しない
	if (m_attackCoolTime > 0.0f)return -1;

	//プレイヤーとの距離(XZ)
	Vector3 toPlayer = TargetPlayerPos() - m_rb.m_pos;
	toPlayer.y = 0.0f;
	const float distance = toPlayer.Magnitude();

	//上から順に条件を見て、当てはまったらその攻撃
	//HPが半分を切ったらミサイルのターン//1回だけ
	const float hpRate = static_cast<float>(m_hp) / static_cast<float>(m_status.hp);
	if (!m_isMissileTurnDone && hpRate <= kMissileTurnHpRate)
	{
		return kMissileTurnIndex;
	}
	//何回か攻撃したらアーマー地面パンチ
	if (CanArmorAoe())
	{
		return kArmorAoeAttackIndex;
	}
	//背後にいたら薙ぎ払い
	Vector3 front = m_targetVec;
	front.y = 0.0f;
	if (distance > 0.0f && front.Magnitude() > 0.0f &&
		distance <= GetAttackNode(kSlashAttackIndex).attackRange &&
		front.Normalize().Dot(toPlayer.Normalize()) < kBackDot)
	{
		return kSlashAttackIndex;
	}
	//遠かったら突進
	if (distance >= kRushMinDistance && distance <= kRushMaxDistance)
	{
		return kDashAttackIndex;
	}

	//どれにも当てはまらなければ、横斬りかコンボを半分ずつ(距離に入っているものだけ)
	std::vector<int> candidates;
	for (const int index : { kSlashAttackIndex, kLandAttackIndex, kDashAttackIndex, kFireAttackIndex })
	{
		//if (distance <= GetAttackNode(index).attackRange)
		//{
		candidates.push_back(index);
		//}
	}
	if (candidates.empty())return -1;

	//ランダムで1つ選ぶ//GetRand(n)は0〜nを返す
	const int pick = GetRand(static_cast<int>(candidates.size()) - 1);
	return candidates[pick];
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::CreateNextAttack()
{
	const int attackIndex = SelectAttackIndex();
	if (attackIndex < 0)return nullptr;
	//攻撃権が取れなければ攻撃しない
	auto tokenMgr = System::GetInstance().GetBattleMgr()->GetAttackTokenMgr().lock();
	if (!tokenMgr || !tokenMgr->Request(*this))return nullptr;

	//回数は選ぶときではなく、出すと決まったここで戻す
	if (attackIndex == kMissileTurnIndex)
	{
		m_isMissileTurnDone = true;
		m_attackCountSinceLarge = 0;//ミサイルの直後に続けて出さない
		return std::make_shared<KingmechMissileTurn>(GetWeakPtr());
	}

	m_currentAttackIndex = attackIndex;
	if (attackIndex == kArmorAoeAttackIndex)
	{
		m_attackCountSinceLarge = 0;
		return std::make_shared<KingmechArmorAoe>(GetWeakPtr());
	}
	return std::make_shared<EnemyAttackPre>(GetWeakPtr());
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::NextAfterAttackEnd()
{
	//連撃が終わったら攻撃の回数を数える//全体攻撃なら0に戻す
	//何回か攻撃したら大技を繰り出すよう
	if (GetAttackNode(m_currentAttackIndex).nextAttack < 0)
	{
		if (m_currentAttackIndex == kLargeRangedAttackIndex)
		{
			m_attackCountSinceLarge = 0;
		}
		else
		{
			m_attackCountSinceLarge++;
		}
		if (m_gatling->GetPhase() == KingmechGatling::Phase::Gone)
		{
			m_attackCountSinceCut++;
		}
	}

	//連撃//今の攻撃にnextAttackがあれば、予備動作なしで次の攻撃へ
	const int next = GetAttackNode(m_currentAttackIndex).nextAttack;
	if (next >= 0)
	{
		assert(next < static_cast<int>(m_attackList.size()) && "nextAttackが攻撃CSVの行数を超えています");
		m_currentAttackIndex = next;
		return std::make_shared<EnemyAttack>(GetWeakPtr(), true);
	}
	//アイドルに戻す
	return std::make_shared<EnemyIdle>(GetWeakPtr());
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::NextAfterIdle()
{
	//ガトリングを失って何回か攻撃したら補給
	if (m_gatling->GetPhase() == KingmechGatling::Phase::Gone &&
		m_attackCountSinceCut >= kGatlingSupplyInterval)
	{
		m_attackCountSinceCut = 0;
		return std::make_shared<KingmechGatlingSupply>(GetWeakPtr());
	}

	//ボスはすぐ攻撃//出せる攻撃が無ければIdleのまま
	if (auto attack = CreateNextAttack())return attack;
	return std::make_shared<EnemyIdle>(GetWeakPtr());
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::NextOnArrived()
{
	if (auto attack = CreateNextAttack())return attack;
	return std::make_shared<EnemyCaution>(GetWeakPtr());
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::NextAfterCaution()
{
	return EnemyBase::NextAfterCaution();
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::NextAfterAttack()
{
	return EnemyBase::NextAfterAttack();
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::NextAfterParry()
{
	//弾いた後はクールタイムに関係なく反撃する
	m_attackCoolTime = 0.0f;
	if (auto attack = CreateNextAttack())return attack;
	return EnemyBase::NextAfterParry();
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::NextOnPlayerFound()
{
	return EnemyBase::NextOnPlayerFound();
}

std::shared_ptr<EnemyStateBase> BossEnemyKingmech::NextAfterRecover()
{
	return EnemyBase::NextAfterRecover();
}

bool BossEnemyKingmech::IsAttackFlowState(const std::shared_ptr<EnemyStateBase>& state) const
{
	return EnemyBase::IsAttackFlowState(state) ||
		std::dynamic_pointer_cast<KingmechMissileTurn>(state) ||
		std::dynamic_pointer_cast<KingmechArmorAoe>(state) ||
		std::dynamic_pointer_cast<KingmechGatlingSupply>(state);
}

void BossEnemyKingmech::OnDamage(Collider& other, AttackData& data)
{
	auto player = m_player.lock();
	if (!player)return;

	//処刑済み(確殺・暗殺中)なら被弾しない(演出中のStateが上書きされないようにする)
	if (m_isExecuted)return;
	//死亡済み・死亡吹っ飛び中も被弾しない//ガードより先に見ないと、死体がガードのStateに入ってしまう
	if (m_isLifeZero || m_isDead || m_isDieOut)return;

	//データの保存
	m_attackData = data;

	//ガードブレイクの切り上げでガトリングを切り落とす
	if (data.comboIndex == ComboIndex::GuardBreakAttack1)
	{
		if (auto weapon = CreateStolenWeapon())
		{
			m_hp -= static_cast<int>(data.attackPower);
			if (m_hp <= 0)m_hp = 1;//爆発までは死なない
			PlayBloodSplash(other);
			ChangeState(std::make_shared<BossPartThrow>(GetWeakPtr()));
			player->ReceiveStolenWeapon(weapon);
			return;
		}
	}
	//投げ返されるのを待っている間はダメージだけ
	if (std::dynamic_pointer_cast<BossPartThrow>(m_currentState))
	{
		m_hp -= static_cast<int>(data.attackPower);
		if (m_hp <= 0)m_hp = 1;
		PlayBloodSplash(other);
		return;
	}

	//攻撃中だったら//スタン値がたまるなどしない限りボスの攻撃は止まらない
	const bool isAttacking = IsAttackFlowState(m_currentState);
	if (isAttacking)
	{
		//ダメージとエフェクトだけ出す//ガード・ヒットステートには行かない
		m_hp -= static_cast<int>(data.attackPower);
		m_isPlayerFound = true;
		PlayBloodSplash(other);

		//トドメのムービーへ
		if (m_hp <= 0)
		{
			StartFinisher();
			return;
		}
		//アーマーを割られたらガードブレイクと同じ//ガトリングを奪うチャンス
		if (IsArmor() && IsBreakAttack(data))
		{
			StartArmorBreakEffect();
			m_attackCoolTime = kArmorBreakCoolTime;
			ChangeState(std::make_shared<EnemyGuardBreak>(GetWeakPtr()));
		}
		return;
	}

	//OnCollision中はIsFloor()がfalseのままなので前フレームの接地状態を見る
	const bool isFloor = WasFloor();

	//ガード
	//攻撃が弱攻撃ならガード//かつ地上だったら
	bool isForceHit = false;
	if (data.attackType == AttackType::lightAttack && isFloor)
	{
		//確定ヒット中は抽選しない
		if (m_forceHitCount > 0)
		{
			m_forceHitCount--;
			isForceHit = true;
		}
		//ここから確率
		else if (m_trainingAi != TrainingAi::Stand && Utility::IsHitRate(static_cast<int>(m_status.guardRate)))
		{
			//ガードブレイク中・攻撃の後隙中はガードに移行しない
			if (!std::dynamic_pointer_cast<EnemyGuardBreak>(m_currentState) &&
				!std::dynamic_pointer_cast<EnemyAttackEnd>(m_currentState))
			{
				//ガード中ではないなら
				if (!std::dynamic_pointer_cast<EnemyGuard>(m_currentState))
				{
					PlayGuardSe(false);
					ChangeState(std::make_shared<EnemyGuard>(GetWeakPtr()));
					return;
				}
			}
		}
	}

	//ガード中なら//弾く・割る・ダメージだけ・そのままダメージをガードのステートが決める
	bool isGuardDamageOnly = false;
	if (auto guard = std::dynamic_pointer_cast<EnemyGuard>(m_currentState))
	{
		const GuardHitResult result = guard->OnGuardHit();
		if (result == GuardHitResult::Blocked)return;
		isGuardDamageOnly = result == GuardHitResult::DamageOnly;
	}

	//被弾したら、ここから数段は確定ヒット//ガードのままの当たりでは入れない
	if (!isGuardDamageOnly && !isForceHit && m_forceHitCount <= 0)
	{
		m_forceHitCount = m_status.forceHitCount;
	}
	m_forceHitTimer = 0.0f;

	//Playerの攻撃データをもとに被ダメ処理をする
	m_hp -= static_cast<int>(data.attackPower);

	//被ダメをしたらplayerを見つけた判定にする
	m_isPlayerFound = true;

	//血しぶきを再生する
	PlayBloodSplash(other);

	//Enemy->Playerのベクトルに吹き飛ばす力を加える//プレイヤーの正面に行くようにknockBackする
	//吸着させる
	Vector3 front = player->GetTargetVec();
	Vector3 pos = player->GetRigidBody().GetPos();
	Vector3 TargetPos = pos + front * kEnemyDistance;
	Vector3 toTarget = (TargetPos - m_rb.m_pos).Normalize() * kToTargetPower;

	Vector3 pushBackVec = (m_rb.m_pos - other.GetRigidBody().GetPos()).Normalize() *
		data.knockBackPower.x;
	pushBackVec += toTarget;

	//ヒット情報の作成
	HitInfo hitinfo = {
		.knockBackVel = Vector3(pushBackVec.x,data.knockBackPower.y,pushBackVec.z),//Y軸の上下降はここで加える
		.knockBackPowerXZ = 0.0f,
		.duration = data.knockBackFrame,
		.isKirimomi = data.isKirimomi,
	};

	//体力が0になったらトドメのムービーへ
	if (m_hp <= 0)
	{
		StartFinisher();
		return;
	}

	//ガードのままの当たりはステートを変えない
	if (isGuardDamageOnly)return;

	//ガードブレイク中ならヒットステートじゃなくてガードステートのまま
	//ガードブレイク攻撃の時はしっかり移行させる
	bool isGuardBreakAttack = data.attackType == AttackType::GuardBreakAttack;
	if (std::dynamic_pointer_cast<EnemyGuardBreak>(m_currentState) && !isGuardBreakAttack)
	{
		auto state = std::dynamic_pointer_cast<EnemyGuardBreak>(m_currentState);

		//遷移がダメならリターンする
		if (!state->CanChangeHit())return;
	}

	//ボスは空中とかに行かないし、攻撃中はヒットリアクションを取らない
	//isKirimomiのような大きい攻撃は大きくのけぞる
	if (hitinfo.isKirimomi)
	{
		ChangeState(std::make_shared<EnemyHitLargeHit>(GetWeakPtr(), hitinfo));
	}
	else
	{
		//ChangeState(std::make_shared<EnemyHitGround>(GetWeakPtr(), hitinfo));
	}
}

void BossEnemyKingmech::OnAssasined()
{
	EnemyBase::OnAssasined();
}

void BossEnemyKingmech::OnHeadBreak()
{
	m_isPartBroken = true;
}

void BossEnemyKingmech::OnPartBreak()
{
	m_isPartBroken = true;
}
