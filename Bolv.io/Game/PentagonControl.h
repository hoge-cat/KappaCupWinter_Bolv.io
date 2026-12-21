#pragma once

class Player;

class PentagonControl
{
public:
	enum class Status { Outside, Contested, Controlled };
	void Start();
	void Update(Player& player, float deltaTime);
	bool IsActive() const { return m_started && m_remainingTime > 0.0f; }
	bool IsComplete() const { return m_started && m_remainingTime <= 0.0f; }
	float GetRemainingTime() const { return m_remainingTime; }
	Status GetStatus() const { return m_status; }
	static bool Contains(const Vector3& position);

private:
	bool m_started = false;
	float m_remainingTime = 0.0f;
	float m_controlTime = 0.0f;
	Status m_status = Status::Outside;
};
