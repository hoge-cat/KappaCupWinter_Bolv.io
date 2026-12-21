// 構造体。
// ピクセルシェーダーへの入力
struct SPSIn
{
	float4 pos : SV_POSITION;   //座標。
	float3 normal : NORMAL;     //法線。
	float3 tangent : TANGENT;   //接ベクトル。
	float3 biNormal : BINORMAL; //従ベクトル。
	float2 uv : TEXCOORD0;
	float3 worldPosition : TEXCOORD1; //ワールド座標。
};

// ピクセルシェーダーからの出力
struct SPSOut
{
	float4 albedo : SV_Target0; // アルベド
	float4 normal : SV_Target1; // 法線
	float4 metaricShadowSmooth
	    : SV_Target2; // メタリック、影パラメータ、スムース。rにメタリック、gに影パラメータ、aにスムース。
};

// 頂点シェーダーの共通処理をインクルードする。
#include "ModelVSCommon.h"

// シェーダーリソース
Texture2D<float4> g_albedo : register(t0);   //アルベドマップ
Texture2D<float4> g_normal : register(t1);   //法線マップ
Texture2D<float4> g_spacular : register(t2); //スペキュラマップ
// サンプラーステート
sampler g_sampler : register(s0);

// 関数
// 法線マップから法線を取得。
float3 GetNormalFromNormalMap(float3 normal, float3 tangent, float3 biNormal, float2 uv)
{
	float3 binSpaceNormal = g_normal.SampleLevel(g_sampler, uv, 0.0f).xyz;
	binSpaceNormal = (binSpaceNormal * 2.0f) - 1.0f;

	float3 newNormal = tangent * binSpaceNormal.x + biNormal * binSpaceNormal.y + normal * binSpaceNormal.z;

	return newNormal;
}

// モデル用の頂点シェーダーのエントリーポイント
SPSIn VSMainCore(SVSIn vsIn, float4x4 mWorldLocal, uniform bool isUsePreComputedVertexBuffer)
{
	SPSIn psIn;
	psIn.pos = CalcVertexPositionInWorldSpace(vsIn.pos, mWorldLocal, isUsePreComputedVertexBuffer);
	psIn.worldPosition = psIn.pos.xyz;
	psIn.pos = mul(mView, psIn.pos); // ワールド座標系からカメラ座標系に変換
	psIn.pos = mul(mProj, psIn.pos); // カメラ座標系からスクリーン座標系に変換
	// ワールド空間の法線、接ベクトル、従ベクトルを計算する。
	CalcVertexNormalTangentBiNormalInWorldSpace(psIn.normal, psIn.tangent, psIn.biNormal, mWorldLocal, vsIn.normal,
	                                            vsIn.tangent, vsIn.biNormal, isUsePreComputedVertexBuffer);

	psIn.uv = vsIn.uv;

	return psIn;
}

SPSOut PSMainCore(SPSIn psIn, int isShadowReciever)
{
	// G-Bufferに出力
	SPSOut psOut;
	// アルベドカラーと深度値を出力
	// 床と壁の配色をテクスチャから独立させる。
	float3 surfaceNormal = normalize(psIn.normal);
	float3 p = psIn.worldPosition;
	float3 color;
	if (abs(surfaceNormal.y) > 0.9f && abs(p.y) < 2.0f)
	{
		float2 position = p.xz;
		float2 footprint = fwidth(position);
		float aa = max(footprint.x, footprint.y);
		float2 tile = (position + 1500.0f) / 150.0f;
		float2 uv = frac(tile);
		float2 seam = min(uv, 1.0f - uv) * 150.0f;
		float seams = (1.0f - smoothstep(0.6f, 1.4f + aa, min(seam.x, seam.y)))
		            * (1.0f - smoothstep(6.0f, 29.0f, aa));
		float tone = frac(dot(floor(tile), float2(0.372f, 0.618f)));
		color = lerp(float3(0.58f, 0.66f, 0.71f), float3(0.67f, 0.73f, 0.76f), tone);
		color = lerp(color, float3(0.35f, 0.44f, 0.50f), seams * 0.45f);

		float radial = length(position);
		// The pentagon nest uses the existing center ring as its boundary.
		float nest = 1.0f - smoothstep(528.0f, 535.0f + aa, radial);
		color = lerp(color, float3(0.32f, 0.43f, 0.62f), nest * 0.24f);
		float outerRing = 1.0f - smoothstep(3.0f, 5.0f + aa, abs(radial - 535.0f));
		float innerRing = 1.0f - smoothstep(2.0f, 4.0f + aa, abs(radial - 485.0f));
		float ringDashes = step(0.5f, frac(atan2(position.y, position.x) * 7.639437f));
		color = lerp(color, float3(0.18f, 0.36f, 0.45f), saturate(outerRing * 0.45f + innerRing * ringDashes * 0.38f));
#ifdef HIGHLIGHT_CONTROL_RING
		float controlRing = 1.0f - smoothstep(7.0f, 10.0f + aa, abs(radial - 535.0f));
		color = lerp(color, float3(1.0f, 0.77f, 0.22f), controlRing);
#endif

		float edge = max(abs(position.x), abs(position.y));
		float apron = smoothstep(1395.0f - aa, 1402.0f + aa, edge);
		color = lerp(color, float3(0.28f, 0.40f, 0.48f), apron);
		float border = 1.0f - smoothstep(2.0f, 4.0f + aa, abs(edge - 1390.0f));
		color = lerp(color, float3(0.46f, 0.70f, 0.75f), border * 0.75f);
		float alongEdge = abs(position.x) > abs(position.y) ? position.y : position.x;
		float phase = frac((alongEdge + edge) / 47.0f);
		float stripe = smoothstep(0.40f, 0.48f, phase) * (1.0f - smoothstep(0.87f, 0.95f, phase));
		float caution = smoothstep(1440.0f - aa, 1442.0f + aa, edge) *
		                (1.0f - smoothstep(1476.0f - aa, 1478.0f + aa, edge));
		color = lerp(color, float3(0.87f, 0.64f, 0.27f), stripe * caution * (1.0f - smoothstep(8.0f, 30.0f, aa)));
		if (edge > 1550.0f)
		{
			// A breakwater and blue water distinguish the playable deck from the surrounding floor mesh.
			float coast = edge - 1550.0f;
			float wave = sin(position.y * 0.013f + sin(position.x * 0.008f) * 1.7f);
			float ripple = smoothstep(0.60f, 0.95f, wave) * (1.0f - smoothstep(12.0f, 75.0f, aa));
			float3 water = lerp(float3(0.23f, 0.53f, 0.63f), float3(0.34f, 0.63f, 0.72f), ripple * 0.47f);
			water = lerp(water, float3(0.55f, 0.72f, 0.80f), smoothstep(600.0f, 5600.0f, coast));
			float apronJoint = 1.0f - smoothstep(1.0f, 3.0f + aa, abs(frac(alongEdge / 130.0f + 0.5f) - 0.5f) * 130.0f);
			float3 breakwater = lerp(float3(0.40f, 0.51f, 0.55f), float3(0.29f, 0.39f, 0.43f), apronJoint * 0.6f);
			color = lerp(breakwater, water, smoothstep(57.0f, 67.0f + aa, coast));
			float foam = 1.0f - smoothstep(2.0f, 7.0f + aa, abs(coast - 72.0f - wave * 4.0f));
			color = lerp(color, float3(0.76f, 0.88f, 0.89f), foam * 0.53f);
		}
	}
	else
	{
		float alongWall = abs(p.x) > abs(p.z) ? p.z : p.x;
		float seamDistance = abs(frac(alongWall / 180.0f + 0.5f) - 0.5f) * 180.0f;
		float seams = 1.0f - smoothstep(1.0f, 2.0f + fwidth(alongWall), seamDistance);
		float upper = smoothstep(74.0f, 81.0f, p.y);
		color = lerp(float3(0.23f, 0.33f, 0.42f), float3(0.39f, 0.53f, 0.62f), upper);
		color = lerp(color, float3(0.15f, 0.22f, 0.28f), seams * 0.70f);
		float inset = smoothstep(55.0f, 57.0f, p.y) * (1.0f - smoothstep(61.0f, 63.0f, p.y));
		color = lerp(color, float3(0.33f, 0.61f, 0.68f), inset * (1.0f - seams));
		color = lerp(color, float3(0.55f, 0.66f, 0.73f), saturate(surfaceNormal.y) * 0.72f);
	}
	psOut.albedo = float4(color, 1.0f);

	clip(psOut.albedo.a - 0.2f); // ピクセルキル

	psOut.albedo.w = psIn.pos.z;
	// 法線を出力
	psOut.normal.xyz = surfaceNormal;
	psOut.normal.w = 1.0f;
	// メタリックスムースを出力。
	psOut.metaricShadowSmooth = float4(0.0f, 0.0f, 0.0f, 0.0f);
	// 影パラメータ。
	psOut.metaricShadowSmooth.g = 255.0f * isShadowReciever;

	return psOut;
}

// モデル用のピクセルシェーダーのエントリーポイント
SPSOut PSMain(SPSIn psIn)
{
	return PSMainCore(psIn, 0);
}

SPSOut PSMainShadowReciever(SPSIn psIn)
{
	return PSMainCore(psIn, 1);
}
