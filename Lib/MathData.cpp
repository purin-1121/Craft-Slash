#include "pch.h"
#include "MathData.h"

Vector2Int::Vector2Int(int x, int y)
    : x{x}
    , y{y}
{
}

inline Vector2Int::operator SimpleMath::Vector2()
{
    return SimpleMath::Vector2(
        static_cast<float>(x),
        static_cast<float>(y)
    );
}

inline float Vector2Int::Length()
{
    return std::sqrt(x * x + y * y);
}

inline Vector2Int Vector2Int::Normlize()
{
    float length = Length();
    return { x / length, y / length };
}

inline float Vector2Int::LengthSquare()
{
    return x * x + y * y;
}
