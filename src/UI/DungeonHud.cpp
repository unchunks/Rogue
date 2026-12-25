#include "UI/DungeonHud.h"

#include <algorithm>
#include <cmath>

#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/Skill.h"
#include "Render3D/Effects3D.h"
#include "UI/TextCache.h"

namespace
{
constexpr Uint32 BANNER_MS = 3000;
constexpr int STATUS_H = 337;
const SDL_Color WHITE = {245, 248, 255, 255};
const SDL_Color SUB = {178, 196, 224, 255};
const SDL_Color GOLD = {255, 222, 105, 255};
const SDL_Color CYAN = {140, 226, 255, 255};
const SDL_Color RED = {255, 110, 100, 255};

SDL_Color rgb(unsigned _c)
{
    return {static_cast<Uint8>(_c >> 16 & 0xFF), static_cast<Uint8>(_c >> 8 & 0xFF), static_cast<Uint8>(_c & 0xFF), 255};
}

SDL_Color hpColor(float _ratio)
{
    return _ratio > 0.5f ? SDL_Color{92, 232, 122, 255} : _ratio > 0.25f ? SDL_Color{250, 208, 70, 255} : SDL_Color{250, 78, 70, 255};
}

void drawGauge(SDL_Renderer* _renderer, int _x, int _y, int _w, int _h, float _ratio, SDL_Color _color)
{
    fillRect(_renderer, _x - 1, _y - 1, _w + 2, _h + 2, {8, 10, 20, 230});
    fillRect(_renderer, _x, _y, _w, _h, {46, 44, 62, 255});
    const int fill = static_cast<int>(std::ceil(_w * std::clamp(_ratio, 0.0f, 1.0f)));
    fillRect(_renderer, _x, _y, fill, _h, _color);
    fillRect(_renderer, _x, _y, fill, std::max(1, _h / 3), {255, 255, 255, 90});
}

std::string statusText(const Character& _c)
{
    std::string s;
    if (_c.isPoisoned()) { s += "どく" + std::to_string(_c.getPoisonTurns()) + " "; }
    if (_c.isSleeping()) { s += "ねむり" + std::to_string(_c.getSleepTurns()) + " "; }
    if (_c.isStunned()) { s += "しびれ" + std::to_string(_c.getStunnedTurns()) + " "; }
    if (_c.isSpeedBoosted()) { s += "追い風" + std::to_string(_c.getSpeedBoostTurns()) + " "; }
    return s;
}
} // namespace

void DungeonHud::render(SDL_Renderer* _renderer, const State& _state, DungeonView3D& _view)
{
    _view.renderLabels(_renderer);
    renderParty(_renderer, _state);
    renderStatus(_renderer, _state, _view);
    renderLog(_renderer, _state);
    renderSkills(_renderer, _state.player);
    renderFlames(_renderer, _state.flames, 10 + STATUS_H + 8);
    if (_state.mapOpen)
    {
        const SDL_Rect panel = {(SCREEN_WIDTH - 508) / 2, 26, 508, 530};
        drawGlassPanel(_renderer, panel, {130, 190, 255, 230}, 225);
        TextCache::Instance().draw(_renderer, _view.themeTitle(), panel.x + 14, panel.y + 8, GOLD);
        TextCache::Instance().draw(_renderer, "[M] とじる", panel.x + panel.w - 14, panel.y + 8, SUB, 14, false, TextCache::RIGHT);
        _view.renderMinimap(_renderer, {panel.x + 14, panel.y + 36, 480, 480}, true);
    }
    renderBanner(_renderer, _state, _view);
}

void DungeonHud::renderParty(SDL_Renderer* _renderer, const State& _state) const
{
    TextCache& text = TextCache::Instance();
    const Player& p = _state.player;
    constexpr int X = 10, Y = 10, W = 262;
    const int h = 66 + static_cast<int>(_state.partners.size()) * 26;
    drawGlassPanel(_renderer, {X, Y, W, h});

    const float ratio = static_cast<float>(p.getNowHP()) / std::max(1, p.getMaxHP());
    text.draw(_renderer, "灯守", X + 10, Y + 7, GOLD);
    text.draw(_renderer, "Lv." + std::to_string(p.level), X + 74, Y + 7, SUB);
    text.draw(_renderer, std::to_string(std::max(0, p.getNowHP())) + "/" + std::to_string(p.getMaxHP()), X + W - 10, Y + 7, ratio <= 0.25f ? RED : WHITE, 14, true, TextCache::RIGHT);
    drawGauge(_renderer, X + 11, Y + 27, W - 22, 9, ratio, hpColor(ratio));

    const float oil = static_cast<float>(p.getOil()) / std::max(1, p.getMaxOil());
    text.draw(_renderer, "油", X + 10, Y + 42, oil <= 0.2f ? RED : SUB);
    drawGauge(_renderer, X + 61, Y + 48, 70, 5, oil, oil <= 0.2f ? RED : SDL_Color{255, 172, 74, 255});
    const std::string status = statusText(p);
    text.draw(_renderer, status.empty() ? AbilitySystem::GetAbilityName(p.getAbility()) : status, X + W - 10, Y + 42,
              status.empty() ? (AbilitySystem::IsFlareUpActive(p) ? SDL_Color{255, 165, 70, 255} : CYAN) : SDL_Color{255, 190, 250, 255}, 14, false, TextCache::RIGHT);

    int y = Y + 64;
    for (const Partner& m : _state.partners)
    {
        const bool dead = m.getState() == DEAD;
        const float r = static_cast<float>(m.getNowHP()) / std::max(1, m.getMaxHP());
        text.draw(_renderer, m.getName(), X + 10, y + 2, dead ? SDL_Color{140, 140, 150, 255} : WHITE);
        const std::string s = statusText(m);
        text.draw(_renderer, s.empty() ? "Lv." + std::to_string(m.getLevel()) : s, X + 90, y + 2, s.empty() ? SUB : SDL_Color{255, 190, 250, 255});
        if (dead)
        {
            text.draw(_renderer, "たおれた", X + W - 10, y + 2, RED, 14, false, TextCache::RIGHT);
        }
        else
        {
            text.draw(_renderer, std::to_string(m.getNowHP()) + "/" + std::to_string(m.getMaxHP()), X + W - 10, y + 2, WHITE, 14, false, TextCache::RIGHT);
        }
        drawGauge(_renderer, X + 11, y + 19, W - 22, 3, dead ? 0.0f : r, hpColor(r));
        y += 26;
    }
}

void DungeonHud::renderStatus(SDL_Renderer* _renderer, const State& _state, DungeonView3D& _view) const
{
    TextCache& text = TextCache::Instance();
    constexpr int W = 180, X = SCREEN_WIDTH - W - 10, Y = 10;
    drawGlassPanel(_renderer, {X, Y, W, STATUS_H});

    text.draw(_renderer, _view.themeTitle(), X + 10, Y + 8, WHITE);
    text.draw(_renderer, std::to_string(_state.floor) + (_state.mission.isEndless() ? "" : "/" + std::to_string(_state.mission.getFloorCount())) + "階", X + W - 10, Y + 8, GOLD, 14, true, TextCache::RIGHT);
    fillRect(_renderer, X + 10, Y + 30, 160, 160, {6, 9, 20, 120});
    _view.renderMinimap(_renderer, {X + 10, Y + 30, 160, 160}, false);

    const auto row = [&](int _y, const std::string& _label, const std::string& _value, SDL_Color _color) {
        text.draw(_renderer, _label, X + 12, _y, SUB);
        text.draw(_renderer, _value, X + W - 12, _y, _color, 14, true, TextCache::RIGHT);
    };
    const int turns = std::max(0, _state.mission.getRemainingTurns());
    row(Y + 196, "残りターン", std::to_string(turns), turns <= 20 ? RED : GOLD);
    row(Y + 215, "迷い子", std::to_string(_state.mission.getRescuedCount()) + (_state.mission.isEndless() ? "人" : "/" + std::to_string(_state.mission.getRescueTarget())), {130, 250, 150, 255});
    row(Y + 234, "もちもの", std::to_string(_state.bagUsed) + "/" + std::to_string(_state.bagMax), WHITE);
    row(Y + 253, "ルク", std::to_string(_state.coins), {255, 215, 90, 255});
    const NightMoodInfo& mood = NightMoods::Get(_state.mood);
    row(Y + 272, "夜模様", mood.name, rgb(mood.color));
    const auto lit = std::count_if(_state.lamps.begin(), _state.lamps.end(), [](const WayLamp& _lamp) { return _lamp.lit; });
    row(Y + 291, "道灯", std::to_string(lit) + "/" + std::to_string(_state.lamps.size()), {255, 196, 120, 255});
    const bool broken = _state.errand.isActive() && _state.errand.isBroken(_state.mission);
    row(Y + 310, "ことづて", _state.errand.isActive() ? _state.errand.getProgress(_state.mission) : "なし", !_state.errand.isActive() || broken ? SDL_Color{140, 148, 170, 255} : GOLD);
}

void DungeonHud::renderFlames(SDL_Renderer* _renderer, const GiftFlames& _flames, int _top)
{
    constexpr int W = 122, ROW = 19, X = SCREEN_WIDTH - W - 10, MAX_ROWS = 9;
    TextCache& text = TextCache::Instance();
    std::vector<GIFT_FLAME> owned;
    for (int i = 0; i < GIFT_FLAME_COUNT; ++i)
    {
        if (_flames.level(static_cast<GIFT_FLAME>(i)) > 0) { owned.push_back(static_cast<GIFT_FLAME>(i)); }
    }
    const int rows = std::min(MAX_ROWS, static_cast<int>(owned.size()));
    for (int i = 0; i < rows; ++i)
    {
        const GiftFlameInfo& info = GiftFlames::Get(owned[static_cast<size_t>(i)]);
        const SDL_Color tone = rgb(info.color);
        const int y = _top + i * ROW, level = _flames.level(info.id);
        fillRect(_renderer, X, y, W, ROW - 2, {8, 11, 24, 170});
        fillRect(_renderer, X, y, 4, ROW - 2, tone);
        text.draw(_renderer, info.name, X + 10, y, tone);
        for (int n = 0; n < level && info.maxLevel > 1; ++n)
        {
            fillRect(_renderer, X + W - 9 - n * 8, y + 6, 5, 5, tone);
        }
    }
}

void DungeonHud::renderSkills(SDL_Renderer* _renderer, const Player& _player) const
{
    TextCache& text = TextCache::Instance();
    constexpr int W = 200, H = 42, GAP = 6;
    const int left = SCREEN_WIDTH - 10 - W * 2 - GAP, top = SCREEN_HEIGHT - 10 - H * 2 - GAP;
    text.draw(_renderer, "[Shift]むき [K]灯技 [F]さがす [Space]まつ [I]もちもの [M]ちず", SCREEN_WIDTH - 12, top - 23, SUB, 14, false, TextCache::RIGHT, 205);

    for (int i = 0; i < SKILL_SLOT_COUNT; ++i)
    {
        const int x = left + (i % 2) * (W + GAP), y = top + (i / 2) * (H + GAP);
        const SKILL_ID id = _player.getSkillSlot(i);
        if (id == SKILL_NONE)
        {
            drawGlassPanel(_renderer, {x, y, W, H}, {80, 88, 110, 150}, 120);
            text.draw(_renderer, "---", x + 44, y + 13, {130, 138, 160, 255});
            continue;
        }
        const SkillData& data = SkillDatabase::Get(id);
        const int cooldown = _player.getSkillCooldown(i);
        const bool ready = cooldown <= 0;
        const Vec3 c = Effects3D::skillColor(id);
        const auto channel = [](float _v) { return static_cast<Uint8>(90.0f + 165.0f * std::sqrt(clamp01(_v))); };
        const SDL_Color tone = {channel(c.x), channel(c.y), channel(c.z), 255};
        drawGlassPanel(_renderer, {x, y, W, H}, ready ? SDL_Color{tone.r, tone.g, tone.b, 235} : SDL_Color{84, 92, 116, 190}, ready ? 175 : 140);

        // 番号の札
        fillRect(_renderer, x + 7, y + 8, 26, 26, ready ? tone : SDL_Color{66, 72, 94, 255});
        fillRect(_renderer, x + 7, y + 8, 26, 3, {255, 255, 255, 80});
        text.draw(_renderer, std::to_string(i + 1), x + 20, y + 13, WHITE, 14, true, TextCache::CENTER);
        text.draw(_renderer, data.name, x + 42, y + 6, ready ? WHITE : SDL_Color{150, 158, 182, 255});
        if (ready)
        {
            text.draw(_renderer, "つかえる", x + 42, y + 22, tone);
        }
        else
        {
            const float progress = 1.0f - static_cast<float>(cooldown) / std::max(1, data.cooldown);
            drawGauge(_renderer, x + 43, y + 27, 92, 5, progress, tone);
            text.draw(_renderer, "あと" + std::to_string(cooldown), x + W - 9, y + 21, SUB, 14, false, TextCache::RIGHT);
        }
    }
}

void DungeonHud::renderLog(SDL_Renderer* _renderer, const State& _state) const
{
    if (_state.log.empty())
    {
        return;
    }
    constexpr int LINES = 5, LINE_H = 18, W = 548;
    const int count = static_cast<int>(_state.log.size());
    const int first = std::max(0, count - LINES);
    const int h = (count - first) * LINE_H + 14; // 行数に合わせて下から伸びる
    const int x = 10, y = SCREEN_HEIGHT - 10 - h;
    drawGlassPanel(_renderer, {x, y, W, h}, {104, 136, 190, 170}, 145);
    for (int i = first; i < count; ++i)
    {
        const int fromNewest = count - 1 - i;
        TextCache::Instance().draw(_renderer, _state.log[i], x + 12, y + 6 + (i - first) * LINE_H, WHITE, 14, false, TextCache::LEFT, static_cast<Uint8>(std::max(110, 255 - fromNewest * 34)));
    }
}

void DungeonHud::renderBanner(SDL_Renderer* _renderer, const State& _state, const DungeonView3D& _view) const
{
    const Uint32 elapsed = SDL_GetTicks() - mBannerStart;
    if (mBannerStart == 0 || elapsed >= BANNER_MS)
    {
        return;
    }
    const float t = static_cast<float>(elapsed) / BANNER_MS;
    const float show = smoothstepf(0.06f, 0.22f, t) * (1.0f - smoothstepf(0.78f, 1.0f, t));
    const Uint8 alpha = static_cast<Uint8>(255.0f * show);
    const int cy = 214, half = static_cast<int>(210.0f * smoothstepf(0.04f, 0.34f, t));
    // 中央から左右へ伸びる帯
    for (int i = 0; i < 12; ++i)
    {
        const int w = half * 2 * (12 - i) / 12;
        fillRect(_renderer, SCREEN_WIDTH / 2 - w / 2, cy - 8, w, 104, {8, 11, 26, static_cast<Uint8>(show * 15.0f)});
    }
    fillRect(_renderer, SCREEN_WIDTH / 2 - half, cy - 10, half * 2, 2, {255, 222, 110, alpha});
    fillRect(_renderer, SCREEN_WIDTH / 2 - half, cy + 96, half * 2, 2, {255, 222, 110, alpha});
    TextCache& text = TextCache::Instance();
    if (_state.mood != MOOD_CALM)
    {
        const NightMoodInfo& mood = NightMoods::Get(_state.mood);
        const SDL_Color tone = rgb(mood.color);
        for (int i = 0; i < 12; ++i)
        {
            const int w = half * 2 * (12 - i) / 12;
            fillRect(_renderer, SCREEN_WIDTH / 2 - w / 2, cy + 98, w, 58, {8, 11, 26, static_cast<Uint8>(show * 15.0f)});
        }
        text.draw(_renderer, "― " + mood.name + " ―", SCREEN_WIDTH / 2, cy + 106, tone, 18, true, TextCache::CENTER, alpha);
        text.draw(_renderer, mood.effect, SCREEN_WIDTH / 2, cy + 132, WHITE, 14, false, TextCache::CENTER, alpha);
    }
    const bool last = !_state.mission.isEndless() && _state.floor >= _state.mission.getFloorCount();
    text.draw(_renderer, _state.mission.getName(), SCREEN_WIDTH / 2, cy, CYAN, 14, false, TextCache::CENTER, alpha);
    text.draw(_renderer, _view.themeTitle(), SCREEN_WIDTH / 2, cy + 20, WHITE, 42, true, TextCache::CENTER, alpha);
    text.draw(_renderer, (last ? "いちばん深く  " : "地下 ") + std::to_string(_state.floor) + "階", SCREEN_WIDTH / 2, cy + 72, GOLD, 14, true, TextCache::CENTER, alpha);
}
