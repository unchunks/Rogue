#include "GenerateDungeon/Item.h"

Item::Item()
    : mType(ITEM_HEAL_SMALL), mPos(0, 0)
{
}

Item::Item(ITEM_TYPE _type, Ivec2 _pos)
    : mType(_type), mPos(_pos)
{
}

Item::~Item()
{
}

int Item::getHealAmount() const
{
    switch (mType)
    {
    case ITEM_HEAL_SMALL:  return HEAL_SMALL;
    case ITEM_HEAL_MEDIUM: return HEAL_MEDIUM;
    case ITEM_HEAL_LARGE:  return HEAL_LARGE;
    default:               return 0;
    }
}

std::string Item::getName() const
{
    switch (mType)
    {
    case ITEM_HEAL_SMALL:  return "ちいさなけいystone";
    case ITEM_HEAL_MEDIUM: return "けいystone";
    case ITEM_HEAL_LARGE:  return "おおきなけいystone";
    default:               return "アイテム";
    }
}

std::string Item::getIcon() const
{
    switch (mType)
    {
    case ITEM_HEAL_SMALL:  return "●";
    case ITEM_HEAL_MEDIUM: return "◆";
    case ITEM_HEAL_LARGE:  return "★";
    default:               return "?";
    }
}