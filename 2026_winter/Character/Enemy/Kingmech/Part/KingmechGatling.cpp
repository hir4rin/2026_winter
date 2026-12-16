#include "KingmechGatling.h"
#include "Character/Enemy/Kingmech/BossEnemyKingmech.h"
#include "Main/System.h"
#include "Render/ModelShaderManager.h"
#include "Render/EffectManager.h"
#include <algorithm>

namespace
{
	const char* kBossMeshFrameName = "polySurface789";//ボスのモデルのガトリングのメッシュのフレーム
	const char* kBossArmFrameName = "lowerarm_r";//ガトリングが付いている骨
	const VECTOR kArmOffset = VGet(-52.542f, -5.352f, 3.009f);//lowerarm_rからガトリングの真ん中まで//tools/KingmechGatling の extract_log

	//補給
	constexpr float kSupplyFrame = 30.0f;//落ちてくる長さ
	constexpr float kSupplyHeight = 2250.0f;//落ち始める高さ
	constexpr float kSupplyEffectScale = 12.0f;//付いたときの爆発の大きさ
}

KingmechGatling::KingmechGatling(std::weak_ptr<BossEnemyKingmech> owner) :
	m_owner(owner)
{
	auto boss = m_owner.lock();
	if (!boss)return;

	m_modelHandle = MV1DuplicateModel(System::GetInstance().GetHandle(AsyncData::KingmechGatlingModel));
	const int bossModel = boss->m_modelHandle;
	m_bossMeshIndex = MV1GetFrameMesh(bossModel, MV1SearchFrame(bossModel, kBossMeshFrameName), 0);
	m_bossArmFrame = MV1SearchFrame(bossModel, kBossArmFrameName);
}

KingmechGatling::~KingmechGatling()
{
	MV1DeleteModel(m_modelHandle);
}

void KingmechGatling::Update()
{
	if (m_phase == Phase::Supply)UpdateSupply();
}

void KingmechGatling::Draw()
{
	Draw(MGetIdent());
}

void KingmechGatling::Draw(const MATRIX& extra)
{
	//付いている間はボスのメッシュ・無い間は描かない//補給中だけ自分で描く
	if (m_phase != Phase::Supply)return;
	MV1SetMatrix(m_modelHandle, MMult(CalcSupplyMatrix(), extra));
	ModelShaderManager::GetInstance().DrawModel(m_modelHandle);
}

MATRIX KingmechGatling::CalcArmMatrix()const
{
	auto boss = m_owner.lock();
	if (!boss)return MGetIdent();
	return MMult(MGetTranslate(kArmOffset), MV1GetFrameLocalWorldMatrix(boss->m_modelHandle, m_bossArmFrame));
}

void KingmechGatling::Detach()
{
	if (m_phase != Phase::Attached)return;
	auto boss = m_owner.lock();
	if (!boss)return;
	//骨ごとは消せないのでメッシュを消す
	MV1SetMeshVisible(boss->m_modelHandle, m_bossMeshIndex, FALSE);
	m_phase = Phase::Gone;
}

void KingmechGatling::StartSupply()
{
	if (m_phase != Phase::Gone)return;
	m_frame = 0.0f;
	m_phase = Phase::Supply;
}

void KingmechGatling::DebugRemove()
{
	Detach();
}

void KingmechGatling::ResetForFinisher()
{
	auto boss = m_owner.lock();
	if (!boss)return;
	MV1SetMeshVisible(boss->m_modelHandle, m_bossMeshIndex, FALSE);
	m_phase = Phase::Gone;
}

void KingmechGatling::Vanish()
{
	m_phase = Phase::Gone;
}

void KingmechGatling::UpdateSupply()
{
	m_frame += System::GetInstance().GetTimeScale();
	if (m_frame >= kSupplyFrame)
	{
		FinishSupply();
	}
}

void KingmechGatling::FinishSupply()
{
	auto boss = m_owner.lock();
	if (!boss)return;

	const MATRIX mat = CalcSupplyMatrix();
	const Vector3 pos(mat.m[3][0], mat.m[3][1], mat.m[3][2]);
	EffectManager::GetInstance().Play(AsyncData::KingmechMissileExplodeEffect, pos, 0.0f, kSupplyEffectScale);
	System::GetInstance().GetSoundManager().PlaySE("BossGatlingSupply");

	//本体のメッシュに切り替える
	MV1SetMeshVisible(boss->m_modelHandle, m_bossMeshIndex, TRUE);
	m_phase = Phase::Attached;
}

MATRIX KingmechGatling::CalcSupplyMatrix()const
{
	MATRIX mat = CalcArmMatrix();
	const float t = std::clamp(m_frame / kSupplyFrame, 0.0f, 1.0f);
	mat.m[3][1] += kSupplyHeight * (1.0f - t * t);//だんだん速く
	return mat;
}
