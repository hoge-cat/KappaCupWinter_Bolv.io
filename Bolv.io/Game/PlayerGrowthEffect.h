#pragma once
#include <array>

// Cosmetic feedback only: observes committed progression without changing it.
/// <summary>
/// レベルアップと進化の演出を管理する。
/// </summary>
class PlayerGrowthEffect : public IRenderer
{
public:
	/// <summary>
	/// 初期状態を設定する。
	/// </summary>
	void Init(int level, int tankClass);
	/// <summary>
	/// 入力の変化を記録する。
	/// </summary>
	void Observe(int level, int tankClass);
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(float deltaTime, bool alive);
	/// <summary>
	/// 描画する。
	/// </summary>
	void Draw(const Vector3& position, float levelScale);
	/// <summary>
	/// 半透明の描画処理を行う。
	/// </summary>
	void OnTlanslucentRender(RenderContext& rc) override;

private:
	/// <summary>
	/// 演出を開始する。
	/// </summary>
	void Trigger(bool evolution);

	struct Part
	{
		Model model;

		struct Parameters
		{
			Vector4 color = Vector4(1.0f, 1.0f, 1.0f, 0.0f);
			Vector4 mode = Vector4(0.0f, 0.0f, 0.0f, 0.0f);
		} parameters;

		Vector3 position = Vector3::Zero;
		bool visible = false;
	};

	static constexpr int PART_COUNT = 14; // Two rings and twelve light motes.
	std::array<Part, PART_COUNT> m_parts;
	int m_lastLevel = 1;
	int m_lastClass = 0;
	float m_age = 0.0f;
	float m_duration = 0.65f;
	bool m_active = false;
	bool m_evolution = false;
	bool m_initialized = false;
};