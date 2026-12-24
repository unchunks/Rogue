#pragma once

#include <string>
#include <SDL.h>
#include "../../Ivec2.h"

#include "Enum.h"
#include "Const.h"

/// @brief 道具クラス
class Item
{
public:
    Item();
    Item(ITEM_TYPE _type, Ivec2 _pos, int _amount = 1);
    ~Item();

    /// @brief 道具の種別を返す
    ITEM_TYPE getType() const { return mType; }

    /// @brief 道具の位置（データ系座標）を返す
    Ivec2 getPos() const { return mPos; }

    /// @brief 道具の個数（羽矢の本数・ルクの金額等）を返す
    int getAmount() const { return mAmount; }

    /// @brief 道具の回復量を返す（ポーション系は maxHP に比例）
    int getHealAmount(int _maxHP = PLAYER_HP) const;

    /// @brief 道具の名前を返す
    std::string getName() const;

    /// @brief 道具の1行説明文を返す
    std::string getDescription() const;

    /// @brief 道具のアイコン文字を返す
    std::string getIcon() const;

    /// @brief 道具の表示色を返す
    SDL_Color getColor() const;

    /// @brief 道具の位置を設定する
    void setPos(Ivec2 _pos) { mPos = _pos; }

    /// @brief 道具の個数を設定する
    void setAmount(int _amount) { mAmount = (_amount > 0) ? _amount : 1; }

    static int getHealAmountForType(ITEM_TYPE _type, int _maxHP = PLAYER_HP);
    static std::string getNameForType(ITEM_TYPE _type);
    static std::string getDescriptionForType(ITEM_TYPE _type);
    static std::string getIconForType(ITEM_TYPE _type);
    static SDL_Color getColorForType(ITEM_TYPE _type);
    /// @brief よろず屋での値段（ルク）を返す（売り物でなければ 0）
    static int getPriceForType(ITEM_TYPE _type);
    static bool isStackable(ITEM_TYPE _type);
    static bool isCurrency(ITEM_TYPE _type);

private:
    ITEM_TYPE mType;
    Ivec2 mPos;
    int mAmount;
};