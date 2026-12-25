#pragma once

#include <algorithm>
#include <cstdlib>

#include "Enum.h"
#include "../../Ivec2.h"

/// @brief 主の大技が届くマスの形
enum class CHARGE_SHAPE
{
    SQUARE,         // まわり2マスすべて
    CROSS,          // 十字
    DIAGONAL,       // 斜め十字
    RING,           // ふところだけ空いた輪
    RIPPLE,         // 1マスおきの波紋
    ROWS,           // 横じま
    COLUMNS,        // 縦じま
    CHECKER,        // 市松（主と同じ色のマス）
    CHECKER_ODD,    // 市松（主と違う色のマス）
    HAND_NE,        // 時計の針が指す四半分
    HAND_SE,
    HAND_SW,
    HAND_NW,
    HANDS_A,        // 長針と短針（右上と左下）
    HANDS_B         // 長針と短針（右下と左上）
};

/// @brief 大技が届くいちばん遠いマスまでの距離
constexpr int CHARGE_SHAPE_REACH = 4;

/// @brief 主から _diff だけ離れたマスに、大技が届くか
inline bool chargeShapeHits(CHARGE_SHAPE _shape, Ivec2 _diff)
{
    const int dx = std::abs(_diff.x), dy = std::abs(_diff.y);
    const int far = std::max(dx, dy);
    if (far == 0 || far > CHARGE_SHAPE_REACH)
    {
        return false;
    }
    switch (_shape)
    {
    case CHARGE_SHAPE::CROSS:       return dx == 0 || dy == 0;
    case CHARGE_SHAPE::DIAGONAL:    return dx == dy;
    case CHARGE_SHAPE::RING:        return far == 2 || far == 3;
    case CHARGE_SHAPE::RIPPLE:      return far == 1 || far == 3;
    case CHARGE_SHAPE::ROWS:        return far <= 3 && dy % 2 == 0;
    case CHARGE_SHAPE::COLUMNS:     return far <= 3 && dx % 2 == 0;
    case CHARGE_SHAPE::CHECKER:     return far <= 3 && (dx + dy) % 2 == 0;
    case CHARGE_SHAPE::CHECKER_ODD: return far <= 3 && (dx + dy) % 2 != 0;
    case CHARGE_SHAPE::HAND_NE:     return far <= 3 && _diff.x >= 0 && _diff.y <= 0;
    case CHARGE_SHAPE::HAND_SE:     return far <= 3 && _diff.x >= 0 && _diff.y >= 0;
    case CHARGE_SHAPE::HAND_SW:     return far <= 3 && _diff.x <= 0 && _diff.y >= 0;
    case CHARGE_SHAPE::HAND_NW:     return far <= 3 && _diff.x <= 0 && _diff.y <= 0;
    case CHARGE_SHAPE::HANDS_A:     return far <= 3 && _diff.x * _diff.y <= 0;
    case CHARGE_SHAPE::HANDS_B:     return far <= 3 && _diff.x * _diff.y >= 0;
    case CHARGE_SHAPE::SQUARE:
    default:                        return far <= 2;
    }
}

/// @brief 主ごとの大技の形
/// @param _count これまでに溜めた回数
/// @param _enraged HPが半分以下で、荒れているか
inline CHARGE_SHAPE chargeShapeOf(ENEMY_TYPE _type, int _count, bool _enraged)
{
    const bool odd = _count % 2 != 0;
    switch (_type)
    {
    case BOSS_ANTLER:  return _enraged && odd ? CHARGE_SHAPE::DIAGONAL : CHARGE_SHAPE::CROSS;
    case BOSS_ANGLER:  return _enraged && odd ? CHARGE_SHAPE::RIPPLE : CHARGE_SHAPE::RING;
    case BOSS_GOLEM:   return _enraged && odd ? CHARGE_SHAPE::COLUMNS : CHARGE_SHAPE::ROWS;
    case BOSS_FURNACE: return _enraged && odd ? CHARGE_SHAPE::CHECKER_ODD : CHARGE_SHAPE::CHECKER;
    case BOSS_MOTH:    return _enraged && odd ? CHARGE_SHAPE::DIAGONAL : CHARGE_SHAPE::RIPPLE;
    case BOSS_CLOCK:
        if (_enraged)
        {
            return odd ? CHARGE_SHAPE::HANDS_B : CHARGE_SHAPE::HANDS_A;
        }
        return static_cast<CHARGE_SHAPE>(static_cast<int>(CHARGE_SHAPE::HAND_NE) + _count % 4);
    case BOSS_YONAKA:
    {
        static constexpr CHARGE_SHAPE calm[] = {CHARGE_SHAPE::CROSS, CHARGE_SHAPE::RING, CHARGE_SHAPE::CHECKER};
        static constexpr CHARGE_SHAPE wild[] = {CHARGE_SHAPE::ROWS, CHARGE_SHAPE::RIPPLE, CHARGE_SHAPE::COLUMNS, CHARGE_SHAPE::HANDS_A};
        return _enraged ? wild[_count % 4] : calm[_count % 3];
    }
    default:
        return CHARGE_SHAPE::SQUARE;
    }
}
