#pragma once

struct ShopData
{
	std::string name = "Normal";		// 店名
	std::string modelPath = "Normal";	// 店モデルのパス
	ColliderData body{};				// 店のボディコライダー
	ColliderData search{};				// 店の範囲コライダー
	std::vector<std::string> products{};	// 商品名
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
	ShopData, name, modelPath, body, search, products
)

