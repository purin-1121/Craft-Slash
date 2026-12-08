#pragma once
#include <cstdint>

struct TypeInfo
{
	uint16_t type = 0;	// ドロップするアイテムの種類
	uint16_t seedSum = 0;	// 種類の数
};
