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
    case TRAP_POISON:     return "毒けむりの罠";
    case TRAP_SLEEP:      return "まどろみの罠";
    case TRAP_WARP:       return "迷い風の罠";
    case TRAP_BLAST:      return "火薬の罠";
    case TRAP_SHADOW:     return "影よせの罠";
    case TRAP_OIL_LEAK:   return "油もれの罠";
    case TRAP_SKILL_SEAL: return "技封じの罠";
    case TRAP_WEB:        return "くもの巣の罠";
    default:              return "罠";
    }
}
