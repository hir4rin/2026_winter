// ボスが吠えたときの画面効果(DrawPrimitive2DToShader 用)
// 頭から広がる空気の波(画面のゆがみ)＋外へ引っ張られる放射ブラー＋色ずれ＋ふちを暗く

struct PS_INPUT
{
	float4 Position        : SV_POSITION;
	float4 Diffuse         : COLOR0;
	float4 Specular        : COLOR1;
	float2 TexCoords0      : TEXCOORD0;
	float2 TexCoords1      : TEXCOORD1;
};

Texture2D g_ScreenTexture : register(t0);// 今の画面の写し
SamplerState g_ScreenSampler : register(s0);

// RoarFxUI が b11 に入れる
cbuffer RoarFxBuffer : register(b11)
{
	float4 g_Param;		// x: 放射ブラー  y: 横/縦  zw: 頭の位置(UV)
	float4 g_RingR;		// 波の半径(画面の高さが1)
	float4 g_RingA;		// 波の強さ
	float4 g_Param2;	// x: ふちの暗さ  y: 色ずれ
};

static const float kRingWidth = 0.07f;	// 波の太さ
static const float kRingBright = 0.35f;	// 波の山の明るさ
static const int kBlurSample = 14;

float4 main(PS_INPUT input) : SV_TARGET0
{
	float2 uv = input.TexCoords0;
	float2 center = g_Param.zw;
	float2 aspect = float2(g_Param.y, 1.0f);

	float2 d = (uv - center) * aspect;
	float dist = length(d);
	float2 dir = d / max(dist, 0.0001f);
	float2 dirUv = dir / aspect;

	// 空気の波(山の手前は押し、奥は引く)
	float push = 0.0f;
	float crest = 0.0f;
	[unroll]
	for (int r = 0; r < 4; ++r)
	{
		float x = (dist - g_RingR[r]) / kRingWidth;
		float g = exp(-x * x);
		push += g_RingA[r] * x * g;
		crest += g_RingA[r] * g;
	}
	float2 base = uv - dirUv * push;

	// 外へ引っ張られる放射ブラー＋色ずれ
	float blur = g_Param.x;
	float chroma = g_Param2.y;
	float3 sum = 0.0f;
	[unroll]
	for (int i = 0; i < kBlurSample; ++i)
	{
		float t = i / (float)(kBlurSample - 1);
		float2 p = lerp(base, center, t * blur);
		float2 o = dirUv * chroma * dist;
		sum.r += g_ScreenTexture.Sample(g_ScreenSampler, p + o).r;
		sum.g += g_ScreenTexture.Sample(g_ScreenSampler, p).g;
		sum.b += g_ScreenTexture.Sample(g_ScreenSampler, p - o).b;
	}
	float3 col = sum / kBlurSample;

	// 波の山を少し明るく
	col *= 1.0f + saturate(crest) * kRingBright;

	// ふちを暗く
	col *= 1.0f - g_Param2.x * smoothstep(0.35f, 1.05f, dist);

	return float4(col, 1.0f);
}
