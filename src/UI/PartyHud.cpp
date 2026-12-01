#include "UI/PartyHud.h"

#include <algorithm>

#include "Functions/Util.h"
#include "GenerateDungeon/Const.h"

PartyHud::PartyHud() = default;

PartyHud::~PartyHud()
{
    if (mFont != nullptr)
    {
        TTF_CloseFont(mFont);
        mFont = nullptr;
    }
}

void PartyHud::ensureFontLoaded()
{
    if (mTriedLoadFont)
    {
        return;
    }
    mTriedLoadFont = true;
    mFont = TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 14);
}

void PartyHud::drawText(SDL_Renderer* _renderer, const std::string& _text, int _x, int _y, SDL_Color _color)
{
    if (_renderer == nullptr || mFont == nullptr || _text.empty())
    {
        return;
    }

    SDL_Surface* shadowSurf = TTF_RenderUTF8_Blended(mFont, _text.c_str(), {0, 0, 0, 255});
    if (shadowSurf != nullptr)
    {
        SDL_Texture* shadowTex = SDL_CreateTextureFromSurface(_renderer, shadowSurf);
        if (shadowTex != nullptr)
        {
            SDL_Rect shadowDst = {_x + 1, _y + 1, shadowSurf->w, shadowSurf->h};
            SDL_RenderCopy(_renderer, shadowTex, nullptr, &shadowDst);
            SDL_DestroyTexture(shadowTex);
        }
        SDL_FreeSurface(shadowSurf);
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

void PartyHud::drawMemberRow(
    SDL_Renderer* _renderer,
    int _x,
    int _y,
    const std::string& _name,
    int _level,
    int _nowHp,
    int _maxHp,
    bool _isDead,
    SDL_Color _badgeColor)
{
    const SDL_Color nameColor = _isDead ? SDL_Color{150, 140, 145, 255} : _badgeColor;
    const SDL_Color lvColor = _isDead ? SDL_Color{140, 140, 145, 255} : SDL_Color{215, 225, 240, 255};

    drawText(_renderer, _name, _x, _y, nameColor);
    drawText(_renderer, "Lv." + std::to_string(std::max(1, _level)), _x + 86, _y, lvColor);

    const int barX = _x + 132;
    const int barY = _y + 4;
    const int barW = 86;
    const int barH = 8;

    SDL_Rect bgRect = {barX, barY, barW, barH};
    SDL_SetRenderDrawColor(_renderer, 35, 38, 48, 255);
    SDL_RenderFillRect(_renderer, &bgRect);

    const int safeMax = std::max(1, _maxHp);
    const int clampedHp = std::clamp(_nowHp, 0, safeMax);
    const int fillW = _isDead ? 0 : (barW * clampedHp) / safeMax;

    SDL_Color barColor{70, 230, 110, 255};
    if (clampedHp * 4 <= safeMax)
    {
        barColor = {245, 65, 65, 255};
    }
    else if (clampedHp * 2 <= safeMax)
    {
        barColor = {250, 205, 60, 255};
    }

    if (fillW > 0)
    {
        SDL_Rect fillRect = {barX, barY, fillW, barH};
        SDL_SetRenderDrawColor(_renderer, barColor.r, barColor.g, barColor.b, 255);
        SDL_RenderFillRect(_renderer, &fillRect);
    }

    SDL_SetRenderDrawColor(_renderer, 110, 125, 150, 255);
    SDL_RenderDrawRect(_renderer, &bgRect);

    if (_isDead)
    {
        drawText(_renderer, "たおれた", barX + barW + 8, _y, {230, 105, 105, 255});
    }
    else
    {
        const std::string hpText = std::to_string(clampedHp) + "/" + std::to_string(safeMax);
        const SDL_Color hpTextColor = (clampedHp * 4 <= safeMax)
            ? SDL_Color{255, 120, 120, 255}
            : SDL_Color{245, 245, 250, 255};
        drawText(_renderer, hpText, barX + barW + 8, _y, hpTextColor);
    }
}

void PartyHud::render(SDL_Renderer* _renderer, const Player& _leader, const std::vector<Partner>& _partners)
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

    const int memberCount = 1 + static_cast<int>(_partners.size());
    constexpr int PANEL_X = 8;
    constexpr int PANEL_Y = 82;
    constexpr int PANEL_W = 294;
    constexpr int ROW_H = 22;
    const int panelH = 10 + memberCount * ROW_H;

    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(_renderer, 16, 20, 32, 188);
    SDL_Rect panelRect = {PANEL_X, PANEL_Y, PANEL_W, panelH};
    SDL_RenderFillRect(_renderer, &panelRect);

    SDL_SetRenderDrawColor(_renderer, 85, 115, 165, 215);
    SDL_RenderDrawRect(_renderer, &panelRect);
    SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);

    int rowY = PANEL_Y + 6;
    drawMemberRow(
        _renderer,
        PANEL_X + 8,
        rowY,
        "★リーダー",
        _leader.level,
        _leader.getNowHP(),
        _leader.getMaxHP(),
        _leader.getState() == DEAD,
        SDL_Color{255, 225, 110, 255}
    );
    rowY += ROW_H;

    for (const auto& partner : _partners)
    {
        drawMemberRow(
            _renderer,
            PANEL_X + 8,
            rowY,
            partner.getName(),
            partner.getLevel(),
            partner.getNowHP(),
            partner.getMaxHP(),
            partner.getState() == DEAD,
            partner.getTintColor()
        );
        rowY += ROW_H;
    }
}
