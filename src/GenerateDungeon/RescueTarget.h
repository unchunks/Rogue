#pragma once

#include <string>
#include "../../Ivec2.h"

#include "Enum.h"
#include "Const.h"

/// @brief 時の救助隊仕様の救助対象クラス
/// ダンジョン内に閉じ込められたポケモンを表現する
class RescueTarget
{
public:
    RescueTarget();
    RescueTarget(Ivec2 _pos, std::string _name);
    ~RescueTarget();

    /// @brief 救助対象の位置（データ系座標）を返す
    Ivec2 getPos() const { return mPos; }

    /// @brief 救助対象の名前を返す
    std::string getName() const { return mName; }

    /// @brief 救助済みかどうかを返す
    bool isRescued() const { return mRescued; }

    /// @brief 救助済みにする
    void setRescued() { mRescued = true; }

    /// @brief 救助対象の位置を設定する
    void setPos(Ivec2 _pos) { mPos = _pos; }

    /// @brief 救助対象のアイコン文字を返す
    std::string getIcon() const { return "♥"; }

private:
    Ivec2 mPos;
    std::string mName;
    bool mRescued;
};
