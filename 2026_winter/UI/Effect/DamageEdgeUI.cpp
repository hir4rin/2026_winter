#include "DamageEdgeUI.h"
#include "DxLib.h"
#include "Main/Game.h"
#include "Character/Player/Player.h"

namespace
{
	const char* const kImagePath = "data/UI/HUD/damage_edge.png";
	constexpr int kInFrame = 3;//濃くなるまで
	constexpr int kOutFrame = 47;//消えるまで
	constexpr float kMaxAlpha = 255.0f;
}

DamageEdgeUI::DamageEdgeUI(std::weak_ptr<Player> player) :
	m_player(player)
{
}

DamageEdgeUI::~DamageEdgeUI()
{
	DeleteGraph(m_handle);
}

void DamageEdgeUI::Init()
{
	m_handle = LoadGraph(kImagePath);
	auto player = m_player.lock();
	if (player)
	{
		m_lastDamageCount = player->GetDamageTakenCount();
	}
	m_isVisible = true;
}

void DamageEdgeUI::Update()
{
	auto player = m_player.lock();
	if (!player) return;

	//被弾回数が増えたら出し直す
	const int count = player->GetDamageTakenCount();
	if (count != m_lastDamageCount)
	{
		m_lastDamageCount = count;
		m_frame = 0;
		return;
	}
	if (m_frame < 0) return;
	++m_frame;
	if (m_frame > kInFrame + kOutFrame)
	{
		m_frame = -1;
	}
}

void DamageEdgeUI::Draw()
{
	if (m_frame < 0 || m_handle == -1) return;

	float rate = 1.0f;
	if (m_frame < kInFrame)
	{
		rate = static_cast<float>(m_frame + 1) / kInFrame;
	}
	else
	{
		rate = 1.0f - static_cast<float>(m_frame - kInFrame) / kOutFrame;
	}
	if (rate <= 0.0f) return;

	SetDrawMode(DX_DRAWMODE_BILINEAR);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kMaxAlpha * rate));
	DrawExtendGraph(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), m_handle, TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetDrawMode(DX_DRAWMODE_NEAREST);
}
