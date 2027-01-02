#include "BossEnemyButcher.h"
#include "DataLoader/DataManager.h"
#include "Main/System.h"
#include "Math/Matrix4x4.h"
#include "Collision/CapsuleShape.h"
#include "Collision/HitCol.h"
#include "Character/Player/Player.h"
#include "Character/Enemy/ButcherDemon/Part/ButcherHammer.h"
#include "Character/Enemy/ButcherDemon/Part/ButcherMovieVictim.h"
#include "Character/Enemy/ButcherDemon/State/ButcherAppear.h"
#include "Render/ModelShaderManager.h"
#include "Render/EffectManager.h"
#include "Camera/CameraManager.h"
#include "Battle/BattleManager.h"
#include "Battle/AttackTokenManager.h"
#include <cmath>

namespace
{
	const std::string kStatusType = "BossEnemyButcher";//EnemyStatus.csvのtype

	constexpr float kModelScale = 1.4f;//モデルの大きさ

	constexpr float kEnemyDistance = 50.0f;
	constexpr float kToTargetPower = 3.0f;//プレイヤーの正面に行くようにknockBackする力

	//攻撃CSVのindex
	constexpr int kLargeSlamAttackIndex = 0;//両手の跳び叩きつけ(大技)
	constexpr int kSpinSlamAttackIndex = 1;//回転からの叩きつけ
	constexpr int kSweepAttackIndex = 2;//横なぎ
	constexpr int kStompAttackIndex = 3;//踏みつけ

	constexpr int kLargeAttackInterval = 3;//この回数攻撃したら大技
	constexpr int kInterruptMax = 2;//溜めをこの回数止められたら大技//殴り続けて何もさせないのを防ぐ
	constexpr float kInterruptCoolTime = 45.0f;//溜めを止められた後のクールタイム
	constexpr float kBackDot = -0.5f;//正面との内積がこれより小さければ背後(120度より後ろ)
	constexpr float kLeapMinDistance = 400.0f;//この距離より遠ければ跳ぶ
	constexpr float kLeapMaxDistance = 1000.0f;//跳ぶ最大の距離
	constexpr float kAttackColOffset = 50.0f;//AttackColが判定をさらに前に出す距離//AttackCol.cppと同じ値

	//音・エフェクト//当たる瞬間は攻撃CSVのseFrame
	constexpr float kSwingLeadFrame = 8.0f;//当たる何フレーム前に振る音を鳴らすか(アニメのフレーム)
	constexpr float kLargeSlamEffectScale = 16.0f;//大技の地割れの大きさ
	constexpr float kLargeSlamDustScale = 7.0f;//大技の土煙の大きさ//大きいと後隙のボスが隠れる
	constexpr float kSpinSlamEffectScale = 10.0f;//叩きつけの地割れの大きさ
	constexpr float kSweepEffectScale = 14.0f;//横なぎの風圧の大きさ
	constexpr float kStompDustScale = 9.0f;//踏みつけの土煙の大きさ
	constexpr float kFallDustScale = 10.0f;//倒れたときの土煙の大きさ
	constexpr float kLargeShakePower = 14.0f;//大技の揺れ
	constexpr float kLargeShakeTime = 16.0f;
	constexpr float kSmallShakePower = 6.5f;//ほかの技・倒れたときの揺れ
	constexpr float kSmallShakeTime = 8.0f;
	constexpr float kKnockDownFallFrame = 11.0f;//ダウンで体が床に着くフレーム
	constexpr float kDieFallFrame = 12.0f;//死亡で体が床に着くフレーム
	constexpr float kStepFrames[] = { 6.0f, 31.0f };//歩きで足が床に着くフレーム
	constexpr int kVoiceFadeFrame = 10;//溜めの声を消す長さ
}

BossEnemyButcher::BossEnemyButcher(std::weak_ptr<Player> player, Vector3 startPos) :EnemyBase(player)
{
	//ステータス
	InitializeStatus(DataManager::GetInstance().GetEnemyStatusRawData(), kStatusType);
	//攻撃のデータ
	InitializeAttackList(DataManager::GetInstance().GetBossEnemyButcherAttackRawData());

	m_rb.m_pos = startPos;
	m_hp = m_status.hp;

	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::ButcherModel));
	m_waistFrame = MV1SearchFrame(m_modelHandle, "DEF-spine");//腰のボーン
	m_modelScale = kModelScale;

	//モデルの初期位置を設定する
	Matrix4x4 rotY = Matrix4x4::MakeRotationY(0);
	MATRIX transmat = MGetTranslate(m_rb.m_pos.ToDxLibVector());
	Matrix4x4 trans = Matrix4x4::FromDxLibMatrix(transmat);
	Matrix4x4 scale = Matrix4x4::FromDxLibMatrix(MGetScale(VGet(kModelScale, kModelScale, kModelScale)));
	Matrix4x4 mtx = trans * rotY * scale;
	MV1SetMatrix(m_modelHandle, Matrix4x4::ToDxLibMatrix(mtx));

	//アニメーションの名前のマップの初期化
	const auto& animData = DataManager::GetInstance().GetBossEnemyButcherAnimData();
	m_animNames = animData.animNames;
	m_animSpeeds = animData.animSpeeds;//アニメCSVの再生速度
}

BossEnemyButcher::~BossEnemyButcher()
{
	if (m_currentState)
	{
		m_currentState->Exit();//状態を抜ける
	}
	MV1DeleteModel(m_modelHandle);
}

void BossEnemyButcher::Init()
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

	m_hammer = std::make_shared<ButcherHammer>(m_modelHandle);//ハンマーの生成
}

void BossEnemyButcher::Update()
{
	//押し戻しの処理が続かないように消す//縦の速度(重力)は空中のステートが自分で作る
	m_rb.m_vel = Vector3(0, 0, 0);

	//デバッグ用//F8を押した瞬間だけBossEnemyButcherAttack.csvを読み込み直して攻撃データを更新する
	bool isReloadPressed = CheckHitKey(KEY_INPUT_F8) != 0;
	if (isReloadPressed && !m_wasReloadPressed)
	{
		DataManager::GetInstance().ReloadBossEnemyButcherAttackRawData();
		InitializeAttackList(DataManager::GetInstance().GetBossEnemyButcherAttackRawData());
		DataManager::GetInstance().ReloadEnemyStatusRawData();
		InitializeStatus(DataManager::GetInstance().GetEnemyStatusRawData(), kStatusType);
	}
	m_wasReloadPressed = isReloadPressed;

	//デバッグ用//Iを押した瞬間だけBossEnemyButcherAnim.csvを読み込み直す//次にアニメが切り替わったときから効く
	bool isIPressed = CheckHitKey(KEY_INPUT_I) != 0;
	if (isIPressed && !m_wasIPressed)
	{
		DataManager::GetInstance().ReloadBossEnemyButcherAnimData();
		const auto& animData = DataManager::GetInstance().GetBossEnemyButcherAnimData();
		m_animNames = animData.animNames;
		m_animSpeeds = animData.animSpeeds;
	}
	m_wasIPressed = isIPressed;

	//攻撃のクールタイムを減らす
	if (m_attackCoolTime > 0.0f)
	{
		m_attackCoolTime -= System::GetInstance().GetTimeScale() * m_ownTimeScale;
	}

	//被弾中でも、クールタイムが上がったら攻撃を返す
	if (std::dynamic_pointer_cast<EnemyHitGround>(m_currentState))
	{
		if (auto attackPre = TryAttack())
		{
			ChangeState(attackPre);
		}
	}

	if (m_currentState)
	{
		auto prevState = m_currentState;
		m_currentState->Update();//状態の更新
		//攻撃に入った瞬間だけ踏み込み先を直す
		if (prevState != m_currentState && std::dynamic_pointer_cast<EnemyAttack>(m_currentState))
		{
			AdjustAttackTarget();
		}
	}
	//アニメーションの更新//ここで1回だけ行う(各Stateでは更新しない)
	m_anim.Update(m_ownTimeScale);
	//頭をプレイヤーの方に向ける//アニメーションの姿勢に回転を足すので、アニメーションの更新の後に呼ぶ
	UpdateLookAtPlayer(m_status.headFrame);
	//音・エフェクト//アニメーションの更新の後
	UpdateMotionEffect();
}

void BossEnemyButcher::UpdateMotionEffect()
{
	//新しいステートに入った
	if (m_effectState.lock() != m_currentState)
	{
		m_effectState = m_currentState;
		m_isSwingPlayed = false;
		m_isImpactPlayed = false;
		m_prevStepFrame = m_anim.GetNowAnimFrame();//歩きの途中から始まることがある
		UpdateVoice();
	}

	if (std::dynamic_pointer_cast<EnemyAttack>(m_currentState))
	{
		UpdateAttackEffect();
		return;
	}
	if (std::dynamic_pointer_cast<EnemyChase>(m_currentState))
	{
		UpdateStepSe();
		return;
	}

	//倒れた体が床に着いた
	float fallFrame = -1.0f;
	if (std::dynamic_pointer_cast<EnemyKnockDown>(m_currentState))fallFrame = kKnockDownFallFrame;
	else if (std::dynamic_pointer_cast<EnemyDie>(m_currentState))fallFrame = kDieFallFrame;
	if (fallFrame < 0.0f || m_isImpactPlayed)return;
	if (m_anim.GetNowAnimFrame() < fallFrame)return;
	m_isImpactPlayed = true;
	System::GetInstance().GetSoundManager().PlaySE("BossStomp");
	PlayDust(kFallDustScale);
	ShakeCamera(kSmallShakePower, kSmallShakeTime);
}

void BossEnemyButcher::UpdateAttackEffect()
{
	const auto& node = GetAttackNode(m_currentAttackIndex);
	const float frame = m_anim.GetNowAnimFrame();

	//振り下ろす技は、当たる少し前に振る音//横なぎはCSVの音が振る音
	const bool isSlam = m_currentAttackIndex == kLargeSlamAttackIndex || m_currentAttackIndex == kSpinSlamAttackIndex;
	if (isSlam && !m_isSwingPlayed && frame >= node.seFrame - kSwingLeadFrame)
	{
		m_isSwingPlayed = true;
		System::GetInstance().GetSoundManager().PlaySE("BossSwing");
		StopAttackVoice();//当たる音に重ならないように
	}

	if (m_isImpactPlayed || frame < node.seFrame)return;
	m_isImpactPlayed = true;

	auto& effect = EffectManager::GetInstance();
	const Vector3 front = GetTargetVec();
	const float rotY = std::atan2(front.x, front.z);
	//当たり判定の真ん中の床
	const Vector3 hitPos = m_rb.m_pos + front * (node.colForwardOffset + kAttackColOffset);
	switch (m_currentAttackIndex)
	{
	case kLargeSlamAttackIndex:
		effect.Play(AsyncData::KingmechGroundPunchEffect, hitPos, rotY, kLargeSlamEffectScale);
		PlayDust(kLargeSlamDustScale);
		ShakeCamera(kLargeShakePower, kLargeShakeTime);
		break;
	case kSpinSlamAttackIndex:
		effect.Play(AsyncData::KingmechGroundPunchEffect, hitPos, rotY, kSpinSlamEffectScale);
		ShakeCamera(kSmallShakePower, kSmallShakeTime);
		break;
	case kSweepAttackIndex:
		effect.Play(AsyncData::KingmechSweepWindEffect, m_rb.m_pos, rotY, kSweepEffectScale);
		break;
	case kStompAttackIndex:
		PlayDust(kStompDustScale);
		ShakeCamera(kSmallShakePower, kSmallShakeTime);
		break;
	default:
		break;
	}
}

void BossEnemyButcher::UpdateVoice()
{
	const bool isPre = std::dynamic_pointer_cast<EnemyAttackPre>(m_currentState) != nullptr;
	const bool isChase = std::dynamic_pointer_cast<EnemyChase>(m_currentState) != nullptr;
	auto& sound = System::GetInstance().GetSoundManager();

	//溜めを止められた・アーマーを割られた
	if (!std::dynamic_pointer_cast<EnemyAttack>(m_currentState))
	{
		StopAttackVoice();
	}
	if (std::dynamic_pointer_cast<EnemyDie>(m_currentState))
	{
		sound.PlaySE("VoiceButcherDie");
		return;
	}
	if (!isPre && !isChase)return;

	//戦いの始まりは1回だけ吠える//最初が攻撃でも溜めの声は重ねない
	if (!m_isStartRoared)
	{
		m_isStartRoared = true;
		sound.PlaySE("VoiceButcherRoar");
		return;
	}
	if (!isPre)return;

	//技の合図//大技はアーマーが付いた合図にもなる
	if (m_currentAttackIndex == kLargeSlamAttackIndex)
	{
		PlayAttackVoice("VoiceButcherRoar");
	}
	else if (m_currentAttackIndex == kSpinSlamAttackIndex)
	{
		PlayAttackVoice("VoiceButcherGrowl");
	}
}

void BossEnemyButcher::PlayAttackVoice(const std::string& name)
{
	m_attackVoice = name;
	System::GetInstance().GetSoundManager().PlaySE(name);
}

void BossEnemyButcher::StopAttackVoice()
{
	if (m_attackVoice.empty())return;
	System::GetInstance().GetSoundManager().FadeOutSE(m_attackVoice, kVoiceFadeFrame);
	m_attackVoice.clear();
}

void BossEnemyButcher::UpdateStepSe()
{
	const float frame = m_anim.GetNowAnimFrame();
	for (const float stepFrame : kStepFrames)
	{
		if (m_prevStepFrame < stepFrame && frame >= stepFrame)
		{
			System::GetInstance().GetSoundManager().PlaySE("BossStep");
		}
	}
	m_prevStepFrame = frame;//ループで戻ったら小さい値になる
}

void BossEnemyButcher::PlayDust(float scale)
{
	EffectManager::GetInstance().Play(AsyncData::KingmechDustEffect, m_rb.m_pos, 0.0f, scale);
}

void BossEnemyButcher::ShakeCamera(float power, float time)
{
	auto player = m_player.lock();
	if (!player)return;
	auto camera = player->GetCameraManager().lock();
	if (!camera)return;
	camera->StartCameraShake(power, time);
}

void BossEnemyButcher::Draw()
{
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);//血殺中は黒く描く
	EndGuardRim();//武器はガードの光をかけない
	m_hammer->Update();//座標が決まった後の右手に合わせる
	m_hammer->Draw();
	if (m_victim)m_victim->Draw();
	BeginGuardRim();
}

bool BossEnemyButcher::StartAppearMovie()
{
	ChangeState(std::make_shared<ButcherAppear>(GetWeakPtr(), false));
	return true;
}

bool BossEnemyButcher::StartMidBossMovie()
{
	ChangeState(std::make_shared<ButcherAppear>(GetWeakPtr(), true));
	return true;
}

bool BossEnemyButcher::IsAppearMoviePlaying() const
{
	return std::dynamic_pointer_cast<ButcherAppear>(m_currentState) != nullptr;
}

void BossEnemyButcher::OnCollision(Collider& other)
{
}

int BossEnemyButcher::SelectAttackIndex()
{
	//クールタイム中は攻撃しない
	if (m_attackCoolTime > 0.0f)return -1;

	//プレイヤーとの距離(XZ)
	Vector3 toPlayer = TargetPlayerPos() - m_rb.m_pos;
	toPlayer.y = 0.0f;
	const float distance = toPlayer.Magnitude();

	//上から順に条件を見て、当てはまったらその攻撃
	//何回か攻撃したか、溜めを何回か止められたら大技
	const bool isLarge = m_attackCountSinceLarge >= kLargeAttackInterval || m_interruptCount >= kInterruptMax;
	if (isLarge && distance <= kLeapMaxDistance)
	{
		return kLargeSlamAttackIndex;
	}
	//背後にいたら踏みつけ
	Vector3 front = m_targetVec;
	front.y = 0.0f;
	if (distance > 0.0f && front.Magnitude() > 0.0f &&
		distance <= GetAttackNode(kStompAttackIndex).attackRange &&
		front.Normalize().Dot(toPlayer.Normalize()) < kBackDot)
	{
		return kStompAttackIndex;
	}
	//離れていたら跳ぶ//CSVのattackRangeを長くするとChaseが遠くで止まるので、ここで距離を見る
	if (distance >= kLeapMinDistance && distance <= kLeapMaxDistance)
	{
		return kSpinSlamAttackIndex;
	}

	//どれにも当てはまらなければ、横なぎか踏みつけ(距離に入っているものだけ)
	std::vector<int> candidates;
	for (const int index : { kSweepAttackIndex, kStompAttackIndex })
	{
		if (distance <= GetAttackNode(index).attackRange)
		{
			candidates.push_back(index);
		}
	}
	if (candidates.empty())return -1;

	//ランダムで1つ選ぶ//GetRand(n)は0〜nを返す
	const int pick = GetRand(static_cast<int>(candidates.size()) - 1);
	return candidates[pick];
}

std::shared_ptr<EnemyStateBase> BossEnemyButcher::NextAfterIdle()
{
	if (auto attackPre = TryAttack())return attackPre;

	//近くにいるなら、クールタイムが上がるまでその場で待つ
	Vector3 toPlayer = TargetPlayerPos() - m_rb.m_pos;
	toPlayer.y = 0.0f;
	if (toPlayer.Magnitude() <= GetMaxAttackRange())
	{
		return std::make_shared<EnemyIdle>(GetWeakPtr());
	}
	//歩いて近づく
	return std::make_shared<EnemyChase>(GetWeakPtr());
}

std::shared_ptr<EnemyStateBase> BossEnemyButcher::NextOnArrived()
{
	if (auto attackPre = TryAttack())return attackPre;

	//回り込みはしないで、その場で待つ
	return std::make_shared<EnemyIdle>(GetWeakPtr());
}

std::shared_ptr<EnemyStateBase> BossEnemyButcher::NextAfterAttack()
{
	//攻撃の回数を数える//大技なら0に戻す
	if (m_currentAttackIndex == kLargeSlamAttackIndex)
	{
		ResetLargeCount();
	}
	else
	{
		m_attackCountSinceLarge++;
	}
	return EnemyBase::NextAfterAttack();
}

std::shared_ptr<EnemyStateBase> BossEnemyButcher::NextAfterAttackEnd()
{
	//後ずさりはしないで、その場で止まる
	return std::make_shared<EnemyIdle>(GetWeakPtr());
}

void BossEnemyButcher::ResetLargeCount()
{
	m_attackCountSinceLarge = 0;
	m_interruptCount = 0;
}

bool BossEnemyButcher::IsArmor()const
{
	if (m_currentAttackIndex != kLargeSlamAttackIndex)return false;
	//溜めている間
	if (std::dynamic_pointer_cast<EnemyAttackPre>(m_currentState))return true;
	//叩きつけるまで//振り終わったら元に戻して、殴っていい合図にする
	if (!std::dynamic_pointer_cast<EnemyAttack>(m_currentState))return false;
	return m_anim.GetNowAnimFrame() <= GetAttackNode(kLargeSlamAttackIndex).attackColEndFrame;
}

std::shared_ptr<EnemyStateBase> BossEnemyButcher::TryAttack()
{
	const int attackIndex = SelectAttackIndex();
	if (attackIndex < 0)return nullptr;

	//攻撃権が取れたら予備動作へ
	auto tokenMgr = System::GetInstance().GetBattleMgr()->GetAttackTokenMgr().lock();
	if (!tokenMgr || !tokenMgr->Request(*this))return nullptr;

	m_currentAttackIndex = attackIndex;
	return std::make_shared<EnemyAttackPre>(GetWeakPtr());
}

void BossEnemyButcher::AdjustAttackTarget()
{
	//ハンマーの頭は体より前にあるので、プレイヤーの真上まで進むと当たらない
	Vector3 toTarget = m_targetPos - m_rb.m_pos;
	toTarget.y = 0.0f;
	if (toTarget.Magnitude() <= 0.0f)return;

	const float reach = GetAttackNode(m_currentAttackIndex).colForwardOffset + kAttackColOffset;
	m_targetPos -= toTarget.Normalize() * reach;
}

void BossEnemyButcher::OnDamage(Collider& other, AttackData& data)
{
	auto player = m_player.lock();
	if (!player)return;

	//処刑済み(確殺・暗殺中)なら被弾しない(演出中のStateが上書きされないようにする)
	if (m_isExecuted)return;
	//死亡済みは被弾しない
	if (m_isLifeZero || m_isDead || m_isDieOut)return;

	//データの保存
	m_attackData = data;

	//ダメージ//ガードはしないので必ず入る
	m_hp -= static_cast<int>(data.attackPower);
	//被ダメをしたらplayerを見つけた判定にする
	m_isPlayerFound = true;
	//血しぶきを再生する
	PlayBloodSplash(other);

	//倒れたらその場で死ぬ//確殺は後で足す
	if (m_hp <= 0)
	{
		m_hp = 0;
		ChangeState(std::make_shared<EnemyDie>(GetWeakPtr()));
		return;
	}

	//アーマー中は怯まない//ガードブレイクと同じ攻撃なら割れてダウンする
	if (IsArmor())
	{
		if (!IsBreakAttack(data))return;
		StartArmorBreakEffect();
		ResetLargeCount();
		ChangeState(std::make_shared<EnemyKnockDown>(GetWeakPtr(), true));
		return;
	}
	//ダウン中はダメージだけ
	if (std::dynamic_pointer_cast<EnemyKnockDown>(m_currentState))return;
	//振っている間は怯まない//溜めと後隙は怯む
	if (std::dynamic_pointer_cast<EnemyAttack>(m_currentState))return;
	//溜めを止められた回数を数える
	if (std::dynamic_pointer_cast<EnemyAttackPre>(m_currentState))
	{
		m_interruptCount++;
		m_attackCoolTime = kInterruptCoolTime;
	}

	//Enemy->Playerのベクトルに吹き飛ばす力を加える//プレイヤーの正面に行くようにknockBackする
	Vector3 targetPos = player->GetRigidBody().GetPos() + player->GetTargetVec() * kEnemyDistance;
	Vector3 pushBackVec = (m_rb.m_pos - other.GetRigidBody().GetPos()).Normalize() * data.knockBackPower.x;
	pushBackVec += (targetPos - m_rb.m_pos).Normalize() * kToTargetPower;

	//ヒット情報の作成
	HitInfo hitinfo = {
		.knockBackVel = Vector3(pushBackVec.x,data.knockBackPower.y,pushBackVec.z),//Y軸の上下降はここで加える
		.knockBackPowerXZ = 0.0f,//重いので吹き飛ばない
		.duration = data.knockBackFrame,
		.isKirimomi = data.isKirimomi,
	};

	//空中には行かない//isKirimomiのような大きい攻撃は大きくのけぞる
	if (hitinfo.isKirimomi)
	{
		ChangeState(std::make_shared<EnemyHitLargeHit>(GetWeakPtr(), hitinfo));
	}
	else
	{
		//ChangeState(std::make_shared<EnemyHitGround>(GetWeakPtr(), hitinfo));
	}
}

void BossEnemyButcher::OnHeadBreak()
{
	m_isPartBroken = true;
}

void BossEnemyButcher::OnPartBreak()
{
	m_isPartBroken = true;
}

void BossEnemyButcher::SetOpacity(float rate)
{
	EnemyBase::SetOpacity(rate);
	if (m_hammer) m_hammer->SetOpacity(rate);
	if (m_victim) m_victim->SetOpacity(rate);//ムービーの死体も一緒に消える
}
