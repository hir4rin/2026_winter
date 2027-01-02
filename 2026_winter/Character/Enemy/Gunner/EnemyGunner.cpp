#include "EnemyGunner.h"
#include "Character/Enemy/Gunner/Part/EnemyGunnerWeapon.h"
#include "DataLoader/DataManager.h"
#include "Main/System.h"
#include "Math/Matrix4x4.h"
#include "Collision/SphereShape.h"
#include "Collision/CapsuleShape.h"
#include "Character/Enemy/EnemyPart.h"
#include "Collision/HitCol.h"
#include "Character/Enemy/State/Locomotion/EnemyIdle.h"
#include "Character/Enemy/State/Locomotion/EnemyCaution.h"
#include "Character/Enemy/State/Attack/EnemyAttackPre.h"
#include "Character/Enemy/Gunner/EnemyBullet.h"
#include "Character/Player/Player.h"
#include "Battle/AttackTokenManager.h"
#include "Stage/Stage.h"
#include "Render/ModelShaderManager.h"

namespace
{
	const std::string kStatusType = "Gunner";//EnemyStatus.csvのtype

	constexpr float kBreakPartScale = 0.001f;//部位破壊したボーンの大きさ//0だと法線が壊れるので少しだけ残す

	constexpr float kPartColliderRadius = 15.0f;//切り離したパーツの当たり判定の半径

	constexpr float kPartJumpUpSpeed = 15.0f;//切り離した瞬間の上向きの速度
	constexpr float kPartJumpSideSpeed = 6.0f;//切り離した瞬間の横方向(敵の右側)の速度

	//攻撃の番号(EnemyGunnerAttack.csvのindex)
	constexpr int kPunchIndex = 0;//銃床打ち
	constexpr int kShootFirstIndex = 1;//1発目//予備動作で狙う
	constexpr int kShootLastIndex = 3;//3発目
	constexpr int kReloadIndex = 4;//リロード

	const Vector3 kPlayerChestOffset = Vector3(0.0f, 100.0f, 0.0f);//狙う所//やられ判定の高さ
	const Vector3 kEyeOffset = Vector3(0.0f, 140.0f, 0.0f);//壁を調べる線の始まり
	constexpr float kKeepDistance = 700.0f;//撃つときに保つ距離
	constexpr float kSightInterval = 10.0f;//壁を調べる間隔(フレーム)
	constexpr float kAimLineLength = 2000.0f;//照準線の長さの上限
}


EnemyGunner::EnemyGunner(std::weak_ptr<Player> player, Vector3 startPos):EnemyBase(player)
{
	//ステータス
	InitializeStatus(DataManager::GetInstance().GetEnemyStatusRawData(), kStatusType);
	//攻撃のデータ
	InitializeAttackList(DataManager::GetInstance().GetEnemyGunnerAttackRawData());

	m_rb.m_pos = startPos;
	m_hp = m_status.hp;

	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemyGunnerModel));
	m_waistFrame = MV1SearchFrame(m_modelHandle, "mixamorig:Hips");//腰のボーン
	//部位破壊のパーツのモデル//読み込みはSystemで済ませているので複製する//頭はソードマンと同じもの
	m_leftArmModelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemyGunnerPartLeftArmModel));
	m_headModelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::EnemyGunnerPartHeadModel));

	m_leftArmPart = std::make_shared<EnemyPart>(m_leftArmModelHandle);
	m_headPart = std::make_shared<EnemyPart>(m_headModelHandle);

	//モデルの初期位置を設定する
	Matrix4x4 rotY = Matrix4x4::MakeRotationY(0);
	MATRIX transmat = MGetTranslate(m_rb.m_pos.ToDxLibVector());
	Matrix4x4 trans = Matrix4x4::FromDxLibMatrix(transmat);
	Matrix4x4 mtx = trans * rotY;
	MV1SetMatrix(m_modelHandle, Matrix4x4::ToDxLibMatrix(mtx));

	//アニメーションの名前のマップの初期化
	const auto& animData = DataManager::GetInstance().GetEnemyGunnerAnimData();

	m_animNames = animData.animNames;
	m_animSpeeds = animData.animSpeeds;//アニメCSVの再生速度
}

EnemyGunner::~EnemyGunner()
{
	if (m_currentState)
	{
		m_currentState->Exit();//状態を抜ける
	}
	MV1DeleteModel(m_modelHandle);
	MV1DeleteModel(m_leftArmModelHandle);
	MV1DeleteModel(m_headModelHandle);
}

void EnemyGunner::Init()
{
	//初期状態をIdleにする//アニメーションの初期化
	m_anim.Init(m_modelHandle, GetAnimName("Idle"), true, GetAnimSpeed("Idle"));

	//当たり判定の初期化
	ColInit({
		.pos = m_rb.m_pos,
		.offset = Vector3(0, m_status.bodyColOffsetY, 0),
		.shape = std::make_unique<CapsuleShape>(Vector3(0,m_status.bodyColHeight,0),m_status.bodyColRadius),
		.tag = {Collider::Faction::Enemy, Collider::ColRole::None},
		.isActive = true
		});

	//地面への吸着を行う
	SetUseGroundSnap(true);

	//やられ判定の初期化
	InitHitCol(GetWeakPtr());
	m_hitCol->ColInit({
		.pos = m_rb.m_pos,
		.offset = Vector3(0, m_status.hitColOffsetY, 0),
		.shape = std::make_unique<SphereShape>(m_status.hitColRadius),
		.tag = {Collider::Faction::Enemy, Collider::ColRole::Hit},
		.isActive = true,
		.isTrigger = true
		});
	CharacterBase::ApplyPos();//座標の更新//モデルの座標を更新する
	ChangeState(std::make_shared<EnemyIdle>(GetWeakPtr()));

	m_weapon = std::make_shared<EnemyGunnerWeapon>(std::static_pointer_cast<EnemyGunner>(GetSharedPtr()));//武器の生成

	//部位破壊で落ちる左腕の当たり判定//切り離すまでは非アクティブにしておく
	m_leftArmPart->ColInit({
		.pos = m_rb.m_pos,
		.offset = Vector3(),
		.shape = std::make_unique<SphereShape>(kPartColliderRadius),
		.tag = {Collider::Faction::Enemy, Collider::ColRole::None},
		.isActive = false
		});
	m_leftArmPart->SetIsGhost(true);//キャラクター同士の押し戻しは無視する(地面・壁とはそのまま当たる)
	m_leftArmPart->SetUseGroundSnap(true);//地面についたかどうかの判定をCollisionManagerに毎フレームリセットしてもらうため

	//部位破壊で落ちる頭の当たり判定//切り離すまでは非アクティブにしておく
	m_headPart->ColInit({
		.pos = m_rb.m_pos,
		.shape = std::make_unique<SphereShape>(kPartColliderRadius),
		.tag = {Collider::Faction::Enemy, Collider::ColRole::None},
		.isActive = false
		});

	m_headPart->SetIsGhost(true);
	m_headPart->SetUseGroundSnap(true);
}

void EnemyGunner::Update()
{
	//押し戻しの処理が続かないように消す//縦の速度(重力)は空中のステート(HitAir,HitDrop,AirFall)が自分で作る
	m_rb.m_vel = Vector3(0, 0, 0);

	//デバッグ用//Zで左腕を部位破壊する
	if (CheckHitKey(KEY_INPUT_Z) && !m_isBreakLeftArm)
	{
		SetUpBreakLeftArm();
		m_isPartBroken = true;
	}

	//デバッグ用//Xで頭を部位破壊する
	if (CheckHitKey(KEY_INPUT_X) && !m_isBreakHead)
	{
		SetUpBreakHead();
		m_isPartBroken = true;
	}

	//デバッグ用//F8を押した時だけEnemyGunnerAttack.csvを読み込み直して攻撃データを更新する
	bool isReloadPressed = CheckHitKey(KEY_INPUT_F8) != 0;
	if (isReloadPressed && !m_wasReloadPressed)
	{
		DataManager::GetInstance().ReloadEnemyGunnerAttackRawData();
		InitializeAttackList(DataManager::GetInstance().GetEnemyGunnerAttackRawData());
		DataManager::GetInstance().ReloadEnemyStatusRawData();
		InitializeStatus(DataManager::GetInstance().GetEnemyStatusRawData(), kStatusType);
	}
	m_wasReloadPressed = isReloadPressed;

	if (m_isBreakLeftArm)
	{
		m_leftArmPart->Update();
		UpdatePartBloodPos();
	}

	if (m_isBreakHead)
	{
		m_headPart->Update();
	}

	UpdateSight();

	//攻撃のクールタイムを減らす
	if (m_attackCoolTime > 0.0f)
	{
		m_attackCoolTime -= System::GetInstance().GetTimeScale() * m_ownTimeScale;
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
	m_anim.Update(m_ownTimeScale);
	//頭をプレイヤーの方に向ける//アニメーションの姿勢に回転を足すので、アニメーションの更新の後に呼ぶ
	UpdateLookAtPlayer(m_status.headFrame);
	//武器の更新//手のボーンに合わせるので、頭の向きまで決まった後に呼ぶ
	m_weapon->Update();
	//照準//銃口の位置を使うので、武器の後に呼ぶ
	UpdateAim();
}

void EnemyGunner::Draw()
{
	EndGuardRim();//武器はガードの光をかけない
	m_weapon->Draw();//武器
	BeginGuardRim();
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);//血殺中は黒く描く
	//部位破壊したパーツの描画
	if (m_isBreakLeftArm) m_leftArmPart->Draw();
	if (m_isBreakHead) m_headPart->Draw();
}


void EnemyGunner::OnCollision(Collider& other)
{
}

void EnemyGunner::OnDamage(Collider& other, AttackData& data)
{
	EnemyBase::OnDamage(other, data);
}

void EnemyGunner::OnAssasined()
{
	EnemyBase::OnAssasined();
}

void EnemyGunner::OnHeadBreak()
{
	m_isPartBroken = true;
	SetUpBreakHead();
}

void EnemyGunner::OnPartBreak()
{
	if (m_isBreakLeftArm)return;
	m_isPartBroken = true;
	SetUpBreakLeftArm();
}

void EnemyGunner::SetOpacity(float rate)
{
	EnemyBase::SetOpacity(rate);
	if (m_weapon) m_weapon->SetOpacity(rate);
	MV1SetOpacityRate(m_leftArmModelHandle, rate);
	MV1SetOpacityRate(m_headModelHandle, rate);
}

bool EnemyGunner::IsShootIndex(int attackIndex)
{
	return attackIndex >= kShootFirstIndex && attackIndex <= kShootLastIndex;
}

bool EnemyGunner::UseAttackCol() const
{
	return m_currentAttackIndex == kPunchIndex;
}

void EnemyGunner::OnAttackFire()
{
	if (!IsShootIndex(m_currentAttackIndex))return;
	if (!m_weapon)return;

	auto bullet = std::make_shared<EnemyBullet>(GetWeakPtr(), m_weapon->GetMuzzlePos(), m_aimDir,
		GetAttackNode(m_currentAttackIndex).attackPower);
	bullet->Init();
	m_firedBullets.push_back(bullet);//EnemyManagerが取りに来る
	System::GetInstance().GetSoundManager().PlaySE("GunShot");
}

std::vector<std::shared_ptr<EnemyBullet>> EnemyGunner::TakeFiredBullets()
{
	std::vector<std::shared_ptr<EnemyBullet>> bullets;
	bullets.swap(m_firedBullets);
	return bullets;
}

int EnemyGunner::SelectAttackIndex()
{
	//クールタイム中は攻撃しない
	if (m_attackCoolTime > 0.0f)return -1;

	Vector3 toPlayer = TargetPlayerPos() - m_rb.m_pos;
	toPlayer.y = 0.0f;
	const float distance = toPlayer.Magnitude();

	if (distance <= GetAttackNode(kPunchIndex).attackRange)return kPunchIndex;

	if (!m_status.canShoot)return -1;
	if (m_isSightBlocked)return -1;//壁に向かって撃たない
	if (distance <= GetAttackNode(kShootFirstIndex).attackRange)return kShootFirstIndex;
	return -1;
}

float EnemyGunner::GetKeepDistance() const
{
	//撃てないときは近づく//壁があるときは、見える所まで回り込む
	if (!m_status.canShoot || m_isSightBlocked)return GetAttackNode(kPunchIndex).attackRange;
	return kKeepDistance;
}

AttackTokenType EnemyGunner::GetAttackTokenType(int attackIndex) const
{
	if (IsShootIndex(attackIndex))return AttackTokenType::Shoot;
	return AttackTokenType::Melee;
}

std::shared_ptr<EnemyStateBase> EnemyGunner::NextAfterAttackEnd()
{
	//リロードが終わったら、撃つ場所を変える
	if (m_currentAttackIndex == kReloadIndex)return std::make_shared<EnemyCaution>(GetWeakPtr());
	return EnemyBase::NextAfterAttackEnd();
}

void EnemyGunner::UpdateSight()
{
	//毎フレームは重いので間隔をあける
	m_sightTimer -= System::GetInstance().GetTimeScale();
	if (m_sightTimer > 0.0f)return;
	m_sightTimer = kSightInterval;

	auto player = m_player.lock();
	auto stage = m_stage.lock();
	if (!player || !stage)return;

	//閉じた扉も調べる
	const auto hit = stage->CollCheckCameraLine(m_rb.m_pos + kEyeOffset, player->GetRigidBody().GetPos() + kPlayerChestOffset);
	m_isSightBlocked = hit.HitFlag != 0;
}

void EnemyGunner::UpdateAim()
{
	//射撃の間だけ毎フレーム出す//中断されたら勝手に消える
	m_aimLine.Hide();
	if (!IsAttackFlowState(m_currentState) || !IsShootIndex(m_currentAttackIndex))
	{
		m_weapon->SetAim(false, m_aimDir);
		m_isAiming = false;
		m_isAimLocked = false;
		return;
	}

	const Vector3 muzzle = m_weapon->GetMuzzlePos();
	auto pre = std::dynamic_pointer_cast<EnemyAttackPre>(m_currentState);
	//狙っている間だけ追う//固定した後と、撃っている間は変えない
	const bool isLocked = pre && pre->IsLookLocked();
	PlayAimSe(isLocked);
	if (pre && !isLocked)
	{
		auto player = m_player.lock();
		if (!player)return;
		Vector3 targetPos = player->GetRigidBody().GetPos();
		targetPos.y = m_rb.GetPos().y;//高さは自分の足元//ジャンプ中でも上を狙わない
		m_aimDir = (targetPos + kPlayerChestOffset - muzzle).Normalize();
	}
	m_weapon->SetAim(true, m_aimDir);
	//撃ち始めたら、弾が見えるように細い線に戻す
	m_aimLine.Show(muzzle, CalcAimEnd(muzzle), isLocked);
}

void EnemyGunner::PlayAimSe(bool isLocked)
{
	auto& sound = System::GetInstance().GetSoundManager();
	if (!m_isAiming)
	{
		sound.PlaySE("GunReady");
		m_isAiming = true;
	}
	if (isLocked && !m_isAimLocked)
	{
		sound.PlaySE("GunLock");//避ける合図
		m_isAimLocked = true;
	}
}

Vector3 EnemyGunner::CalcAimEnd(const Vector3& start) const
{
	const Vector3 end = start + m_aimDir * kAimLineLength;
	auto stage = m_stage.lock();
	if (!stage)return end;
	const auto hit = stage->CollCheckCameraLine(start, end);
	if (hit.HitFlag)return Vector3::FromDxLibVector(hit.HitPosition);
	return end;
}

void EnemyGunner::DrawAimLine()
{
	m_aimLine.Draw();
}

void EnemyGunner::SetUpBreakLeftArm()
{
	//切り落とした腕のモデルを、本体の向きのまま左腕ボーンの付け根に置く
	MATRIX partMat = MV1GetMatrix(m_modelHandle);
	//パーツモデルの単位スケール差を補正する(回転・拡縮成分のみ)
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 3; ++j)
		{
			partMat.m[i][j] *= m_status.leftArmModelScale;
		}
	}
	VECTOR bonePos = MV1GetFramePosition(m_modelHandle, m_status.leftArmFrame);
	//上方向＋敵の右方向に飛び上がらせる
	Vector3 initialVel = Vector3(0, kPartJumpUpSpeed, 0) + GetForward().Cross(Vector3(0, 1, 0)) * kPartJumpSideSpeed;
	m_leftArmPart->Break(partMat, Vector3::FromDxLibVector(bonePos), initialVel);

	//本体の左腕はボーンを縮めて消す
	MATRIX scaleMat = MMult(MGetScale(VGet(kBreakPartScale, kBreakPartScale, kBreakPartScale)),
		MV1GetFrameBaseLocalMatrix(m_modelHandle, m_status.leftArmFrame));
	MV1SetFrameUserLocalMatrix(m_modelHandle, m_status.leftArmFrame, scaleMat);
	m_isBreakLeftArm = true;
}

void EnemyGunner::SetUpBreakHead()
{
	//切り落とした頭のモデルを、本体の向きのまま頭ボーンの付け根に置く
	MATRIX partMat = MV1GetMatrix(m_modelHandle);
	//パーツモデルの単位スケール差を補正する(回転・拡縮成分のみ)
	for (int i = 0; i < 3; ++i)
	{
		for (int j = 0; j < 3; ++j)
		{
			partMat.m[i][j] *= m_status.headModelScale;
		}
	}
	VECTOR bonePos = MV1GetFramePosition(m_modelHandle, m_status.headFrame);
	//上方向＋敵の右方向に飛び上がらせる
	Vector3 initialVel = Vector3(0, kPartJumpUpSpeed, 0) + GetForward().Cross(Vector3(0, 1, 0)) * kPartJumpSideSpeed;
	m_headPart->Break(partMat, Vector3::FromDxLibVector(bonePos), initialVel);

	//本体の頭はボーンを縮めて消す
	MATRIX scaleMat = MMult(MGetScale(VGet(kBreakPartScale, kBreakPartScale, kBreakPartScale)),
		MV1GetFrameBaseLocalMatrix(m_modelHandle, m_status.headFrame));
	MV1SetFrameUserLocalMatrix(m_modelHandle, m_status.headFrame, scaleMat);
	m_isBreakHead = true;
}
