// ジャスト回避の残像を青白い一色で描くピクセルシェーダー(加算で描く)
// 頂点シェーダーは MV1VertexShader.hlsl。BUMPMAP のときも先頭5つの並びは同じなので1つで足りる

Texture2D g_DiffuseMapTexture : register(t0);
SamplerState g_DiffuseMapSampler : register(s0);

struct PS_INPUT
{
	float4 Diffuse         : COLOR0;
	float4 Specular        : COLOR1;
	float4 TexCoords0_1    : TEXCOORD0;
	float3 VPosition       : POSITION0;	// ビュー空間
	float3 VNormal         : NORMAL0;	// ビュー空間
};

cbuffer AfterImageBuffer : register(b13)
{
	float4 g_Color;	// rgb:色 a:濃さ
	float4 g_Param;	// x:ふちの細さ y:ふちの強さ z:中の明るさ
};

float4 main(PS_INPUT input) : SV_TARGET
{
	float texAlpha = g_DiffuseMapTexture.Sample(g_DiffuseMapSampler, input.TexCoords0_1.xy).a;
	clip(texAlpha - 0.3f);

	float3 n = normalize(input.VNormal);
	float3 v = normalize(-input.VPosition);
	float rim = pow(1.0f - saturate(abs(dot(n, v))), g_Param.x);
	float power = g_Param.z + rim * g_Param.y;

	return float4(g_Color.rgb * power, g_Color.a);
}
