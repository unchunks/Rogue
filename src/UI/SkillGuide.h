#pragma once

#include <SDL.h>

#include "GenerateDungeon/Player.h"

/// @brief ダンジョンの中で、灯技の内容と届くマスをターンを使わずに確かめる画面
class SkillGuide
{
public:
    enum class Action
    {
        NONE,
        USE,    // 選んでいる灯技を使う
        TURN    // その場で向きを変える
    };

    struct Result
    {
        Action action = Action::NONE;
        DIRECTION dir = NO_DIRECTION;
    };

    bool isOpen() const { return mOpen; }
    int getSlot() const { return mSlot; }
    void open(const Player& _player);
    void close();

    Result handleInput(const SDL_Event& _event, const Player& _player);

    /// @param _foes いまの向きで当たる敵の数
    void render(SDL_Renderer* _renderer, const Player& _player, int _foes) const;

private:
    void select(int _slot, const Player& _player);

    bool mOpen = false;
    int mSlot = 0;
};
