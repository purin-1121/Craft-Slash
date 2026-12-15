//====================================================//
// ファイル名   : MathData.h
// 作成者       : 高安瑞貴
// 作成日時     : 2026/12/14 16:45:57
//
// 概要 : 自作の数学構造体ライブラリ
//
// 更新履歴 :
// 2026/12/14 16:45:57 新規作成
//====================================================//

#pragma once

//====================================================//
// インクルードファイル
//====================================================//
#include "SimpleMath.h"

struct Vector2Int
{
	int x;
	int y;

	Vector2Int(int x, int y);
	inline operator SimpleMath::Vector2();


	inline float Length();
	inline Vector2Int Normlize();
	inline float LengthSquare();
};


