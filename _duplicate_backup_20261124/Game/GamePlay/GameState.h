#pragma once
#include <stdint.h>

// ゲームのモード状態
enum class GameState : uint32_t
{
	Normal	 = 1u << 0,		// 通常
	Inventry = 1u << 1,		// インベントリ中
	Pause	 = 1u << 2,		// ポーズ中
	Shop	 = 1u << 3,		// ショップ中
	Edit	 = 1u << 4,		// ステージエディット中
	Clear	 = 1u << 5,		// ゲームクリア
	Fail	 = 1u << 6,		// ゲーム失敗
	Debug	 = 1u << 7,		// デバッグ中
};

inline bool operator&&(GameState a, GameState b) {
    return (static_cast<unsigned int>(a) & static_cast<unsigned int>(b)) != 0;
}

inline GameState operator&(GameState& a, GameState& b) {
    return static_cast<GameState>(
        static_cast<uint32_t>(a) & static_cast<uint32_t>(b)
    );
}

// 判定用の & 演算子
inline GameState operator|(GameState a, GameState b) {
    return static_cast<GameState>(
        static_cast<uint32_t>(a) | static_cast<uint32_t>(b)
    );
}