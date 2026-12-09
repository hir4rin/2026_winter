#include "PlayerStateSkillAttack.h"
#include "Character/Player/Player.h"
#include "Main/Game.h"
#include "Main/Input.h"
#include "Collision/AttackCol.h"
#include "Collision/SkillAttackCol.h"
#include "Collision/SphereShape.h"
#include "Collision/CollisionManager.h"
#include "Battle/BattleManager.h"
#include "Battle/ResultRecorder.h"
#include "Main/System.h"
#include "EffekseerForDXLib.h"
#include "Character/Enemy/EnemyBase.h"
#include <algorithm>

namespace
{
	//CSVの遷移フレームが空欄(-1)のときに使うデフォルトの進行率
	constexpr float kDefaultComboInputStartRate = 0.2f;//コンボ入力受付開始
	constexpr float kDefaultComboInputEndRate = 0.8f;//コンボ入力受付終了
	constexpr float kDefaultCancelRate = 0.5f;//予約済みの次のコンボに移行する
	constexpr float kDefaultActionCancelRate = 0.5f;//回避・ジャンプ・確殺でキャンセルできる

	constexpr float kEffectTriggerTime = 0.2f;//エフェクトを出すタイミング
	constexpr float kEffect2TriggerTime = 0.4f;//エフェクトを出すタイミング
	const Vector3 kSkillEffectOffset = Vector3(0.0f, 100.0f, 0.0f);//スキル攻撃エフェクトのオフセット

	//スキル1,2の分身エフェクト(GhostDash/GhostDash3D)
	constexpr float kGhostDashScale = 30.0f;//分身モデルは1/20で作っているので20倍して元の大きさに戻す
	constexpr float kGhostLaunchScale = 20.0f;//スキル0の白い分身(1/20で作っている)
	constexpr float kGhostDashForwardDistance = 0.0f;//プレイヤーの正面にずらす距離//SceneMainの確認用(F5/F6)では300

	//スキル1用の攻撃判定
	constexpr float kSkillAttackColRadius = 150.0f;//半径//とりあえず通常攻撃と同じ
	const Vector3 kSkillAttackColOffset = Vector3(0.0f, 100.0f, 0.0f);//敵の足元だと低いので上にずらす

	const char* const kKessatsuPoseAnim = "Dodge_Combat_F";//分身の姿勢のアニメ
	constexpr float kKessatsuPoseFrame = 13.0f;//分身の姿勢のフレーム
}

PlayerStateSkillAttack::PlayerStateSkillAttack(std::weak_ptr<Player> player, AttackType type):
	PlayerStateAttackBase(player), m_attackType(type)
{
}

PlayerStateSkillAttack::~PlayerStateSkillAttack()
{
}

void PlayerStateSkillAttack::Enter()
{
	auto player = m_owner.lock();
	if (!player) return;
	//落下禁止を有効化
	player->SetPreventFall(true);
	//攻撃の方向を決める(入力→ロックオン→内部ターゲット)
	DecideAttackDirection();
	if (auto recorder = System::GetInstance().GetBattleMgr()->GetResultRecorder().lock()) recorder->AddTechnique(ResultData::Technique::Skill);

	//スキル攻撃の何段目を再生するか決める
	int currentComboIndex = SelectAnimInit();
	const ComboNode& node = player->m_comboChain[currentComboIndex];
	//スキルを出した音//打ち上げから自動でつながるスキル1は鳴らさない
	if (currentComboIndex != ComboIndex::SkillAttack1)
	{
		System::GetInstance().GetSoundManager().PlaySE("SkillStart");
	}
	//スキル1,2は分身の姿勢で止めておく
	if (IsSkillAttack1(currentComboIndex) || currentComboIndex == ComboIndex::SkillAttack2 || currentComboIndex == ComboIndex::SkillLightAttack1
		|| currentComboIndex == ComboIndex::SkillLightAttack2)
	{
		player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, kKessatsuPoseAnim, false, 0.0f, -1.0f, kKessatsuPoseFrame, 0.0f);
	}
	else
	{
		player->m_anim.ChangeAnimWithModelHandle(player->m_modelHandle, node.animName, false, node.animTimeScale, node.endFrame, 0.0f, node.blendFrame);
	}

	//初期化
	m_frame = 0.0f;
	m_frameSpeed = node.animTimeScale;
	const float total = player->m_anim.GetAnimTotalFrame(node.animName);
	//csvのendFrameが負の値なら総フレーム数を使う、総フレーム数を超える場合は総フレーム数に収める
	m_endFrame = (node.endFrame < 0.0f) ? total : (std::min)(node.endFrame, total);

	//打ち上げは上昇をプログラム(moveSpeedY)で行うので、アニメーションの上昇を見た目から消す
	if (currentComboIndex == ComboIndex::SkillAttack0)
	{
		//player->m_anim.SetRootMotionEnable(RootMotionCancel::Up);
	}
	if (currentComboIndex == ComboIndex::AirSkillAttack1)
	{
		//内部ターゲットの敵が地上にいるなら
	}


	//スキル1,2はモデルを消して、代わりに分身エフェクトを出す
	PlayGhostEffect(currentComboIndex);
	//スキル0は踏み込みに白い分身を残す
	if (currentComboIndex == ComboIndex::SkillAttack0)PlayLaunchGhost();

	//打ち上げから続くスキル1以外はカメラの注視点を通常に戻す
	InitLaunchCamera(currentComboIndex);

	//上下差がある攻撃の時はここで初速を決めておく//実際に動き出すのはmoveStartFrameから(AttackMoveMent)
	InitVerticalMove(node);
	//攻撃データと当たり判定を生成する//最初は無効
	CreateAttackCol(node);
	//地上スキル1だけ分身のところに判定を出す//m_attackDataを使うのでCreateAttackColの後
	//空中版は上昇しないので普通のm_attackColでいい(多段ヒットもAttackMoveMentのほうでやってる)
	if (currentComboIndex == ComboIndex::SkillAttack1)
	{
		CreateSkillAttackCol();
		//分身の判定が多段を出すので要らない//m_lastAttackWindowを取り合って毎フレーム当たり直す
		ReleaseDropAttackCol();
	}
}

void PlayerStateSkillAttack::Update()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto& input = Input::GetInstance();

	//血殺の姿勢の間は移動も判定も通さない
	if (m_isKessatsuPose)
	{
		if (System::GetInstance().GetBattleMgr()->GetIsUltimating())
		{
			player->m_anim.Update();
			return;
		}
		EndSkill();
		return;
	}

	//攻撃中の移動処理
	AttackMoveMent();
	//スキル1の判定//AttackMoveMentがm_attackColをONにしてくるので、その後で消す(スキル1のみ
	UpdateSkillAttackCol();
	//エフェクトを出す
	EffectCheck();
	//分身エフェクトをプレイヤーに追従させる
	UpdateGhostEffect();

	const ComboNode& currentNode = player->m_comboChain[player->m_comboInfo.currentComboIndex];
	float nowFrame = m_frame;
	float actionCancelFrame = ResolveTransitionFrame(currentNode.actionCancelFrame, kDefaultActionCancelRate);
	float cancelFrame = ResolveTransitionFrame(currentNode.cancelFrame, kDefaultCancelRate);

	//打ち上げ(スキル0)は入力を受け付けず、cancelFrameを過ぎたら自動で次のスキル攻撃へ移行する
	if (currentNode.index == ComboIndex::SkillAttack0)
	{
		//打ち上げが当たったら、カメラの注視点のYを打ち上げた敵に合わせる
		UpdateLaunchCamera();
		//白い分身の出る位置をついてこさせる
		UpdateLaunchGhost();
		if (nowFrame >= cancelFrame && player->m_comboInfo.isHit)
		{
			//ゲージは打ち上げに入るときに減らしているので、ここでは減らさない
			StartNextSkill(ComboIndex::SkillAttack1);
			return;
		}
		else if (nowFrame >= cancelFrame && !player->m_comboInfo.isHit)
		{
			//Idleに戻す
			if (input.IsLeftStickInput())
			{
				//入力があればMove状態に遷移する
				player->ChangeState(std::make_shared<PlayerStateMove>(m_owner));
				return;
			}
			else
			{
				player->ChangeState(std::make_shared<PlayerStateIdle>(m_owner));
				return;
			}
		}
			
		//アニメーションの更新
		AdvanceFrame();
		return;
	}

	//落下攻撃(スキル3)は、アニメーションやコンボ入力に関係なく地面に着くまで続ける
	if (currentNode.moveSpeedY < 0)
	{
		if (player->IsFloor())
		{
			LandFallSkill();
			return;
		}
		//アニメーションの更新
		AdvanceFrame();
		return;
	}

	//血殺中は入力も遷移もしない
	if (System::GetInstance().GetBattleMgr()->GetIsUltimating())
	{
		AdvanceFrame();
		return;
	}

	//旗が立ったらキャンセルせず、終わりで血殺
	if (player->IsKessatsuReserved())
	{
		if (m_frame >= m_endFrame)
		{
			StartKessatsu();
			return;
		}
		AdvanceFrame();
		return;
	}

	//コンボ予約の入力を取る//予約を取ったらもうここは通らないようにする
	AttackInputCheck();

	//actionCancelFrameを過ぎたら、回避・ジャンプ・確殺でキャンセルできる
	//コンボ段数のリセットはExitで行う
	if (nowFrame >= actionCancelFrame && player->IsFloor())
	{
		//確殺
		if (!input.IsTriggered("LB") && input.IsTriggered("Y") && player->CanPartBrokenFinish())
		{
			player->ChangeState(std::make_shared<PlayerStatePartBrokenKill>(m_owner));
			return;
		}
		//回避
		if (input.IsTriggered("B"))
		{
			player->ChangeState(std::make_shared<PlayerStateDodge>(m_owner));
			return;
		}
		//ジャンプ
		if (input.IsTriggered("A"))
		{
			player->m_rb.m_vel.y = 0.0f;
			player->ChangeState(std::make_shared<PlayerStateJump>(m_owner));
			return;
		}
	}

	//cancelFrameを過ぎたら、予約済みの攻撃に移行
	if (nowFrame >= cancelFrame && m_isComboInputReserved)
	{
		m_isComboInputReserved = false;//コンボ入力の予約を解除する
		//スキル攻撃の次の段へ//同じクラスなのでコンボ段数を引き継ぐ
		if (m_nextAttackType == AttackType::SkillHeavyAttack)
		{
			//スキル攻撃2,3はここでスキルゲージを減らす
			player->AddSkillGauge(-player->kSkillAttackGaugeCost);
			StartNextSkill(m_nextComboIndex);
			return;
		}
		//弱・強攻撃へ//別クラスなのでExitでコンボ段数をNoneに戻し、PlayerStateAttack側で地上/空中の1段目を選ばせる
		player->ChangeState(std::make_shared<PlayerStateAttack>(m_owner, m_nextAttackType));
		return;
	}

	//コンボ予約がなく、アニメーションが終わったとき
	if (m_frame >= m_endFrame)
	{
		EndSkill();
		return;
	}

	//アニメーションの更新
	AdvanceFrame();
}

void PlayerStateSkillAttack::Exit()
{
	//スキル攻撃の次の段への遷移以外で抜けたときは、コンボ段数をリセットする
	//PlayerStateAttackへ移るときもここでNoneに戻すので、通常攻撃は1段目から始まる
	auto player = m_owner.lock();
	if (player)
	{
		//落下禁止を無効化
		player->SetPreventFall(false);
		player->m_comboInfo.isHit = false;
		player->ClearKessatsuReserve();

		if (!m_isComboTransition)
		{
			player->m_comboInfo.currentComboIndex = ComboIndex::None;//攻撃していない状態に戻す
			player->m_isCameraFocusOverride = false;//カメラの注視点を通常に戻す
		}
	}

	//分身エフェクトを止めて、モデルを表示に戻す//次の段で必要ならEnterでまた消す
	StopGhostEffect();

	//攻撃の当たり判定を削除する
	ReleaseAttackCol();
	ReleaseSkillAttackCol();
}

void PlayerStateSkillAttack::DebugDraw()
{
	auto player = m_owner.lock();
	if (!player) return;
	DrawFormatString(10, 10, GetColor(255, 255, 255), "PlayerState:SkillAttack");
	DrawFormatString(10, 30, GetColor(255, 255, 255), "ComboIndex:%d", player->m_comboInfo.currentComboIndex);
	if (m_attackCol)DrawFormatString(10, 50, GetColor(255, 255, 255), "m_attackCol Active:%d", m_attackCol->GetIsActive());
	DrawFormatString(10, 70, GetColor(255, 255, 255), "isHit:%d", player->m_comboInfo.isHit);
	if (m_skillAttackCol)DrawFormatString(10, 90, GetColor(255, 255, 255), "m_skillAttackCol Active:%d", m_skillAttackCol->GetIsActive());
}

void PlayerStateSkillAttack::AttackInputCheck()
{
	auto player = m_owner.lock();
	if (!player) return;
	auto& input = Input::GetInstance();
	//既に予約があるならリターン
	if (m_isComboInputReserved) return;

	//現在のコンボノードを取得
	const ComboNode& currentNode = player->m_comboChain[player->m_comboInfo.currentComboIndex];

	//攻撃の入力を受け付けるか
	float inputStartFrame = ResolveTransitionFrame(currentNode.comboInputStartFrame, kDefaultComboInputStartRate);
	float inputEndFrame = ResolveTransitionFrame(currentNode.comboInputEndFrame, kDefaultComboInputEndRate);
	float nowFrame = m_frame;
	bool canInput = nowFrame >= inputStartFrame && nowFrame <= inputEndFrame;//コンボ入力受付時間内かどうか
	if (!canInput)return;//コンボ入力受付時間外なら、ここで処理を終える

	//スキル攻撃の次の段//弱スキルはLB+X、強スキルはLB+Y
	if (input.IsPressed("LB") && input.IsTriggered(m_attackType == AttackType::SkillLightAttack ? "X" : "Y"))
	{
		//スキル攻撃ができるかどうか//ゲージは移行するときに減らす
		if (!player->CanSkillAttack(false))return;
		//弱攻撃ボタンでつながる次のコンボがあるか
		if (currentNode.nextWeakAttack.empty())return;
		m_nextComboIndex = currentNode.nextWeakAttack[0];//次のコンボ番号をセットする//今回は1つしかないので、0番目をセットする
		m_nextAttackType = AttackType::SkillHeavyAttack;
		m_isComboInputReserved = true;//コンボ入力が予約されているフラグを立てる
	}
	//強攻撃につなぐ//地上なら強攻撃1、空中なら空中強攻撃1(PlayerStateAttack側で選ぶ)
	else if (!input.IsPressed("LB") && input.IsTriggered("Y"))
	{
		m_nextAttackType = AttackType::heavyAttack;
		m_isComboInputReserved = true;//コンボ入力が予約されているフラグを立てる
	}
	//弱攻撃につなぐ//地上なら弱攻撃1、空中なら空中弱攻撃1(PlayerStateAttack側で選ぶ)
	else if (!input.IsPressed("LB") && input.IsTriggered("X"))
	{
		//空中で既に弱攻撃をしていたらつながない
		if (!player->IsFloor() && player->m_comboInfo.isAirAttack)return;
		m_nextAttackType = AttackType::lightAttack;
		m_isComboInputReserved = true;//コンボ入力が予約されているフラグを立てる
	}
}

int PlayerStateSkillAttack::SelectAnimInit()
{
	auto player = m_owner.lock();
	if (!player)return -1;

	int currentComboIndex = player->m_comboInfo.currentComboIndex;//現在のコンボインデックスを取得する
	//スキル攻撃の次の段から来たとき以外(None、または他のステートの段数が残っていたとき)は、最初から始める
	if (!IsSkillComboIndex(currentComboIndex))
	{
		//スキル弱攻撃なら
		if (m_attackType == AttackType::SkillLightAttack)
		{
			if (player->IsFloor())
			{
				currentComboIndex = ComboIndex::SkillLightAttack1;
			}
			else
			{
				currentComboIndex = ComboIndex::AirSkillAttack1;
			}

		}
		else if (m_attackType == AttackType::SkillHeavyAttack)
		{
			//地上なら打ち上げ(スキル0)から、空中なら空中版のスキル攻撃1(y軸の移動なし)から
			if (player->IsFloor())
			{
				currentComboIndex = ComboIndex::SkillAttack0;
			}
			else
			{
				currentComboIndex = ComboIndex::AirSkillAttack1;
			}
			
		}
		//現在のコンボの段数を更新する
		player->m_comboInfo.currentComboIndex = currentComboIndex;
		//前の攻撃(着地の衝撃など)で当たったフラグが残っていることがあるので戻す//残っていると突進しない
		player->m_comboInfo.isHit = false;
	
	}
	//空中でスキル攻撃をしたフラグを立てる(着地するまでもう一度スキルは出せない)
	//地上にいる間はPlayer::Updateで毎フレームfalseに戻るので、打ち上げ後のスキル攻撃1に入ったときに立つ
	if (!player->IsFloor())player->m_comboInfo.isAirSkillAttack = true;
	return currentComboIndex;
}

void PlayerStateSkillAttack::StartNextSkill(int nextComboIndex)
{
	auto player = m_owner.lock();
	if (!player) return;
	//範囲外だったら早期リターン
	if (nextComboIndex < 0 || nextComboIndex >= player->m_comboChain.size())return;
	player->m_comboInfo.currentComboIndex = nextComboIndex;//現在のコンボの段数を更新
	player->m_comboInfo.isHit = false;
	m_isComboTransition = true;//Exitでコンボ段数をリセットしないようにする
	player->ChangeState(std::make_shared<PlayerStateSkillAttack>(m_owner, m_attackType));
}

void PlayerStateSkillAttack::PlayGhostEffect(int comboIndex)
{
	auto player = m_owner.lock();
	if (!player) return;

	//スキル1はGhostDash、スキル2はGhostDash3D、スキル3は落下中の分身、弱スキル1〜3はGleamLight//それ以外は分身を出さない
	AsyncData effectKey;
	if (IsSkillAttack1(comboIndex))effectKey = AsyncData::DebugGhostDashEffect;
	else if (comboIndex == ComboIndex::SkillAttack2)effectKey = AsyncData::DebugGhostDash3DEffect;
	else if (comboIndex == ComboIndex::SkillAttack3)effectKey = AsyncData::GhostSkill3FallEffect;
	else if (comboIndex == ComboIndex::SkillLightAttack1)effectKey = AsyncData::DebugGleamLight1Effect;
	else if (comboIndex == ComboIndex::SkillLightAttack2)effectKey = AsyncData::DebugGleamLight2Effect;
	else if (comboIndex == ComboIndex::SkillLightAttack3)effectKey = AsyncData::DebugGleamLight3Effect;
	else return;

	//分身エフェクトが出ている間はモデルを描画しない
	player->m_isSkillInvisible = true;
	m_ghostComboIndex = comboIndex;
	m_ghostEffectHandle = PlayEffekseer3DEffect(System::GetInstance().GetHandle(effectKey));
	SetScalePlayingEffekseer3DEffect(m_ghostEffectHandle, kGhostDashScale, kGhostDashScale, kGhostDashScale);
	UpdateGhostEffect();//最初の座標と向きを合わせる
}

void PlayerStateSkillAttack::UpdateGhostEffect()
{
	if (m_ghostEffectHandle == -1)return;
	auto player = m_owner.lock();
	if (!player) return;

	const Vector3 forward = player->m_targetVec;
	const Vector3 pos = GetSkillEffectBasePos() + forward * kGhostDashForwardDistance;
	SetPosPlayingEffekseer3DEffect(m_ghostEffectHandle, pos.x, pos.y, pos.z);
	//スキル3の分身はプレイヤーのモデルの代わりなので、モデルと同じ向きにする
	//分身はゲーム内ではモデルと逆を向くので、180度ずらす
	if (player->m_comboInfo.currentComboIndex == ComboIndex::SkillAttack3)
	{
		SetRotationPlayingEffekseer3DEffect(m_ghostEffectHandle, 0.0f, player->m_rotAngleY + DX_PI_F, 0.0f);
		return;
	}
	//弱スキル3(GleamLight3)はゲームでは逆を向くので、180度ずらす//弱1,2は強スキルの分身と同じ向き
	if (player->m_comboInfo.currentComboIndex == ComboIndex::SkillLightAttack3)
	{
		SetRotationPlayingEffekseer3DEffect(m_ghostEffectHandle, 0.0f, atan2f(forward.x, forward.z) + DX_PI_F, 0.0f);
		return;
	}
	//プレイヤーと同じ向きにする
	SetRotationPlayingEffekseer3DEffect(m_ghostEffectHandle, 0.0f, atan2f(forward.x, forward.z), 0.0f);
}

void PlayerStateSkillAttack::PlayLaunchGhost()
{
	m_launchGhostHandle = PlayEffekseer3DEffect(System::GetInstance().GetHandle(AsyncData::GhostLaunchEffect));
	SetScalePlayingEffekseer3DEffect(m_launchGhostHandle, kGhostLaunchScale, kGhostLaunchScale, kGhostLaunchScale);
	UpdateLaunchGhost();
}

void PlayerStateSkillAttack::UpdateLaunchGhost()
{
	if (m_launchGhostHandle == -1)return;
	auto player = m_owner.lock();
	if (!player) return;
	const Vector3 pos = player->m_rb.m_pos;
	SetPosPlayingEffekseer3DEffect(m_launchGhostHandle, pos.x, pos.y, pos.z);
	SetRotationPlayingEffekseer3DEffect(m_launchGhostHandle, 0.0f, player->m_rotAngleY, 0.0f);
}

void PlayerStateSkillAttack::LandFallSkill()
{
	auto player = m_owner.lock();
	if (!player) return;

	player->m_isGround = true;//地面にいる状態にする
	player->m_rb.m_vel = Vector3(0, 0, 0);
	m_attackCol->SetIsActive(false);//攻撃の当たり判定を無効にする
	if (m_dropAttackCol)m_dropAttackCol->SetIsActive(false);//追加ヒットも着地で終わり//消すのはExitのReleaseAttackCol
	//着地の衝撃の当たり判定を置く(空中強攻撃の着地と同じ)
	InpuctAttackSetUp();

	//落下中の分身を止める
	StopGhostEffect();
	//着地した位置に、着地の分身と閃光を出す
	const Vector3 pos = player->m_rb.m_pos;
	int impactHandle = PlayEffekseer3DEffect(System::GetInstance().GetHandle(AsyncData::GhostSkill3ImpactEffect));
	SetPosPlayingEffekseer3DEffect(impactHandle, pos.x, pos.y, pos.z);
	SetRotationPlayingEffekseer3DEffect(impactHandle, 0.0f, player->m_rotAngleY + DX_PI_F, 0.0f);//落下中の分身と同じく180度ずらす
	SetScalePlayingEffekseer3DEffect(impactHandle, kGhostDashScale, kGhostDashScale, kGhostDashScale);

	//空中強攻撃と同じ着地モーション・硬直にする
	player->ChangeState(std::make_shared<PlayerStateAttackLanding>(m_owner, AttackType::heavyAttack));
}

Vector3 PlayerStateSkillAttack::GetSkillEffectBasePos()
{
	auto player = m_owner.lock();
	if (!player) return Vector3();

	//敵に合わせるのはスキル0,1と弱スキル1,2だけ//それ以外はプレイヤーの位置
	int comboIndex = player->m_comboInfo.currentComboIndex;
	const bool isLightGhost = comboIndex == ComboIndex::SkillLightAttack1 || comboIndex == ComboIndex::SkillLightAttack2;
	if (comboIndex != ComboIndex::SkillAttack0 && !IsSkillAttack1(comboIndex) && !isLightGhost)return player->m_rb.m_pos;

	//打ち上げ(スキル0)で当てた敵//いなければ攻撃の対象(ロックオン対象 or 内部ターゲット)
	auto enemy = player->m_cameraFocusEnemy.lock();
	if (!enemy || enemy->GetIsLifeZero())enemy = player->GetAttackTarget();
	if (enemy && !enemy->GetIsLifeZero())return enemy->GetRigidBody().GetPos();
	//敵がいないときはプレイヤーの位置
	return player->m_rb.m_pos;
}

void PlayerStateSkillAttack::StopGhostEffect()
{
	auto player = m_owner.lock();
	if (player)player->m_isSkillInvisible = false;//モデルを表示に戻す

	if (m_ghostEffectHandle == -1)return;
	//弱スキル1〜3は止めない//次の段へ移っても出した分身は最後まで斬り抜けて消える//弱3は着地の余韻を最後まで残す
	if (m_ghostComboIndex == ComboIndex::SkillLightAttack1 || m_ghostComboIndex == ComboIndex::SkillLightAttack2
		|| m_ghostComboIndex == ComboIndex::SkillLightAttack3)
	{
		m_ghostEffectHandle = -1;
		return;
	}
	if (player && player->m_comboInfo.currentComboIndex == ComboIndex::SkillAttack3)
	{
		//スキル3は落下中の分身だけ消して、出し終えた残像はその場で消えるまで残す
		GetEffekseer3DManager()->StopRoot(m_ghostEffectHandle);
	}
	else
	{
		StopEffekseer3DEffect(m_ghostEffectHandle);
	}
	m_ghostEffectHandle = -1;
}

void PlayerStateSkillAttack::InitLaunchCamera(int comboIndex)
{
	auto player = m_owner.lock();
	if (!player) return;

	//打ち上げから続くスキル1:スキル0が当たっていれば、敵に合わせた注視点をそのまま続ける
	//続ける場合は何もせずリターン
	if (comboIndex == ComboIndex::SkillAttack1 && player->m_isCameraFocusOverride)return;
	//それ以外(スキル0の開始、空中から直接スキル1、スキル2以降)は通常の注視点//スキル0は当たったらUpdateLaunchCameraで上書きする
	player->m_isCameraFocusOverride = false;
	player->m_cameraFocusEnemy.reset();
}

void PlayerStateSkillAttack::UpdateLaunchCamera()
{
	auto player = m_owner.lock();
	if (!player) return;
	//既に上書き中、またはまだ当たっていないなら何もしない
	if (player->m_isCameraFocusOverride)return;
	if (!player->m_comboInfo.isHit)return;
	//isHitは攻撃の対象(ロックオン対象 or 内部ターゲット)に当たったときに立つので、その敵を注視する
	auto enemy = player->GetAttackTarget();
	if (!enemy)return;
	player->m_cameraFocusEnemy = enemy;
	player->m_isCameraFocusOverride = true;
}

void PlayerStateSkillAttack::EffectCheck()
{
	//PlayerStateAttackから移動(コメントアウトのまま)
	//auto player = m_owner.lock();
	//if (!player)return;
	//int currentComboIndex = player->m_comboInfo.currentComboIndex;
	//const ComboNode& node = player->m_comboChain[currentComboIndex];
	//float rate = player->m_anim.GetAnimRate();//アニメーションの進行率を取得
	//if (currentComboIndex == ComboIndex::SkillAttack1)
	//{
	//	if (rate >= kEffectTriggerTime)
	//	{
	//		player->m_efPlayingHandle = EffectManager::GetInstance().Play(AsyncData::PlayerEffectSkill,
	//			player->m_rb.m_pos + kSkillEffectOffset, player->m_rotAngleY + DX_PI_F);
	//	}
	//	//エフェクトが出ているとき
	//	else
	//	{
	//		//座標の更新
	//		EffectManager::GetInstance().SetPos(player->m_efPlayingHandle, player->m_rb.m_pos + kSkillEffectOffset);
	//		EffectManager::GetInstance().SetRot(player->m_efPlayingHandle, player->m_rotAngleY + DX_PI_F);
	//	}
	//}
	//if (currentComboIndex == ComboIndex::SkillAttack2)
	//{
	//	if (rate >= kEffect2TriggerTime)
	//	{
	//		player->m_efPlayingHandle = EffectManager::GetInstance().Play(AsyncData::PlayerEffectSkill2,
	//			player->m_rb.m_pos + kSkillEffectOffset, player->m_rotAngleY + DX_PI_F);
	//	}
	//	//エフェクトが出ているとき
	//	else
	//	{
	//		//座標の更新
	//		EffectManager::GetInstance().SetPos(player->m_efPlayingHandle, player->m_rb.m_pos + kSkillEffectOffset);
	//		EffectManager::GetInstance().SetRot(player->m_efPlayingHandle, player->m_rotAngleY + DX_PI_F);
	//	}
	//}
	//if (currentComboIndex == ComboIndex::SkillAttack3)
	//{
	//	if (rate >= kEffect2TriggerTime)
	//	{
	//		player->m_efPlayingHandle = EffectManager::GetInstance().Play(AsyncData::PlayerEffectSkill3,
	//			player->m_rb.m_pos + kSkillEffectOffset, player->m_rotAngleY + DX_PI_F);
	//	}
	//	//エフェクトが出ているとき
	//	else
	//	{
	//		//座標の更新
	//		EffectManager::GetInstance().SetPos(player->m_efPlayingHandle, player->m_rb.m_pos + kSkillEffectOffset);
	//		EffectManager::GetInstance().SetRot(player->m_efPlayingHandle, player->m_rotAngleY + DX_PI_F);
	//	}
	//}
}

bool PlayerStateSkillAttack::IsSkillComboIndex(int comboIndex)
{
	return comboIndex == ComboIndex::SkillAttack0 ||
		comboIndex == ComboIndex::SkillAttack1 ||
		comboIndex == ComboIndex::SkillAttack2 ||
		comboIndex == ComboIndex::SkillAttack3 ||
		comboIndex == ComboIndex::AirSkillAttack1 ||
		comboIndex == ComboIndex::SkillLightAttack1 ||
		comboIndex == ComboIndex::SkillLightAttack2 ||
		comboIndex == ComboIndex::SkillLightAttack3;
}

bool PlayerStateSkillAttack::IsSkillAttack1(int comboIndex)
{
	//打ち上げから続く地上版と、空中から直接出す空中版(y軸の移動なし)
	return comboIndex == ComboIndex::SkillAttack1 ||
		comboIndex == ComboIndex::AirSkillAttack1;
}

void PlayerStateSkillAttack::CreateSkillAttackCol()
{
	auto player = m_owner.lock();
	if (!player) return;

	//攻撃データはCreateAttackColで作ったやつをそのまま使う//攻撃力とかはCSVのスキル1の値
	m_skillAttackCol = std::make_shared<SkillAttackCol>(m_owner, player->m_attackData);
	m_skillAttackCol->SetPos(GetSkillEffectBasePos());//最初のフレームから分身の位置に置いとく
	m_skillAttackCol->ColInit({
		.pos = GetSkillEffectBasePos(),
		.offset = kSkillAttackColOffset,
		.shape = std::make_unique<SphereShape>(kSkillAttackColRadius),
		.tag = {Collider::Faction::Player, Collider::ColRole::Attack},
		.isActive = false,
		.isTrigger = true
		});//最初は無効//UpdateSkillAttackColでフレームを見てONにする
}

void PlayerStateSkillAttack::UpdateSkillAttackCol()
{
	//スキル1以外は持ってないので何もしない
	if (!m_skillAttackCol) return;
	auto player = m_owner.lock();
	if (!player) return;

	//プレイヤー側の判定は使わない//上昇中ずっとONになるのでここで消す
	m_attackCol->SetIsActive(false);

	//ラストヒットの演出中は判定を出さない(AttackMoveMentと同じ)
	if (System::GetInstance().GetBattleMgr()->GetIsLastHitEventPlaying())
	{
		m_skillAttackCol->SetIsActive(false);
		return;
	}

	//分身と同じ位置に置く//スキル1は打ち上げた敵の位置
	m_skillAttackCol->SetPos(GetSkillEffectBasePos());

	//タイミングは上昇とは関係なくCSVのフレームで決める//空中版と同じタイミングになる
	//多段ヒットもm_attackColと同じ処理を通す
	//m_lastAttackWindowは共有だけど、地上スキル1はm_attackCol側で区間を見てないのでかぶらない
	const ComboNode& node = player->m_comboChain[player->m_comboInfo.currentComboIndex];
	bool isInWindow = UpdateAttackWindow(*m_skillAttackCol, node);
	m_skillAttackCol->SetIsActive(isInWindow);
}

void PlayerStateSkillAttack::ReleaseSkillAttackCol()
{
	//ReleaseAttackColと同じ消し方
	if (m_skillAttackCol)
	{
		CollisionManager::GetInstance().ReleaseCollider(m_skillAttackCol);
		m_skillAttackCol->SetIsActive(false);
		m_skillAttackCol->SetLifeTimeLimited();
		m_skillAttackCol.reset();
	}
}

void PlayerStateSkillAttack::AdvanceFrame()
{
	auto player = m_owner.lock();
	if (!player) return;

	//自前のフレームを進める//m_frameSpeedはCSVのanimTimeScaleで決まる
	float frame = m_frame + System::GetInstance().GetTimeScale() * m_frameSpeed;

	m_frame = (std::min)(frame, m_endFrame);
	player->m_anim.Update();
}

void PlayerStateSkillAttack::EndSkill()
{
	auto player = m_owner.lock();
	if (!player) return;
	player->m_rb.m_vel.y = 0.0f;//y軸の速度を0に戻す
	if (!player->IsFloor())//空中は落下状態に移行
	{
		player->ChangeState(std::make_shared<PlayerStateFall>(m_owner));
		return;
	}
	if (Input::GetInstance().IsLeftStickInput())
	{
		player->ChangeState(std::make_shared<PlayerStateMove>(m_owner));
		return;
	}
	player->ChangeState(std::make_shared<PlayerStateIdle>(m_owner));
}

void PlayerStateSkillAttack::StartKessatsu()
{
	auto player = m_owner.lock();
	if (!player) return;
	m_isKessatsuPose = true;
	StopGhostEffect();//分身を消してモデルを出す
	player->m_rb.m_vel = Vector3(0, 0, 0);
	m_attackCol->SetIsActive(false);
	if (m_skillAttackCol)m_skillAttackCol->SetIsActive(false);
	player->StartSkillKessatsu(player->GetKessatsuPos());
}
