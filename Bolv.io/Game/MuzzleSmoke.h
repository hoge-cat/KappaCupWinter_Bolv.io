#pragma once
#include <array>

// A bounded, visual-only particle pool owned by the player.
/// <summary>
/// 砲口から出る煙を管理する。
/// </summary>
class MuzzleSmoke : public IRenderer
{
public:
	/// <summary>
	/// 初期状態を設定する。
	/// </summary>
	void Init();
	/// <summary>
	/// 演出を発生させる。
	/// </summary>
	void Emit(const Vector3& position, const Vector3& direction, float scale);
	/// <summary>
	/// 毎フレームの処理を更新する。
	/// </summary>
	void Update(float deltaTime);
	/// <summary>
	/// 描画する。
	/// </summary>
	void Draw();
	/// <summary>
	/// 半透明の描画処理を行う。
	/// </summary>
	void OnTlanslucentRender(RenderContext& rc) override;

private:
	static constexpr int MAX_PARTICLES = 48;

	struct Particle
	{
		Model model;
		Vector4 color = Vector4(0.68f, 0.70f, 0.72f, 0.0f);
		Vector3 position = Vector3::Zero;
		Vector3 velocity = Vector3::Zero;
		float remaining = 0.0f;
		float lifetime = 0.0f;
		float scale = 1.0f;
	};

	std::array<Particle, MAX_PARTICLES> m_particles;
	unsigned int m_sequence = 0;
	bool m_initialized = false;
};