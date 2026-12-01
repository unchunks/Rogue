#pragma once

#include <string>
#include <SDL.h>
#include "../../Ivec2.h"

#include "Enum.h"
#include "Const.h"

/// @brief 時の救助隊仕様のアイテムクラス
class Item
{
public:
    Item();
    Item(ITEM_TYPE _type, Ivec2 _pos, int _amount = 1);
    ~Item();

    /// @brief アイテムの種別を返す
    ITEM_TYPE getType() const { return mType; }

    /// @brief アイテムの位置（データ系座標）を返す
    Ivec2 getPos() const { return mPos; }

    /// @brief アイテムの個数（てつのトゲの本数・ポケの金額等）を返す
    int getAmount() const { return mAmount; }

    /// @brief アイテムの回復量を返す（P4-1: ポーション系は maxHP に比例）
    int getHealAmount(int _maxHP = PLAYER_HP) const;

    /// @brief アイテムの名前を返す
    std::string getName() const;

    /// @brief アイテムの1行説明文を返す
    std::string getDescription() const;

    /// @brief アイテムのアイコン文字を返す
    std::string getIcon() const;

    /// @brief アイテムの表示色を返す
    SDL_Color getColor() const;

    /// @brief アイテムの位置を設定する
    void setPos(Ivec2 _pos) { mPos = _pos; }

    /// @brief アイテムの個数を設定する
    void setAmount(int _amount) { mAmount = (_amount > 0) ? _amount : 1; }

    static int getHealAmountForType(ITEM_TYPE _type, int _maxHP = PLAYER_HP);
    static std::string getNameForType(ITEM_TYPE _type);
    static std::string getDescriptionForType(ITEM_TYPE _type);
    static std::string getIconForType(ITEM_TYPE _type);
    static SDL_Color getColorForType(ITEM_TYPE _type);
    static bool isStackable(ITEM_TYPE _type);
    static bool isCurrency(ITEM_TYPE _type);

private:
    ITEM_TYPE mType;
    Ivec2 mPos;
    int mAmount;
};