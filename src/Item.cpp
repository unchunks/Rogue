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
    case ITEM_HEAL_SMALL:   return std::max(1, safeMax / HEAL_SMALL_DENOM);
    case ITEM_HEAL_MEDIUM:  return std::max(1, (safeMax * HEAL_MEDIUM_NUM) / HEAL_MEDIUM_DENOM);
    case ITEM_HEAL_LARGE:   return safeMax;
    case ITEM_ORAN_BERRY:   return ORAN_BERRY_HEAL;
    case ITEM_SITRUS_BERRY: return std::max(1, (safeMax * SITRUS_BERRY_HEAL_PERCENT) / 100);
    default:                return 0;
    }
}

std::string Item::getNameForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:   return "小ポーション";
    case ITEM_HEAL_MEDIUM:  return "中ポーション";
    case ITEM_HEAL_LARGE:   return "大ポーション";
    case ITEM_ORAN_BERRY:   return "オレンのみ";
    case ITEM_SITRUS_BERRY: return "オボンのみ";
    case ITEM_APPLE:        return "リンゴ";
    case ITEM_BIG_APPLE:    return "おおきなリンゴ";
    case ITEM_REVIVER_SEED: return "ふっかつのタネ";
    case ITEM_BLAST_SEED:   return "ばくれつのタネ";
    case ITEM_QUICK_SEED:   return "すばやさのタネ";
    case ITEM_WARP_ORB:     return "ワープだま";
    case ITEM_SLUMBER_ORB:  return "すいみんだま";
    case ITEM_ESCAPE_ORB:   return "あなぬけのだま";
    case ITEM_PETRIFY_ORB:  return "かなしばりだま";
    case ITEM_IRON_THORN:   return "てつのトゲ";
    case ITEM_POKE_COIN:    return "ポケ";
    default:                return "アイテム";
    }
}

std::string Item::getDescriptionForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:   return "HPを さいだいHPの 1/3 かいふくする";
    case ITEM_HEAL_MEDIUM:  return "HPを さいだいHPの 2/3 かいふくする";
    case ITEM_HEAL_LARGE:   return "HPを まんたんまで かいふくする";
    case ITEM_ORAN_BERRY:   return "たべると HPを 30 かいふくする";
    case ITEM_SITRUS_BERRY: return "たべると HPを さいだいHPの 50% かいふくする";
    case ITEM_APPLE:        return "たべると おなかが 50 かいふくする";
    case ITEM_BIG_APPLE:    return "たべると おなかが まんぷくに なる";
    case ITEM_REVIVER_SEED: return "もっていると たおれたとき じどうで HP50% ふっかつ";
    case ITEM_BLAST_SEED:   return "めのまえの てきに こてい 35ダメージを あたえる";
    case ITEM_QUICK_SEED:   return "10ターンのあいだ 1ターンに 2かい こうどうできる";
    case ITEM_WARP_ORB:     return "フロアの べつのばしょへ ワープする";
    case ITEM_SLUMBER_ORB:  return "おなじへやの てきすべてを 3ターン ねむらせる";
    case ITEM_ESCAPE_ORB:   return "つぎのフロアへ すすむ（さいしゅうかいなら だっしゅつ）";
    case ITEM_PETRIFY_ORB:  return "おなじへやの てきすべてを かなしばりにする";
    case ITEM_IRON_THORN:   return "むいている ほうこうへ なげて こてい25ダメージ";
    case ITEM_POKE_COIN:    return "ミッションクリアで もちかえる おかね";
    default:                return "";
    }
}

std::string Item::getIconForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:   return "●";
    case ITEM_HEAL_MEDIUM:  return "◆";
    case ITEM_HEAL_LARGE:   return "★";
    case ITEM_ORAN_BERRY:   return "実";
    case ITEM_SITRUS_BERRY: return "実";
    case ITEM_APPLE:        return "果";
    case ITEM_BIG_APPLE:    return "果";
    case ITEM_REVIVER_SEED: return "種";
    case ITEM_BLAST_SEED:   return "種";
    case ITEM_QUICK_SEED:   return "種";
    case ITEM_WARP_ORB:     return "玉";
    case ITEM_SLUMBER_ORB:  return "玉";
    case ITEM_ESCAPE_ORB:   return "玉";
    case ITEM_PETRIFY_ORB:  return "玉";
    case ITEM_IRON_THORN:   return "針";
    case ITEM_POKE_COIN:    return "Ｐ";
    default:                return "?";
    }
}

SDL_Color Item::getColorForType(ITEM_TYPE _type)
{
    switch (_type)
    {
    case ITEM_HEAL_SMALL:   return {130, 235, 160, 255};
    case ITEM_HEAL_MEDIUM:  return {110, 215, 255, 255};
    case ITEM_HEAL_LARGE:   return {255, 225, 90, 255};
    case ITEM_ORAN_BERRY:   return {100, 190, 255, 255};
    case ITEM_SITRUS_BERRY: return {255, 215, 70, 255};
    case ITEM_APPLE:        return {255, 100, 100, 255};
    case ITEM_BIG_APPLE:    return {255, 145, 70, 255};
    case ITEM_REVIVER_SEED: return {255, 240, 140, 255};
    case ITEM_BLAST_SEED:   return {255, 120, 60, 255};
    case ITEM_QUICK_SEED:   return {130, 255, 180, 255};
    case ITEM_WARP_ORB:     return {200, 140, 255, 255};
    case ITEM_SLUMBER_ORB:  return {140, 175, 255, 255};
    case ITEM_ESCAPE_ORB:   return {130, 245, 255, 255};
    case ITEM_PETRIFY_ORB:  return {225, 225, 160, 255};
    case ITEM_IRON_THORN:   return {205, 215, 225, 255};
    case ITEM_POKE_COIN:    return {255, 215, 0, 255};
    default:                return {255, 255, 255, 255};
    }
}

bool Item::isStackable(ITEM_TYPE _type)
{
    return (_type == ITEM_IRON_THORN);
}

bool Item::isCurrency(ITEM_TYPE _type)
{
    return (_type == ITEM_POKE_COIN);
}