#include "GenerateDungeon/Item.h"

#include <algorithm>

Item::Item()
    : mType(ITEM_HEAL_SMALL), mPos(0, 0), mAmount(1)
{
}

Item::Item(ITEM_TYPE _type, Ivec2 _pos, int _amount)
    : mType(_type), mPos(_pos), mAmount(_amount > 0 ? _amount : 1)
{
}

Item::~Item()
{
}

int Item::getHealAmount(int _maxHP) const
{
    return getHealAmountForType(mType, _maxHP);
}

std::string Item::getName() const
{
    return getNameForType(mType);
}

std::string Item::getDescription() const
{
    return getDescriptionForType(mType);
}

std::string Item::getIcon() const
{
    return getIconForType(mType);
}

SDL_Color Item::getColor() const
{
    return getColorForType(mType);
}

int Item::getHealAmountForType(ITEM_TYPE _type, int _maxHP)
{
    const int safeMax = std::max(1, _maxHP);
    switch (_type)
    {
    case ITEM_HEAL_SMALL:      return std::max(1, safeMax / HEAL_SMALL_DENOM);
    case ITEM_HEAL_MEDIUM:     return std::max(1, (safeMax * HEAL_MEDIUM_NUM) / HEAL_MEDIUM_DENOM);
    case ITEM_HEAL_LARGE:      return safeMax;
    case ITEM_FIREFLY_BERRY:   return FIREFLY_BERRY_HEAL;
    case ITEM_AMBER_PLUM:      return std::max(1, (safeMax * AMBER_PLUM_HEAL_PERCENT) / 100);
    case ITEM_CLEAR_WATER:     return CLEAR_WATER_HEAL;
    case ITEM_PARTY_STEW:      return PARTY_STEW_HEAL;
    default:                   return 0;
    }
}

std::string Item::getNameForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:      return "小さな薬瓶";
    case ITEM_HEAL_MEDIUM:     return "薬瓶";
    case ITEM_HEAL_LARGE:      return "大きな薬瓶";
    case ITEM_FIREFLY_BERRY:   return "ほたる苺";
    case ITEM_AMBER_PLUM:      return "こはく梅";
    case ITEM_LAMP_OIL:        return "灯り油";
    case ITEM_FINE_LAMP_OIL:   return "上灯り油";
    case ITEM_LIFE_EMBER:      return "命の火種";
    case ITEM_FIRECRACKER:     return "かんしゃく玉";
    case ITEM_SWIFT_CANDY:     return "はやて飴";
    case ITEM_LEAP_MIRROR:     return "跳び鏡";
    case ITEM_LULLABY_BOX:     return "子守りオルゴール";
    case ITEM_HOMING_THREAD:   return "帰り糸";
    case ITEM_HUSH_BELL:       return "しずめ鈴";
    case ITEM_FEATHER_DART:    return "羽矢";
    case ITEM_LUK_COIN:        return "ルク";
    case ITEM_ICE_BALL:        return "氷玉";
    case ITEM_STAR_CHART:      return "星図";
    case ITEM_POWER_TEA:       return "ちから茶";
    case ITEM_GUARD_TEA:       return "まもり茶";
    case ITEM_CLEAR_WATER:     return "澄み水";
    case ITEM_WIND_SPRING:     return "早巻きぜんまい";
    case ITEM_PARTY_STEW:      return "みんなの鍋";
    case ITEM_CALLING_WHISTLE: return "呼び子の笛";
    default:                   return "道具";
    }
}

std::string Item::getDescriptionForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:      return "最大HPの 1/3 を回復する";
    case ITEM_HEAL_MEDIUM:     return "最大HPの 2/3 を回復する";
    case ITEM_HEAL_LARGE:      return "HPを すべて回復する";
    case ITEM_FIREFLY_BERRY:   return "ほんのり光る苺。HPを 30 回復する";
    case ITEM_AMBER_PLUM:      return "琥珀色に熟れた梅。最大HPの 50% を回復する";
    case ITEM_LAMP_OIL:        return "ランタンの油を 50 つぎ足す";
    case ITEM_FINE_LAMP_OIL:   return "ランタンの油を いっぱいまで満たす";
    case ITEM_LIFE_EMBER:      return "持っていると 倒れたとき HP50% で起き上がる";
    case ITEM_FIRECRACKER:     return "目の前の敵に 35 ダメージを与える";
    case ITEM_SWIFT_CANDY:     return "10ターンのあいだ 1ターンに2回行動できる";
    case ITEM_LEAP_MIRROR:     return "この階の 別の場所へ跳びうつる";
    case ITEM_LULLABY_BOX:     return "同じ部屋の敵すべてを 3ターンねむらせる";
    case ITEM_HOMING_THREAD:   return "次の階へ進む（最後の階なら 宿へ帰る）";
    case ITEM_HUSH_BELL:       return "同じ部屋の敵すべてを 5ターン足止めする";
    case ITEM_FEATHER_DART:    return "向いている方向へ投げて 25 ダメージを与える";
    case ITEM_LUK_COIN:        return "灯守たちの通貨。依頼を終えると持ち帰れる";
    case ITEM_ICE_BALL:        return "周囲2マスの敵すべてに 35 ダメージを与える";
    case ITEM_STAR_CHART:      return "この階の地図と 迷い子の居場所を明かす";
    case ITEM_POWER_TEA:       return "この冒険のあいだ STR が 3 上がる";
    case ITEM_GUARD_TEA:       return "この冒険のあいだ VIT が 3 上がる";
    case ITEM_CLEAR_WATER:     return "どく・しびれ・ねむりを治し HPを 15 回復する";
    case ITEM_WIND_SPRING:     return "すべての灯技の待ち時間を なくす";
    case ITEM_PARTY_STEW:      return "自分と仲間全員の HPを 40 回復する";
    case ITEM_CALLING_WHISTLE: return "いちばん近い迷い子の そばへ移動する";
    default:                   return "";
    }
}

std::string Item::getIconForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:      return "●";
    case ITEM_HEAL_MEDIUM:     return "◆";
    case ITEM_HEAL_LARGE:      return "★";
    case ITEM_FIREFLY_BERRY:   return "苺";
    case ITEM_AMBER_PLUM:      return "梅";
    case ITEM_LAMP_OIL:        return "油";
    case ITEM_FINE_LAMP_OIL:   return "油";
    case ITEM_LIFE_EMBER:      return "火";
    case ITEM_FIRECRACKER:     return "爆";
    case ITEM_SWIFT_CANDY:     return "飴";
    case ITEM_LEAP_MIRROR:     return "鏡";
    case ITEM_LULLABY_BOX:     return "音";
    case ITEM_HOMING_THREAD:   return "糸";
    case ITEM_HUSH_BELL:       return "鈴";
    case ITEM_FEATHER_DART:    return "羽";
    case ITEM_LUK_COIN:        return "ル";
    case ITEM_ICE_BALL:        return "氷";
    case ITEM_STAR_CHART:      return "図";
    case ITEM_POWER_TEA:       return "茶";
    case ITEM_GUARD_TEA:       return "茶";
    case ITEM_CLEAR_WATER:     return "水";
    case ITEM_WIND_SPRING:     return "巻";
    case ITEM_PARTY_STEW:      return "鍋";
    case ITEM_CALLING_WHISTLE: return "笛";
    default:                   return "?";
    }
}

SDL_Color Item::getColorForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:      return {130, 235, 160, 255};
    case ITEM_HEAL_MEDIUM:     return {110, 215, 255, 255};
    case ITEM_HEAL_LARGE:      return {255, 225, 90, 255};
    case ITEM_FIREFLY_BERRY:   return {190, 245, 110, 255};
    case ITEM_AMBER_PLUM:      return {255, 185, 70, 255};
    case ITEM_LAMP_OIL:        return {255, 205, 110, 255};
    case ITEM_FINE_LAMP_OIL:   return {255, 160, 60, 255};
    case ITEM_LIFE_EMBER:      return {255, 120, 90, 255};
    case ITEM_FIRECRACKER:     return {255, 120, 60, 255};
    case ITEM_SWIFT_CANDY:     return {130, 255, 200, 255};
    case ITEM_LEAP_MIRROR:     return {200, 160, 255, 255};
    case ITEM_LULLABY_BOX:     return {160, 185, 255, 255};
    case ITEM_HOMING_THREAD:   return {255, 130, 160, 255};
    case ITEM_HUSH_BELL:       return {235, 220, 140, 255};
    case ITEM_FEATHER_DART:    return {215, 225, 235, 255};
    case ITEM_LUK_COIN:        return {255, 215, 0, 255};
    case ITEM_ICE_BALL:        return {150, 230, 255, 255};
    case ITEM_STAR_CHART:      return {170, 170, 255, 255};
    case ITEM_POWER_TEA:       return {255, 140, 120, 255};
    case ITEM_GUARD_TEA:       return {140, 200, 150, 255};
    case ITEM_CLEAR_WATER:     return {180, 240, 255, 255};
    case ITEM_WIND_SPRING:     return {225, 185, 120, 255};
    case ITEM_PARTY_STEW:      return {255, 175, 110, 255};
    case ITEM_CALLING_WHISTLE: return {255, 235, 160, 255};
    default:                   return {255, 255, 255, 255};
    }
}

int Item::getPriceForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:      return 60;
    case ITEM_HEAL_MEDIUM:     return 120;
    case ITEM_HEAL_LARGE:      return 260;
    case ITEM_FIREFLY_BERRY:   return 45;
    case ITEM_AMBER_PLUM:      return 100;
    case ITEM_LAMP_OIL:        return 50;
    case ITEM_FINE_LAMP_OIL:   return 110;
    case ITEM_LIFE_EMBER:      return 500;
    case ITEM_FIRECRACKER:     return 70;
    case ITEM_SWIFT_CANDY:     return 140;
    case ITEM_LEAP_MIRROR:     return 90;
    case ITEM_LULLABY_BOX:     return 130;
    case ITEM_HOMING_THREAD:   return 180;
    case ITEM_HUSH_BELL:       return 160;
    case ITEM_FEATHER_DART:    return 15;
    case ITEM_ICE_BALL:        return 120;
    case ITEM_STAR_CHART:      return 90;
    case ITEM_POWER_TEA:       return 220;
    case ITEM_GUARD_TEA:       return 220;
    case ITEM_CLEAR_WATER:     return 40;
    case ITEM_WIND_SPRING:     return 200;
    case ITEM_PARTY_STEW:      return 170;
    case ITEM_CALLING_WHISTLE: return 150;
    default:                   return 0;
    }
}

bool Item::isStackable(ITEM_TYPE _type)
{
    return (_type == ITEM_FEATHER_DART);
}

bool Item::isCurrency(ITEM_TYPE _type)
{
    return (_type == ITEM_LUK_COIN);
}