#pragma once

#include <array>
#include <vector>

#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enum.h"

/// @brief ダンジョン内の持ち物バッグ（容量上限・スタック対応）を管理するクラス
class ItemInventory
{
public:
    ItemInventory();

    /// @brief 所持品をすべて空にする
    void clear();

    /// @brief 指定アイテムの所持数を返す
    int getCount(ITEM_TYPE _type) const;

    /// @brief 指定アイテムの所持数を直接設定する（容量・スタック上限は呼び出し側または load 時に調整）
    void setCount(ITEM_TYPE _type, int _count);

    /// @brief バッグの最大容量を返す
    int getCapacity() const { return mCapacity; }

    /// @brief バッグ容量の上限を設定する
    void setCapacity(int _capacity);

    /// @brief 現在使用中のバッグ枠数を返す
    int getUsedCapacity() const;

    /// @brief 残りの空き枠数を返す
    int getFreeCapacity() const;

    /// @brief バッグが満杯かどうかを返す
    bool isFull() const;

    /// @brief 指定アイテムを指定個数追加できるか判定する
    bool canAdd(ITEM_TYPE _type, int _amount = 1) const;

    /// @brief 指定アイテムを指定個数追加する（容量超過・通貨の場合は false）
    bool add(ITEM_TYPE _type, int _amount = 1);

    /// @brief 指定アイテムを指定個数消費する（所持数不足の場合は false）
    bool remove(ITEM_TYPE _type, int _amount = 1);

    /// @brief 合計アイテム個数（HUD表示用・スタックの合計含む）を返す
    int getTotalItemCount() const;

    /// @brief 所持しているバッグアイテム種別の一覧を返す
    std::vector<ITEM_TYPE> getOwnedTypes() const;

    /// @brief 配列からバッグ上限まで読み込む
    void loadFromArray(const int _arr[ITEM_TYPE_NUMBER]);

    /// @brief 所持数を配列へ書き出す
    void copyToArray(int _arr[ITEM_TYPE_NUMBER]) const;

    const std::array<int, ITEM_TYPE_NUMBER>& raw() const { return mCounts; }

private:
    static int computeSlotsFor(ITEM_TYPE _type, int _count);

    std::array<int, ITEM_TYPE_NUMBER> mCounts{};
    int mCapacity = BAG_CAPACITY;
};
