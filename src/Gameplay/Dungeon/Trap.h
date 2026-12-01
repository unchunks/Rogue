#pragma once

#include <string>
#include "Ivec2.h"
#include "GenerateDungeon/Enum.h"

/// @brief ダンジョン内のワナエンティティ（踏むか探すまで非表示）
class Trap
{
public:
    Trap() = default;
    Trap(TRAP_TYPE _type, Ivec2 _pos);

    TRAP_TYPE getType() const { return mType; }
    Ivec2 getPos() const { return mPos; }

    bool isRevealed() const { return mRevealed; }
    void reveal() { mRevealed = true; }

    bool isActive() const { return mActive; }
    void deactivate() { mActive = false; }

    /// @brief ワナの日本語名を返す
    std::string getName() const;

    /// @brief ワナの種別名を返す
    static std::string GetTypeName(TRAP_TYPE _type);

private:
    TRAP_TYPE mType = TRAP_POISON;
    Ivec2 mPos{0, 0};
    bool mRevealed = false;
    bool mActive = true;
};
