#pragma once
class Wallet
{
public:

	Wallet() :m_balance{}{}

	int GetBalance() const { return m_balance; }
	void Add(int amount) { m_balance += amount; }
	void Substruct(int amount) { m_balance -= amount; }
	bool TrySpend(int price) const { return m_balance >= price; }

private:

	int m_balance = 0;

};

