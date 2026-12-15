#include "RoarFxUI.h"
#include "DxLib.h"
#include "Main/Game.h"
#include "Main/System.h"
#include "Battle/BattleManager.h"
#include "Render/ModelShaderManager.h"
#include <algorithm>
#include <cmath>

namespace
{
	const wchar_t* const kShaderPath = L"Render/Shader/RoarFxPS.hlsl";
	constexpr int kConstantSlot = 11;//register(b11)

	constexpr int kTotalFrame = 70;//全体の長さ(吠えるアニメとほぼ同じ)
	constexpr int kFadeFrame = 20;//最後に弱める長さ

	//空気の波
	constexpr int kRingNum = 4;
	constexpr int kRingInterval = 9;//次の波までのフレーム
	constexpr float kRingLife = 34.0f;//1つの波が広がりきるまで
	constexpr float kRingMaxRadius = 1.3f;//画面の高さが1
	constexpr float kRingPower = 0.018f;//最初の波の強さ
	constexpr float kRingPowerDecay = 0.7f;//後の波ほど弱く

	//放射ブラー(震える)
	constexpr float kBlurPower = 0.06f;//吠えた瞬間
	constexpr float kBlurSustain = 0.3f;//その後に残る割合
	constexpr float kBlurDecayFrame = 8.0f;//瞬間の強さが引く速さ
	constexpr float kBlurShake = 0.35f;//震えの幅(割合)
	constexpr float kBlurShakeSpeed = 1.7f;

	constexpr float kChroma = 0.006f;//色ずれ
	constexpr float kDarken = 0.35f;//ふちの暗さ
	constexpr float kInFrame = 4.0f;//かかりきるまで
}

RoarFxUI::RoarFxUI()
{
}

RoarFxUI::~RoarFxUI()
{
	DeleteShader(m_shader);
	DeleteShaderConstantBuffer(m_constantBuffer);
	DeleteGraph(m_screen);
}

void RoarFxUI::Init()
{
	m_shader = ModelShaderManager::LoadShaderWithMacro(kShaderPath, "ps_5_0", { {nullptr, nullptr} }, false);
	m_constantBuffer = CreateShaderConstantBuffer(sizeof(FxConstant));
	m_screen = MakeScreen(Game::GetScreenWidth(), Game::GetScreenHeight(), FALSE);
	m_isVisible = true;
}

void RoarFxUI::Update()
{
	auto battle = System::GetInstance().GetBattleMgr();
	if (battle)
	{
		Vector3 pos;
		if (battle->TakeRoarFxRequest(pos))
		{
			m_frame = 0;
			m_worldPos = pos;
		}
	}
	if (m_frame < 0)return;
	m_frame++;
	if (m_frame >= kTotalFrame)
	{
		m_frame = -1;
	}
}

void RoarFxUI::Draw()
{
	if (m_frame < 0 || m_shader == -1 || m_screen == -1)return;

	//頭の位置(カメラの後ろなら前の位置のまま)
	const VECTOR world = m_worldPos.ToDxLibVector();
	if (VDot(VSub(world, GetCameraPosition()), GetCameraFrontVector()) > 0.0f)
	{
		const VECTOR screenPos = ConvWorldPosToScreenPos(world);
		m_centerU = screenPos.x / Game::GetScreenWidth();
		m_centerV = screenPos.y / Game::GetScreenHeight();
	}

	const float w = static_cast<float>(Game::GetScreenWidth());
	const float h = static_cast<float>(Game::GetScreenHeight());
	GetDrawScreenGraph(0, 0, Game::GetScreenWidth(), Game::GetScreenHeight(), m_screen);

	const float frame = static_cast<float>(m_frame);
	//入りと終わりの強さ
	float rate = (std::min)(1.0f, frame / kInFrame);
	const int remain = kTotalFrame - m_frame;
	if (remain < kFadeFrame)
	{
		rate *= static_cast<float>(remain) / kFadeFrame;
	}

	auto* c = static_cast<FxConstant*>(GetBufferShaderConstantBuffer(m_constantBuffer));
	const float shake = 1.0f + kBlurShake * sinf(frame * kBlurShakeSpeed);
	const float burst = kBlurSustain + (1.0f - kBlurSustain) * expf(-frame / kBlurDecayFrame);
	c->param[0] = kBlurPower * burst * rate * shake;
	c->param[1] = w / h;
	c->param[2] = m_centerU;
	c->param[3] = m_centerV;
	float power = kRingPower;
	for (int i = 0; i < kRingNum; ++i)
	{
		const float t = (frame - i * kRingInterval) / kRingLife;
		c->ringR[i] = 0.0f;
		c->ringA[i] = 0.0f;
		if (t > 0.0f && t < 1.0f)
		{
			//速く広がって弱まる
			c->ringR[i] = kRingMaxRadius * (1.0f - (1.0f - t) * (1.0f - t));
			c->ringA[i] = power * (1.0f - t);
		}
		power *= kRingPowerDecay;
	}
	c->param2[0] = kDarken * rate;
	c->param2[1] = kChroma * rate;
	c->param2[2] = 0.0f;
	c->param2[3] = 0.0f;
	UpdateShaderConstantBuffer(m_constantBuffer);
	SetShaderConstantBuffer(m_constantBuffer, DX_SHADERTYPE_PIXEL, kConstantSlot);

	VERTEX2DSHADER vtx[4] = {};
	const float pos[4][4] = { {0.0f, 0.0f, 0.0f, 0.0f}, {w, 0.0f, 1.0f, 0.0f}, {0.0f, h, 0.0f, 1.0f}, {w, h, 1.0f, 1.0f} };
	for (int i = 0; i < 4; ++i)
	{
		vtx[i].pos = VGet(pos[i][0], pos[i][1], 0.0f);
		vtx[i].rhw = 1.0f;
		vtx[i].dif = GetColorU8(255, 255, 255, 255);
		vtx[i].spc = GetColorU8(0, 0, 0, 0);
		vtx[i].u = vtx[i].su = pos[i][2];
		vtx[i].v = vtx[i].sv = pos[i][3];
	}

	SetUsePixelShader(m_shader);
	SetUseTextureToShader(0, m_screen);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	DrawPrimitive2DToShader(vtx, 4, DX_PRIMTYPE_TRIANGLESTRIP);
	SetUseTextureToShader(0, -1);
	SetUsePixelShader(-1);
}
