#include "Meta/MissionBoard.h"

std::vector<MissionOffer> MissionBoard::getAvailableMissions()
{
    return {
        MissionOffer{
            Mission(2, 160, 3, "こもれびの森"),
            "初級: こもれびの森",
            "★☆☆",
            RANK_NORMAL,
            100
        },
        MissionOffer{
            Mission(3, 200, 5, "救助隊の試練"),
            "中級: 救助隊の試練",
            "★★☆",
            RANK_NORMAL,
            150
        },
        MissionOffer{
            Mission(4, 220, 6, "霧の谷の遭難"),
            "上級: 霧の谷の遭難",
            "★★★",
            RANK_BRONZE,
            220
        },
        MissionOffer{
            Mission(5, 250, 8, "炎の山の大捜索"),
            "特級: 炎の山の大捜索",
            "★★★★",
            RANK_SILVER,
            320
        }
    };
}
