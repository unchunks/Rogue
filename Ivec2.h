#pragma once

#include <iostream>
#include <cstdlib>

class Ivec2
{
public:
<<<<<<< HEAD
    Ivec2()
    {
        x = 0;
        y = 0;
    }
    Ivec2(const Ivec2& _vec) = default;
    Ivec2(int _x, int _y)
    {
        x = _x;
        y = _y;
    }
    ~Ivec2()
    {
    }
=======
    constexpr Ivec2() : x(0), y(0) {}
    constexpr Ivec2(int _x, int _y) : x(_x), y(_y) {}
    constexpr Ivec2(const Ivec2& _vec) = default;
    constexpr Ivec2& operator=(const Ivec2& _vec) = default;
    constexpr Ivec2(Ivec2&&) noexcept = default;
    constexpr Ivec2& operator=(Ivec2&&) noexcept = default;
    ~Ivec2() = default;
>>>>>>> unchunks/Rogueをポケダンに

    constexpr Ivec2 operator+(const Ivec2& _vec) const
    {
        return Ivec2(x + _vec.x, y + _vec.y);
    }
    constexpr Ivec2 operator-(const Ivec2& _vec) const
    {
        return Ivec2(x - _vec.x, y - _vec.y);
    }
    constexpr Ivec2 operator*(const Ivec2& _vec) const
    {
        return Ivec2(x * _vec.x, y * _vec.y);
    }
    Ivec2 operator/(const Ivec2& _vec) const
    {
        if (_vec.x == 0 || _vec.y == 0) {
            std::cerr << "Error: Division by zero." << std::endl;
        }
        return Ivec2(x / _vec.x, y / _vec.y);
    }

    constexpr bool operator==(const Ivec2& _vec) const
    {
        return (x == _vec.x) && (y == _vec.y);
    }
    constexpr bool operator!=(const Ivec2& _vec) const
    {
        return !(*this == _vec);
    }

    constexpr Ivec2 left() const
    {
        return Ivec2(x - 1, y);
    }
    constexpr Ivec2 right() const
    {
        return Ivec2(x + 1, y);
    }
    constexpr Ivec2 up() const
    {
        return Ivec2(x, y - 1);
    }
    constexpr Ivec2 down() const
    {
        return Ivec2(x, y + 1);
    }

    /// @brief ここから引数までのマンハッタン距離を返す
    /// @param _vec もう一つの座標
    /// @return マンハッタン距離
    int manhattan(const Ivec2& _vec) const
    {
        return std::abs(x - _vec.x) + std::abs(y - _vec.y);
    }

    int x = 0;
    int y = 0;
};
