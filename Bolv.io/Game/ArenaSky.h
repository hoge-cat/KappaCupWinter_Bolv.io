#pragma once

// Reuse the engine's textured sky mesh while loading only the texture used by this scene.
class ArenaSky
{
public:
	void Init()
	{
		m_texture.InitFromDDSFile(L"Assets/modelData/preset/skyCubeMapDay_Toon_02.dds");
		ModelInitData model;
		model.m_tkmFilePath = "Assets/modelData/preset/sky.tkm";
		model.m_fxFilePath = "Assets/shader/SkyCubeMap.fx";
		model.m_vsEntryPointFunc = "VSMain";
		model.m_psEntryPointFunc = "PSMain";
		model.m_expandShaderResoruceView[0] = &m_texture;
		model.m_expandConstantBuffer = &m_luminance;
		model.m_expandConstantBufferSize = sizeof(m_luminance);
		m_model.InitForwardRendering(model);
		m_model.SetShadowCasterFlag(false);
		m_model.SetScale(Vector3(500.0f, 500.0f, 500.0f));
		m_model.Update();
	}

	void Draw(RenderContext& rc) { m_model.Draw(rc); }

private:
	Texture m_texture;
	ModelRender m_model;
	float m_luminance = 1.0f;
};
