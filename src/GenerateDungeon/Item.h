#pragma once

#include <string>
#include "../../Ivec2.h"

#include "Enum.h"
#include "Const.h"

/// @brief 時の救助隊仕様のアイテムクラス
class Item
{
public:
    Item();
    Item(ITEM_TYPE _type, Ivec2 _pos);
    ~Item();

    /// @brief アイテムの種別を返す
    ITEM_TYPE getType() const { return mType; }

    /// @brief アイテムの位置（データ系座標）を返す
    Ivec2 getPos() const { return mPos; }

    /// @brief アイテムの回復量を返す
    int getHealAmount() const;

    /// @brief アイテムの名前を返す
    std::string getName() const;

    /// @brief アイテムのアイコン文字を返す
    std::string getIcon() const;

    /// @brief アイテムの位置を設定する
    void setPos(Ivec2 _pos) { mPos = _pos; }

private:
    ITEM_TYPE mType;
    Ivec2 mPos;
};