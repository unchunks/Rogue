#include "Gameplay/Skills/SkillHud.h"

#include <string>

#include "Functions/Util.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/Skill.h"
#include "GenerateDungeon/Const.h"

SkillHud::SkillHud() = default;

SkillHud::~SkillHud()
{
    if (mFont != nullptr)
    {
        TTF_CloseFont(mFont);
        mFont = nullptr;
    }
}

void SkillHud::ensureFontLoaded()
{
    if (mTriedLoadFont)
    {
        return;
    }
    mTriedLoadFont = true;
    mFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 14);
}

void SkillHud::drawText(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color)
{
    if (_renderer == nullptr || mFont == nullptr || _text.empty())
    {
        return;
    }

    SDL_Surface* shadowSurface = TTF_RenderUTF8_Blended(mFont, _text.c_str(), {0, 0, 0, 255});
    if (shadowSurface != nullptr)
    {
        SDL_Texture* shadowTex = SDL_CreateTextureFromSurface(_renderer, shadowSurface);
        if (shadowTex != nullptr)
        {
            SDL_Rect shadowDst = {_x + 1, _y + 1, shadowSurface->w, shadowSurface->h};
            SDL_RenderCopy(_renderer, shadowTex, nullptr, &shadowDst);
            SDL_DestroyTexture(shadowTex);
        }
        SDL_FreeSurface(shadowSurface);
    }

    SDL_Surface* surface = TTF_RenderUTF8_Blended(mFont, _text.c_str(), _color);
    if (surface == nullptr)
    {
        return;
    }

    SDL_Texture* tex = SDL_CreateTextureFromSurface(_renderer, surface);
    if (tex != nullptr)
    {
        SDL_Rect dst = {_x, _y, surface->w, surface->h};
        SDL_RenderCopy(_renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surface);
}

void SkillHud::render(SDL_Renderer* _renderer, const Player& _player)
{
    if (_renderer == nullptr)
    {
        return;
    }
    ensureFontLoaded();
    if (mFont == nullptr)
    {
        return;
    }

    // ログウィンドウ (y=560) の直上に配置するコンパクトバー
    constexpr int LOG_HEIGHT = (15 + 5) * 5 + 5;
    const int barY = SCREEN_HEIGHT - LOG_HEIGHT - SKILL_HUD_HEIGHT;

    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(_renderer, 16, 18, 28, 205);
    SDL_Rect barRect = {0, barY, SCREEN_WIDTH, SKILL_HUD_HEIGHT};
    SDL_RenderFillRect(_renderer, &barRect);

    SDL_SetRenderDrawColor(_renderer, 75, 85, 115, 220);
    SDL_Rect topBorder = {0, barY, SCREEN_WIDTH, 2};
    SDL_RenderFillRect(_renderer, &topBorder);
    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);

    constexpr int SLOT_WIDTH = 208;
    const int textY = barY + 7;

    for (int i = 0; i < SKILL_SLOT_COUNT; ++i)
    {
        const int slotX = 10 + i * SLOT_WIDTH;
        const SKILL_ID id = _player.getSkillSlot(i);
        const int cd = _player.getSkillCooldown(i);

        std::string label = "[" + std::to_string(i + 1) + "] ";
        SDL_Color color = {140, 140, 150, 255};

        if (id == SKILL_NONE)
        {
            label += "---";
        }
        else
        {
            const SkillData& data = SkillDatabase::Get(id);
            label += data.name;
            if (cd <= 0)
            {
                label += " OK";
                color = {135, 235, 255, 255};
            }
            else
            {
                label += " (" + std::to_string(cd) + "T)";
                color = {180, 160, 115, 255};
            }
        }

        drawText(_renderer, label, slotX, textY, color);
    }

    // 右端に気質ステータスを表示
    const ABILITY_TYPE ability = _player.getAbility();
    std::string abilityText = "気質:" + AbilitySystem::GetAbilityName(ability);
    SDL_Color abilityColor = {210, 215, 230, 255};
    if (AbilitySystem::IsFlareUpActive(_player))
    {
        abilityText += "!";
        abilityColor = {255, 165, 70, 255};
    }
    drawText(_renderer, abilityText, 10 + SKILL_SLOT_COUNT * SLOT_WIDTH + 6, textY, abilityColor);
}
