#pragma once

#include <string>
#include "../../Ivec2.h"

#include "Enum.h"
#include "Const.h"

/// @brief 迷い子クラス
/// ダンジョン内に閉じ込められた迷い子を表現する
class RescueTarget
{
public:
    RescueTarget();
    RescueTarget(Ivec2 _pos, std::string _name);
    ~RescueTarget();

    /// @brief 迷い子の位置（データ系座標）を返す
    Ivec2 getPos() const { return mPos; }

    /// @brief 迷い子の名前を返す
    std::string getName() const { return mName; }

    /// @brief 見つけ済みかどうかを返す
    bool isRescued() const { return mRescued; }

    /// @brief 見つけ済みにする
    void setRescued() { mRescued = true; }

    /// @brief 迷い子の位置を設定する
    void setPos(Ivec2 _pos) { mPos = _pos; }

    /// @brief 迷い子のアイコン文字を返す
    std::string getIcon() const { return "♥"; }

private:
    Ivec2 mPos;
    std::string mName;
    bool mRescued;
};
