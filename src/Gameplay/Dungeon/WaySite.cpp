#include "Gameplay/Dungeon/WaySite.h"

namespace
{
struct SiteInfo
{
    std::string name;
    std::string line;
    unsigned color;
};

const SiteInfo& infoOf(WAY_SITE _type)
{
    // WAY_SITE の並びと一致させる
    static const std::vector<SiteInfo> infos = {
        {"夜市の行商人", "「いらっしゃい。夜道の品なら そろっているよ」", 0xFFB45A},
        {"封じ箱", "錆びた錠前から 冷たい気配が もれている。", 0xC08CFF},
        {"灯の祠", "消えかけた灯が ささげものを 待っている。", 0xFF8C6E},
        {"湧き水", "澄んだ水が しずかに わいている。", 0x7CE0FF},
        {"古い賽銭箱", "だれが 置いたのか、賽銭箱が ぽつんとある。", 0xF0D860},
    };
    const auto index = static_cast<size_t>(_type);
    return index < infos.size() ? infos[index] : infos[0];
}
} // namespace

const std::string& WaySite::NameOf(WAY_SITE _type) { return infoOf(_type).name; }
const std::string& WaySite::LineOf(WAY_SITE _type) { return infoOf(_type).line; }
unsigned WaySite::ColorOf(WAY_SITE _type) { return infoOf(_type).color; }
