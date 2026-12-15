#pragma once
#include "Lib/MathData.h"

class SDF
{
public:

	// 洞窟用のカプセルデータ
	struct CaveData
	{
		SimpleMath::Vector3 startPos;
		SimpleMath::Vector3 endPos;

		float  radius;
	};

private:

	std::vector<CaveData> m_caveData;


};

