#include "Gameplay/Dungeon/Trap.h"

Trap::Trap(TRAP_TYPE _type, Ivec2 _pos)
    : mType(_type)
    , mPos(_pos)
    , mRevealed(false)
    , mActive(true)
{
}

std::string Trap::getName() const
{
    return GetTypeName(mType);
}

std::string Trap::GetTypeName(TRAP_TYPE _type)
{
    switch (_type)
    {
    case TRAP_POISON:  return "どくのワナ";
    case TRAP_SLEEP:   return "ねむりのワナ";
    case TRAP_WARP:    return "ワープのワナ";
    case TRAP_BLAST:   return "ばくはのワナ";
    case TRAP_MONSTER: return "モンスターのワナ";
    default:           return "ワナ";
    }
}
