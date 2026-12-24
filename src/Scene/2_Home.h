#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

#include "../UI/Button.h"
#include "../Functions/Color.h"
#include "../Functions/Util.h"
#include "../GenerateDungeon/Const.h"
#include "../GenerateDungeon/LTexture.h"
#include "../GenerateDungeon/Enum.h"
#include "Scene.h"

class Home : public Scene
{
public:
    Home();
    ~Home() override;

    void OnEnter() override;

    void Input(SDL_Event event) override;
    void Update() override;
    void Output() override;
    bool HandlesEscape() const override { return mPartyMenuOpen || mLoadoutMenuOpen; }

private:
    void LoadData();
    void PlayMusic();
    void tryStartSelectedMission();
    void handlePartyMenuInput(const SDL_Event& _event);
    void renderPartyMenu(TTF_Font* _bodyFont, TTF_Font* _headFont) const;
    void handleLoadoutMenuInput(const SDL_Event& _event);
    /// @brief 3Dの基地に重ねる細めの表示
    void renderOver3D();
    void renderLoadoutMenu(TTF_Font* _bodyFont, TTF_Font* _headFont) const;

    Button mDungeonButton;

    int mAnimFrame;
    SDL_Rect mBornSleepBox;
    LTexture mBornSleepTexture;
    std::vector<SDL_Rect> mBornSleepSpriteClips;
    LTexture mBgTexture;
    LTexture mEmblemTexture;

    TTF_Font* mSmallFont = nullptr;
    std::string mFeedbackMessage;
    bool mPartyMenuOpen = false;
    int mPartyCursor = 0;
    int mPartyScroll = 0;
    std::string mPartyMenuMessage;
    bool mLoadoutMenuOpen = false;
    int mLoadoutCursor = 0; // 0: 特性, 1..4: わざスロット 0..3
    std::string mLoadoutMessage;
};
