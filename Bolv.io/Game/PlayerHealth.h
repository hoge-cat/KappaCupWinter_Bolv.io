#pragma once
#include <cmath>

// 自機のHPを管理する。
/// <summary>
/// プレイヤーの現在HPと最大HPを管理する。
/// </summary>
class PlayerHealth
{
public:
	/// <summary>
	/// ダメージを受けてHPを減らす。
	/// </summary>
	/// <param name="damage">受けるダメージ。小数を含めてHPへ反映する。</param>
	void TakeDamage(float damage);

	/// <summary>
	/// 現在HPの表示値を取得する。
	/// </summary>
	int GetHP() const
	{
		return static_cast<int>(std::ceil(m_hp));
	}

	// 整数の表示値ではなく、内部HPで全快かどうか判定する。
	/// <summary>
	/// 内部HPが最大値まで回復しているか判定する。
	/// </summary>
	bool IsFullHP() const
	{
		return m_hp >= m_maxHP;
	}

	/// <summary>
	/// 最大HPを取得する。
	/// </summary>
	int GetMaxHP() const
	{
		return m_maxHP;
	}

	/// <summary>
	/// HPが0になっているか判定する。
	/// </summary>
	bool IsDead() const
	{
		return m_hp <= 0;
	}

	// 最大HP変更
	// 最大HPが増えた分だけ
	// 現在HPも増加させる。
	/// <summary>
	/// 最大HPを設定する。
	/// </summary>
	/// <param name="maxHP">変更後の最大HP。</param>
	void SetMaxHP(int maxHP)
	{
		if (maxHP <= 0)
		{
			return;
		}

		const int difference = maxHP - m_maxHP;

		m_maxHP = maxHP;

		if (difference > 0)
		{
			m_hp += difference;
		}

		if (m_hp > m_maxHP)
		{
			m_hp = m_maxHP;
		}
	}

	/// <summary>
	/// HPを回復する。
	/// </summary>
	/// <param name="amount">回復するHP。</param>
	void Heal(int amount)
	{
		if (amount <= 0 || IsDead())
		{
			return;
		}

		m_hp += amount;

		if (m_hp > m_maxHP)
		{
			m_hp = m_maxHP;
		}
	}

private:
	// Diep.io Lv1基礎HP。
	int m_maxHP = 50;

	// 弾の倍率による小数ダメージを、表示値への丸めと分離して保持する。
	double m_hp = 50;
};