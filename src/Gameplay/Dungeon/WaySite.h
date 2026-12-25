#pragma once

#include <string>
#include <vector>

#include "GenerateDungeon/Enum.h"
#include "Ivec2.h"

/// @brief 寄り道の場所の種類
enum WAY_SITE
{
    SITE_PEDDLER = 0,   // 夜市の行商人
    SITE_SEALED_BOX,    // 封じ箱
    SITE_SHRINE,        // 灯の祠
    SITE_SPRING,        // 湧き水
    SITE_OFFERING,      // 古い賽銭箱

    WAY_SITE_COUNT
};

/// @brief 道灯（みちび）。消えたまま道ばたに立っていて、そばを通ると灯がともる
struct WayLamp
{
    Ivec2 pos{0, 0};
    bool lit = false;
};

/// @brief 階の床にある、立ち寄ると選べることのある場所
struct WaySite
{
    struct Goods
    {
        ITEM_TYPE type = ITEM_HEAL_SMALL;
        int price = 0;
        bool sold = false;
    };

    WAY_SITE type = SITE_SPRING;
    Ivec2 pos{0, 0};
    bool used = false;
    bool visited = false;
    std::vector<Goods> goods; // 行商人の品物

    static const std::string& NameOf(WAY_SITE _type);
    /// @brief 立ち寄ったときに、いちばん上に出す言葉
    static const std::string& LineOf(WAY_SITE _type);
    static unsigned ColorOf(WAY_SITE _type);
};
