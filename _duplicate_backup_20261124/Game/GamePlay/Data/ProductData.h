#pragma once

#include "Game/GamePlay/Item/InventryData.h"
#include <string>
#include "Tools/nlohmann/json.hpp"

struct ProductData
{
	std::string name = "none";		// 商品名
	ItemMask itemID = 0;			// 商品のID
	std::string samplePath = "none";// 商品画像のパス
	int price = 0;					// 商品価格
	int premium = 0;				// 希少度
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
	ProductData, name, itemID, samplePath, price, premium
)

