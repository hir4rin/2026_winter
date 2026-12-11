#include "EnemyHpUI.h"
#include <algorithm>
#include <cmath>
#include "DxLib.h"
#include "Main/Game.h"
#include "Main/System.h"
#include "Battle/BattleManager.h"
#include "Character/Enemy/EnemyManager.h"
#include "Character/Enemy/EnemyBase.h"

namespace
{
	const char* const kFramePath = "data/UI/EnemyHp/enemyhp_frame.png";
	const char* const kFillPath = "data/UI/EnemyHp/enemyhp_fill.png";
	const char* const kGemPath = "data/UI/EnemyHp/enemyhp_gem.png";

	//形の単位(1単位の設計解像度のピクセル)。画像は1単位=4px
	constexpr float kUnit = 1.33f;
	constexpr float kImageRate = 4.0f;
	constexpr float kBarW = 80.0f;
	constexpr float kBarH = 6.0f;
	constexpr float kFrameOffsetX = -24.0f;//画像の左上(帯の左上から)
	constexpr float kFrameOffsetY = -13.0f;
	constexpr float kFrameW = 114.0f;
	constexpr float kFrameH = 26.0f;
	constexpr float kEmblemX = -10.0f;//紋の中心(帯の左上から)
	constexpr float kEmblemY = 3.0f;
	constexpr float kEmblemR = 10.5f;
	constexpr float kGemSize = 8.0f;
	constexpr float kBarLeft = -33.0f;//頭の上の点から帯の左上
	constexpr float kBarTop = -10.0f;

	constexpr float kHeadMargin = 5.0f;//体の判定の上からさらに上(3D)

	//白い所
	constexpr int kWhiteWait = 22;
	constexpr float kWhiteFollow = 0.08f;
	constexpr float kWhiteMinStep = 0.003f;

	//出す・消す
	constexpr int kFadeInFrame = 8;
	constexpr int kShowFrame = 240;//最後に当たってから出しておく
	constexpr int kFadeOutFrame = 12;

	//当たった瞬間
	constexpr int kHitFlashFrame = 6;
	constexpr int kShakeFrame = 5;
	constexpr float kShakeX = 1.5f;
	constexpr float kShakeY = 1.0f;

	//残り少ない
	constexpr float kLowRate = 0.3f;
	constexpr float kPulseSpeed = 0.18f;

	//撃破(L1 研ぎ澄ました一閃)
	constexpr int kBreakStopFrame = 4;//白く光って止まる
	constexpr int kBreakFrame = 44;
	constexpr float kSlideFast = 7.0f;//14Fでずれる量
	constexpr int kSlideFastFrame = 14;
	constexpr float kSlideSlow = 0.15f;//その後ゆっくりずれる
	constexpr float kSlideRateX = 0.5f;
	constexpr float kSlideRateY = 0.35f;
	constexpr int kBreakFadeStart = 14;
	constexpr int kBreakFadeFrame = 24;
	constexpr int kSeamFrame = 16;
	constexpr float kCutLeft = -38.0f;//斬撃の線の端(帯の左上から)
	constexpr float kCutRight = 102.0f;
	constexpr float kCutTilt = 1.6f;
	constexpr int kSparkNum = 14;
}

EnemyHpUI::EnemyHpUI(std::weak_ptr<EnemyManager> enemyManager) :
	m_enemyManager(enemyManager)
{
}

EnemyHpUI::~EnemyHpUI()
{
	DeleteGraph(m_frameHandle);
	DeleteGraph(m_fillHandle);
	DeleteGraph(m_gemHandle);
}

void EnemyHpUI::Init()
{
	SetUsePremulAlphaConvertLoad(TRUE);
	m_frameHandle = LoadGraph(kFramePath);
	m_fillHandle = LoadGraph(kFillPath);
	m_gemHandle = LoadGraph(kGemPath);
	SetUsePremulAlphaConvertLoad(FALSE);
	m_isVisible = true;
}

float EnemyHpUI::Rand01(int seed)
{
	const float v = std::sin(seed * 127.1f + 311.7f) * 43758.5453f;
	return v - std::floor(v);
}

bool EnemyHpUI::IsHideScene() const
{
	auto battle = System::GetInstance().GetBattleMgr();
	if (!battle) return true;
	return battle->GetIsUltimating() || battle->GetIsEventPlaying() ||
		battle->GetFinisherScreen().isPlaying || battle->GetEndingScreen().isPlaying;
}

EnemyHpUI::Entry* EnemyHpUI::FindEntry(const std::shared_ptr<EnemyBase>& enemy)
{
	for (auto& entry : m_entries)
	{
		if (entry.enemy.lock() == enemy) return &entry;
	}
	return nullptr;
}

void EnemyHpUI::Update()
{
	m_frame++;

	//新しい敵を足す
	if (auto enemyMgr = m_enemyManager.lock())
	{
		for (const auto& enemy : enemyMgr->GetEnemies())
		{
			if (!enemy || enemy->IsBoss() || !enemy->IsTargetable()) continue;
			if (FindEntry(enemy)) continue;
			if (enemy->GetIsDead() || enemy->GetHp() <= 0) continue;
			Entry entry;
			entry.enemy = enemy;
			const float maxHp = static_cast<float>(enemy->GetStatus().hp);
			entry.hpRate = (maxHp > 0.0f) ? std::clamp(enemy->GetHp() / maxHp, 0.0f, 1.0f) : 1.0f;
			entry.whiteRate = entry.hpRate;
			m_entries.push_back(entry);
		}
	}

	for (auto& entry : m_entries) UpdateEntry(entry);
	std::erase_if(m_entries, [](const Entry& e) { return e.isRemove; });
}

void EnemyHpUI::UpdateEntry(Entry& entry)
{
	entry.hitAge++;

	if (entry.deadFrame >= 0)
	{
		entry.deadFrame++;
		if (entry.deadFrame >= kBreakFrame) entry.isRemove = true;
		return;
	}

	auto enemy = entry.enemy.lock();
	if (!enemy || enemy->GetIsVanished())
	{
		entry.isRemove = true;
		return;
	}
	//暗殺・確殺は演出があるので出さない
	if (enemy->GetIsExecuted())
	{
		entry.isRemove = true;
		return;
	}

	const float maxHp = static_cast<float>(enemy->GetStatus().hp);
	const float rate = (maxHp > 0.0f) ? std::clamp(enemy->GetHp() / maxHp, 0.0f, 1.0f) : 0.0f;
	if (rate < entry.hpRate)
	{
		entry.whiteWait = kWhiteWait;
		entry.hitAge = 0;
		entry.isShown = true;
	}
	entry.hpRate = rate;
	if (entry.whiteRate < entry.hpRate) entry.whiteRate = entry.hpRate;

	//倒したら斬って消す(白い所はそこで止める)
	if (entry.hpRate <= 0.0f || enemy->GetIsDead())
	{
		entry.hpRate = 0.0f;
		entry.deadFrame = 0;
		entry.alpha = 1.0f;
		return;
	}

	if (entry.whiteWait > 0)
	{
		entry.whiteWait--;
	}
	else if (entry.whiteRate > entry.hpRate)
	{
		const float step = (std::max)((entry.whiteRate - entry.hpRate) * kWhiteFollow, kWhiteMinStep);
		entry.whiteRate = (std::max)(entry.whiteRate - step, entry.hpRate);
	}

	//当ててから出して、しばらく当たらなければ消す
	if (!entry.isShown)
	{
		entry.alpha = 0.0f;
	}
	else if (entry.hitAge < kShowFrame)
	{
		entry.alpha = (std::min)(1.0f, entry.alpha + 1.0f / kFadeInFrame);
	}
	else
	{
		entry.alpha = (std::max)(0.0f, entry.alpha - 1.0f / kFadeOutFrame);
		if (entry.alpha <= 0.0f) entry.isShown = false;
	}
}

bool EnemyHpUI::CalcScreenPos(const std::shared_ptr<EnemyBase>& enemy, float& x, float& y) const
{
	const auto& status = enemy->GetStatus();
	const float height = status.bodyColOffsetY + status.bodyColHeight + kHeadMargin;
	const Vector3 pos = enemy->GetRigidBody().GetPos() + Vector3(0.0f, height, 0.0f);
	const VECTOR screen = ConvWorldPosToScreenPos(pos.ToDxLibVector());
	if (screen.z <= 0.0f || screen.z >= 1.0f) return false;
	x = screen.x;
	y = screen.y;
	return true;
}

void EnemyHpUI::Draw()
{
	if (!m_isVisible || IsHideScene()) return;

	const float u = kUnit * Game::GetScale();
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	for (auto& entry : m_entries)
	{
		//撃破の間は位置を止める
		if (entry.deadFrame < 0)
		{
			auto enemy = entry.enemy.lock();
			if (!enemy) continue;
			entry.hasPos = CalcScreenPos(enemy, entry.x, entry.y);
		}
		if (!entry.hasPos) continue;

		if (entry.deadFrame >= 0)
		{
			DrawBreak(entry);
			continue;
		}
		if (entry.alpha <= 0.0f) continue;

		float x = entry.x + kBarLeft * u;
		float y = entry.y + kBarTop * u;
		if (entry.hitAge < kShakeFrame)
		{
			x += (Rand01(m_frame) - 0.5f) * 2.0f * kShakeX * u;
			y += (Rand01(m_frame + 9) - 0.5f) * 2.0f * kShakeY * u;
		}
		DrawBar(entry, x, y, entry.alpha);
	}
	SetDrawMode(DX_DRAWMODE_NEAREST);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void EnemyHpUI::DrawBar(const Entry& entry, float x, float y, float alpha) const
{
	const float u = kUnit * Game::GetScale();
	const int a = static_cast<int>(255 * alpha);
	const float pulse = (entry.hpRate > 0.0f && entry.hpRate <= kLowRate) ? 0.55f + 0.45f * std::abs(std::sin(m_frame * kPulseSpeed)) : 1.0f;

	//枠・紋・地
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, a);
	DrawExtendGraphF(x + kFrameOffsetX * u, y + kFrameOffsetY * u,
		x + (kFrameOffsetX + kFrameW) * u, y + (kFrameOffsetY + kFrameH) * u, m_frameHandle, TRUE);

	//遅れて減る所
	if (entry.whiteRate > 0.0f)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, a);
		DrawBoxAA(x, y, x + kBarW * entry.whiteRate * u, y + kBarH * u, 0xeeeeee, TRUE);
	}
	//赤
	if (entry.hpRate > 0.0f)
	{
		SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, static_cast<int>(a * pulse));
		DrawExtendGraphF(x, y, x + kBarW * entry.hpRate * u, y + kBarH * u, m_fillHandle, TRUE);
	}
	//紋の赤い玉
	const float ex = x + kEmblemX * u;
	const float ey = y + kEmblemY * u;
	const float gem = kGemSize * 0.5f * u;
	SetDrawBlendMode(DX_BLENDMODE_PMA_ALPHA, static_cast<int>(a * pulse));
	DrawExtendGraphF(ex - gem, ey - gem, ex + gem, ey + gem, m_gemHandle, TRUE);

	//当たった瞬間の光
	if (entry.hitAge < kHitFlashFrame && entry.deadFrame < 0)
	{
		const float fl = 1.0f - static_cast<float>(entry.hitAge) / kHitFlashFrame;
		const int fa = static_cast<int>(255 * fl * alpha);
		SetDrawBlendMode(DX_BLENDMODE_ADD, fa);
		const float hx = x + kBarW * entry.hpRate * u;
		DrawBoxAA(hx - 2.0f * u, y - 1.5f * u, hx + 1.0f * u, y + (kBarH + 1.5f) * u, 0xffffff, TRUE);
		const float r = (kEmblemR + 2.0f * fl) * u;
		DrawQuadrangleAA(ex, ey - r, ex + r, ey, ex, ey + r, ex - r, ey, 0xffffff, FALSE, 1.2f * u);
	}
}

void EnemyHpUI::DrawFlash(float x, float y, float alpha) const
{
	const float u = kUnit * Game::GetScale();
	SetDrawBlendMode(DX_BLENDMODE_PMA_ADD, static_cast<int>(255 * alpha));
	for (int i = 0; i < 2; i++)
	{
		DrawExtendGraphF(x + kFrameOffsetX * u, y + kFrameOffsetY * u,
			x + (kFrameOffsetX + kFrameW) * u, y + (kFrameOffsetY + kFrameH) * u, m_frameHandle, TRUE);
	}
}

void EnemyHpUI::DrawBreak(const Entry& entry) const
{
	const float u = kUnit * Game::GetScale();
	const float x = entry.x + kBarLeft * u;
	const float y = entry.y + kBarTop * u;
	const int t = entry.deadFrame;

	//止めて白く光る
	if (t < kBreakStopFrame)
	{
		const float sx = (Rand01(m_frame) - 0.5f) * 2.0f * kShakeX * u;
		const float sy = (Rand01(m_frame + 9) - 0.5f) * 2.0f * kShakeY * u;
		DrawBar(entry, x + sx, y + sy, 1.0f);
		DrawFlash(x + sx, y + sy, 1.0f - static_cast<float>(t) / kBreakStopFrame * 0.5f);
		return;
	}

	//上下に分かれてずれる
	const int tt = t - kBreakStopFrame;
	const float fast = std::clamp(static_cast<float>(tt) / kSlideFastFrame, 0.0f, 1.0f);
	const float slide = (1.0f - (1.0f - fast) * (1.0f - fast)) * kSlideFast + (std::max)(0, tt - kSlideFastFrame) * kSlideSlow;
	const float fade = std::clamp(static_cast<float>(tt - kBreakFadeStart) / kBreakFadeFrame, 0.0f, 1.0f);
	const float alpha = 1.0f - fade * fade;
	const int cutY = static_cast<int>(y + (kBarH * 0.5f) * u);
	const int screenW = Game::GetScreenWidth();
	const int screenH = Game::GetScreenHeight();

	for (int dir = -1; dir <= 1; dir += 2)
	{
		if (dir < 0) SetDrawArea(0, 0, screenW, cutY);
		else SetDrawArea(0, cutY, screenW, screenH);
		const float dx = -dir * slide * kSlideRateX * u;
		const float dy = dir * slide * kSlideRateY * u;
		DrawBar(entry, x + dx, y + dy, alpha);
		if (tt < 8) DrawFlash(x + dx, y + dy, (1.0f - tt / 8.0f) * 0.6f);
	}
	SetDrawAreaFull();

	//切り口の赤いにじみ
	if (tt < kSeamFrame)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(255 * (1.0f - static_cast<float>(tt) / kSeamFrame) * 0.8f));
		DrawLineAA(x + (kCutLeft + 8.0f) * u, static_cast<float>(cutY), x + (kCutRight - 8.0f) * u, static_cast<float>(cutY), GetColor(255, 70, 90), 1.0f * u);
	}
	DrawSlash(x, y, tt);
	DrawSparks(x, y, tt);
}

void EnemyHpUI::DrawSlash(float x, float y, int t) const
{
	//2Fで走り切り、細くなって消える
	if (t > 9) return;
	const float u = kUnit * Game::GetScale();
	const float g = std::clamp(t / 2.0f, 0.0f, 1.0f);
	const float a = 1.0f - std::clamp((t - 2) / 7.0f, 0.0f, 1.0f);
	const float w = 2.2f * (1.0f - std::clamp((t - 1) / 8.0f, 0.0f, 1.0f)) + 0.3f;
	const float x0 = x + kCutLeft * u;
	const float y0 = y + (kBarH * 0.5f + kCutTilt) * u;
	const float x1 = x0 + (kCutRight - kCutLeft) * g * u;
	const float y1 = y0 - kCutTilt * 2.0f * g * u;

	SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(255 * a * 0.35f));
	DrawLineAA(x0, y0, x1, y1, GetColor(255, 120, 130), w * 3.0f * u);
	SetDrawBlendMode(DX_BLENDMODE_ADD, static_cast<int>(255 * a));
	DrawLineAA(x0, y0, x1, y1, 0xffffff, w * u);
}

void EnemyHpUI::DrawSparks(float x, float y, int t) const
{
	const float u = kUnit * Game::GetScale();
	const float x0 = x + kCutLeft * u;
	const float y0 = y + (kBarH * 0.5f + kCutTilt) * u;
	const float len = kCutRight - kCutLeft;
	for (int i = 0; i < kSparkNum; i++)
	{
		const float life = 10.0f + Rand01(i) * 10.0f;
		const float tt = t - 1.0f - Rand01(i + 50) * 2.0f;
		if (tt < 0.0f || tt > life) continue;
		const float rate = 0.15f + Rand01(i + 9) * 0.75f;
		const float px = x0 + len * rate * u;
		const float py = y0 - kCutTilt * 2.0f * rate * u;
		const float side = (Rand01(i + 3) < 0.5f) ? -1.0f : 1.0f;
		const float sp = 1.2f + Rand01(i + 7) * 2.2f;
		const float vx = sp * 0.8f;
		const float vy = side * sp * 0.5f;
		const float sx = px + vx * tt * u;
		const float sy = py + (vy * tt + 0.05f * tt * tt) * u;
		const int a = static_cast<int>(255 * (1.0f - tt / life));
		SetDrawBlendMode(DX_BLENDMODE_ADD, a);
		const int green = 180 + static_cast<int>(Rand01(i) * 75);
		const int blue = 150 + static_cast<int>(Rand01(i + 1) * 80);
		DrawLineAA(sx, sy, sx - vx * 1.6f * u, sy - (vy * 1.6f + 0.1f * tt) * u, GetColor(255, green, blue), 0.8f * u);
	}
}
