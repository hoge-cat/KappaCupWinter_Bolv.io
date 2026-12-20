cbuffer ModelCb : register(b0)
{
	float4x4 mWorld;
	float4x4 mView;
	float4x4 mProj;
};

cbuffer CloakCb : register(b1)
{
	float4 cloakParameters;
};

Texture2D<float4> albedoTexture : register(t0);
SamplerState modelSampler : register(s0);

struct VSInput
{
	float4 position : POSITION;
	float3 normal : NORMAL;
	float2 uv : TEXCOORD0;
};

struct PSInput
{
	float4 position : SV_POSITION;
	float3 normal : TEXCOORD1;
	float2 uv : TEXCOORD0;
};

PSInput VSMain(VSInput input)
{
	PSInput output;
	output.position = mul(mProj, mul(mView, mul(mWorld, input.position)));
	output.normal = mul((float3x3)mWorld, input.normal);
	output.uv = input.uv;
	return output;
}

float4 PSMain(PSInput input) : SV_TARGET
{
	float4 albedo = albedoTexture.Sample(modelSampler, input.uv);
#ifdef CLOAK_ALBEDO_OVERRIDE
	albedo.rgb = CLOAK_ALBEDO_OVERRIDE;
#endif
	clip(albedo.a - 0.2f);
	const float3 light = normalize(float3(-0.35f, 1.0f, 0.25f));
	const float diffuse = saturate(dot(normalize(input.normal), light));
	return float4(albedo.rgb * (0.60f + 0.65f * diffuse), albedo.a * cloakParameters.x);
}
