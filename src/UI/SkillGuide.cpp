#include "UI/SkillGuide.h"

#include <cmath>
#include <string>

#include "Core/AudioSystem.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/Skill.h"
#include "GenerateDungeon/Const.h"
#include "Render3D/Effects3D.h"
#include "UI/TextCache.h"

namespace
{
constexpr SDL_Rect PANEL = {10, 160, 300, 386};
constexpr int PAD = 14;
constexpr int ROW_H = 27;

constexpr SDL_Color GOLD = {255, 222, 105, 255};
constexpr SDL_Color WHITE = {245, 248, 255, 255};
constexpr SDL_Color SUB = {184, 202, 228, 255};
constexpr SDL_Color DIM = {128, 138, 164, 255};
constexpr SDL_Color CYAN = {140, 226, 255, 255};
constexpr SDL_Color GREEN = {140, 250, 165, 255};

SDL_Color toneOf(SKILL_ID _id)
{
    const Vec3 c = Effects3D::skillColor(_id);
    const auto channel = [](float _v) { return static_cast<Uint8>(90.0f + 165.0f * std::sqrt(clamp01(_v))); };
    return {channel(c.x), channel(c.y), channel(c.z), 255};
}

std::string powerLabel(const SkillData& _skill)
{
    if (_skill.powerMultiplier <= 0.0)
    {
        return "なし（補助）";
    }
    const std::string percent = std::to_string(static_cast<int>(_skill.powerMultiplier * 100.0 + 0.5)) + "%";
    return _skill.effect == SkillEffect::MULTI_HIT ? percent + " × " + std::to_string(_skill.effectValue) + "回" : percent;
}
} // namespace

void SkillGuide::open(const Player& _player)
{
    mOpen = true;
    if (_player.getSkillSlot(mSlot) == SKILL_NONE)
    {
        mSlot = 0;
    }
    AudioSystem::Instance().Play("ui_open");
}

void SkillGuide::close()
{
    mOpen = false;
}

void SkillGuide::select(int _slot, const Player& _player)
{
    if (_player.getSkillSlot(_slot) == SKILL_NONE)
    {
        AudioSystem::Instance().Play("ui_denied");
        return;
    }
    mSlot = _slot;
    AudioSystem::Instance().Play("ui_cursor");
}

SkillGuide::Result SkillGuide::handleInput(const SDL_Event& _event, const Player& _player)
{
    // 開いたキーを押し続けても閉じないように、キーリピートは無視する
    if (!mOpen || _event.type != SDL_KEYDOWN || _event.key.repeat != 0)
    {
        return {};
    }
    switch (_event.key.keysym.sym)
    {
    case SDLK_1:
    case SDLK_2:
    case SDLK_3:
    case SDLK_4:
        select(_event.key.keysym.sym - SDLK_1, _player);
        return {};
    case SDLK_w:
    case SDLK_UP:
        return {Action::TURN, UP};
    case SDLK_a:
    case SDLK_LEFT:
        return {Action::TURN, LEFT};
    case SDLK_s:
    case SDLK_DOWN:
        return {Action::TURN, DOWN};
    case SDLK_d:
    case SDLK_RIGHT:
        return {Action::TURN, RIGHT};
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
    case SDLK_SPACE:
    case SDLK_z:
        if (!_player.canUseSkillSlot(mSlot))
        {
            AudioSystem::Instance().Play("ui_denied");
            return {};
        }
        close();
        return {Action::USE, NO_DIRECTION};
    case SDLK_k:
    case SDLK_x:
    case SDLK_ESCAPE:
        close();
        AudioSystem::Instance().Play("ui_cancel");
        return {};
    default:
        return {};
    }
}

void SkillGuide::render(SDL_Renderer* _renderer, const Player& _player, int _foes) const
{
    if (!mOpen)
    {
        return;
    }
    TextCache& text = TextCache::Instance();
    const int x = PANEL.x + PAD, right = PANEL.x + PANEL.w - PAD, w = PANEL.w - PAD * 2;
    drawGlassPanel(_renderer, PANEL, {130, 190, 255, 235}, 225);
    text.draw(_renderer, "灯技を たしかめる", x, PANEL.y + 10, GOLD, 14, true);
    text.draw(_renderer, "[K]とじる", right, PANEL.y + 10, SUB, 14, false, TextCache::RIGHT);

    int y = PANEL.y + 34;
    for (int i = 0; i < SKILL_SLOT_COUNT; ++i, y += ROW_H)
    {
        const SKILL_ID id = _player.getSkillSlot(i);
        const bool selected = i == mSlot, ready = id != SKILL_NONE && _player.canUseSkillSlot(i);
        const SDL_Color tone = toneOf(id);
        fillRect(_renderer, x - 4, y, w + 8, ROW_H - 3, selected ? SDL_Color{52, 78, 130, 235} : SDL_Color{24, 32, 56, 170});
        if (selected)
        {
            fillRect(_renderer, x - 4, y, 3, ROW_H - 3, GOLD);
        }
        fillRect(_renderer, x + 4, y + 3, 19, 18, ready ? tone : SDL_Color{66, 72, 94, 255});
        text.draw(_renderer, std::to_string(i + 1), x + 13, y + 5, WHITE, 14, true, TextCache::CENTER);
        if (id == SKILL_NONE)
        {
            text.draw(_renderer, "---", x + 32, y + 5, DIM);
            continue;
        }
        text.draw(_renderer, SkillDatabase::Get(id).name, x + 32, y + 5, selected ? GOLD : ready ? WHITE : DIM, 14, selected);
        text.draw(_renderer, ready ? "つかえる" : "あと" + std::to_string(_player.getSkillCooldown(i)), right, y + 5, ready ? tone : DIM, 14, false, TextCache::RIGHT);
    }

    const SkillData& skill = SkillDatabase::Get(_player.getSkillSlot(mSlot));
    const auto line = [&](const std::string& _label, const std::string& _value, SDL_Color _color) {
        text.draw(_renderer, _label, x, y, SUB);
        text.draw(_renderer, _value, right, y, _color, 14, false, TextCache::RIGHT);
        y += 18;
    };
    y += 6;
    fillRect(_renderer, x, y, w, 1, {120, 150, 210, 170});
    y += 8;
    line("威力", powerLabel(skill), WHITE);
    line("届くところ", SkillDatabase::GetShapeLabel(skill.shape, skill.range), WHITE);
    line("効きめ", SkillDatabase::GetEffectLabel(skill), WHITE);
    line("使ったあとの間", std::to_string(skill.cooldown) + "ターン", WHITE);
    if (skill.shape != SkillShape::SELF && skill.shape != SkillShape::PARTY_HEAL)
    {
        line("この向きで当たる敵", std::to_string(_foes) + "体", _foes > 0 ? GREEN : DIM);
    }
    y += 3;
    y += text.drawWrapped(_renderer, skill.description, x, y, SUB, 14, w, 18) * 18;

    // 気質と操作は、灯技の説明の長さによらず下にそろえる
    int foot = PANEL.y + PANEL.h - 86;
    fillRect(_renderer, x, foot, w, 1, {120, 150, 210, 170});
    text.draw(_renderer, "気質「" + AbilitySystem::GetAbilityName(_player.getAbility()) + "」", x, foot + 7, CYAN);
    text.drawWrapped(_renderer, AbilitySystem::GetAbilityDescription(_player.getAbility()), x, foot + 25, SUB, 14, w, 17);
    text.draw(_renderer, "[1-4]えらぶ [方向]むき [Enter]つかう", PANEL.x + PANEL.w / 2, PANEL.y + PANEL.h - 22, WHITE, 14, false, TextCache::CENTER);
}
