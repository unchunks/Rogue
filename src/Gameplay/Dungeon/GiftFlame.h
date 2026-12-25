#pragma once

#include <array>
#include <string>
#include <vector>

#include "GenerateDungeon/Character.h"

/// @brief もらい火。迷い子を見つけるたびに分けてもらう、その冒険のあいだだけの力
enum GIFT_FLAME
{
    FLAME_STRIKE = 0,   // 打ち火
    FLAME_SKILL,        // 帯火
    FLAME_VIGOR,        // 熾火
    FLAME_GUARD,        // 守り火
    FLAME_CRITICAL,     // 尖り火
    FLAME_BRINK,        // 背水の火
    FLAME_MEND,         // 癒し火
    FLAME_RELAY,        // 渡り火
    FLAME_LEAP,         // 飛び火
    FLAME_HEARTH,       // 宿り火
    FLAME_COMPANION,    // 連れ火
    FLAME_THRIFT,       // 倹約の火
    FLAME_GLEAN,        // 拾い火
    FLAME_GUIDE,        // 道しるべの火
    FLAME_CALL,         // 呼び火
    FLAME_REVEAL,       // 照らし火

    GIFT_FLAME_COUNT
};

struct GiftFlameInfo
{
    GIFT_FLAME id = FLAME_STRIKE;
    std::string name;
    std::string effect;     // 1段ごとの効きめ
    int maxLevel = 1;
    unsigned color = 0xFFFFFF;
};

/// @brief 冒険のあいだに集めたもらい火
class GiftFlames
{
public:
    static const GiftFlameInfo& Get(GIFT_FLAME _id);

    void reset() { mLevels.fill(0); }
    int level(GIFT_FLAME _id) const { return mLevels[static_cast<size_t>(_id)]; }
    /// @brief 1段強くする。これ以上重ねられなければ false
    bool add(GIFT_FLAME _id);
    /// @brief これまでに受け取った数
    int total() const;

    /// @brief まだ重ねられるもののなかから、違うものを _count 個まで選ぶ
    std::vector<GIFT_FLAME> offer(int _count, bool _hasPartners) const;

    /// @brief 戦いの力の上乗せ
    FlameBoost boost() const;

private:
    std::array<int, GIFT_FLAME_COUNT> mLevels{};
};
