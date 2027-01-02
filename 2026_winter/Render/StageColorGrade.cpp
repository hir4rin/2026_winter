#include "StageColorGrade.h"
#include "DxLib.h"
#include "Main/Game.h"
#include "Render/ModelShaderManager.h"
#include <algorithm>

namespace
{
	//実フレームで進める
	constexpr float kFadeInFrame = 8.0f;
	constexpr float kFadeOutFrame = 15.0f;
}

const StageColorGrade::Preset StageColorGrade::kRedPreset = { { 0.06f, 0.0f, 0.0f, 1.0f }, { 1.0f, 0.08f, 0.06f, 1.0f }, 0.02f, 0.55f, 120, 0, 0 };
const StageColorGrade::Preset StageColorGrade::kGrayPreset = { { 0.02f, 0.02f, 0.02f, 1.0f }, { 0.8f, 0.8f, 0.8f, 1.0f }, 0.02f, 0.55f, 40, 40, 40 };

void StageColorGrade::Update(bool isActive, Type type)
{
	if (isActive) m_type = type;
	const float add = isActive ? 1.0f / kFadeInFrame : -1.0f / kFadeOutFrame;
	m_rate = std::clamp(m_rate + add, 0.0f, 1.0f);
}

void StageColorGrade::DrawBackground() const
{
	if (m_rate <= 0.0f) return;

	const Preset& preset = m_type == Type::Red ? kRedPreset : kGrayPreset;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * m_rate));
	DrawBox(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), GetColor(preset.backR, preset.backG, preset.backB), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void StageColorGrade::Begin() const
{
	if (m_rate <= 0.0f) return;

	const Preset& preset = m_type == Type::Red ? kRedPreset : kGrayPreset;
	ModelShaderManager::GetInstance().SetColorGrade(preset.dark, preset.bright, preset.blackLevel, preset.whiteLevel, m_rate);
}

void StageColorGrade::End() const
{
	if (m_rate <= 0.0f) return;

	ModelShaderManager::GetInstance().ClearColorGrade();
}
