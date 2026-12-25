#include "UI/ResultPanel.h"

#include <algorithm>
#include <string>
#include <vector>

#include "GenerateDungeon/Const.h"
#include "Meta/MetaSession.h"
#include "UI/TextCache.h"

extern std::string gLastResult;
extern std::string gDefeatReason;

void renderResultPanel(SDL_Renderer* _renderer, bool _victory, float _seconds)
{
    struct Row { std::string label, value; SDL_Color color; };
    const SDL_Color white = {245, 248, 255, 255}, gold = {255, 222, 105, 255}, cyan = {140, 226, 255, 255}, green = {140, 250, 165, 255};
    const SDL_Color red = {255, 135, 125, 255}, sub = {178, 196, 224, 255};
    const MissionResult& res = MetaSession::Instance().getLastResult();
    const Profile& profile = MetaSession::Instance().getProfile();
    const auto num = [](int _v) { return std::to_string(_v); };

    std::vector<Row> rows;
    std::vector<std::string> stars;
    if (res.valid && _victory)
    {
        rows = {
            {"依頼", res.missionName, white},
            {"迷い子", res.endless ? num(res.rescuedCount) + "人" : num(res.rescuedCount) + "/" + num(res.rescueTarget) + "人", green},
            {"ターン", num(res.turnsUsed) + "/" + num(res.turnLimit), white},
            {res.endless ? "たどり着いた深さ" : "踏破", res.endless ? num(res.floorReached) + "階" : num(res.floorReached) + "/" + num(res.totalFloors) + "階", white},
            {"獲得ルク", "+" + num(res.coinsEarned) + "  (合計 " + num(profile.getCoins()) + ")", gold},
            {"灯守ポイント", "+" + num(res.rankPointsEarned) + "  (" + Profile::getRankName(profile.getRank()) + " " + num(profile.getRankPoints()) + "pt)", cyan},
            {"獲得EXP", "+" + num(res.expEarned) + "  (Lv." + num(profile.getPlayerLevel()) + " " + num(profile.getPlayerExp()) + "/" + num(profile.getExpToNextLevel()) + ")", green},
        };
        if (res.dungeonCoinsFound > 0) { rows.insert(rows.begin() + 5, {"", "うち拾得 " + num(res.dungeonCoinsFound), sub}); }
        if (!res.errandText.empty())
        {
            const bool kept = res.errandCoins > 0;
            rows.push_back({"ことづて", kept ? "はたした  +" + num(res.errandCoins) + "ルク" : "はたせなかった", kept ? gold : sub});
        }
        if (res.newBestDepth) { stars.push_back("最深記録を 更新した！ " + num(res.bestDepth) + "階"); }
        if (res.rankedUp) { stars.push_back("位が 上がった！ " + Profile::getRankName(res.oldRank) + " → " + Profile::getRankName(res.newRank)); }
        if (res.leveledUp) { stars.push_back("レベルアップ！ Lv." + num(res.oldLevel) + " → Lv." + num(res.newLevel)); }
        for (const auto& up : res.partnerLevelUps) { stars.push_back(up.name + " Lv." + num(up.oldLevel) + " → Lv." + num(up.newLevel)); }
        for (const auto& name : res.recruitedNames) { stars.push_back(name + "が 灯守隊に くわわった！"); }
    }
    else if (res.valid)
    {
        rows = {
            {"依頼", res.missionName, white},
            {"到達", res.endless ? num(res.floorReached) + "階" : num(res.floorReached) + "/" + num(res.totalFloors) + "階", white},
            {"迷い子", res.endless ? num(res.rescuedCount) + "人" : num(res.rescuedCount) + "/" + num(res.rescueTarget) + "人", white},
            {"経過ターン", num(res.turnsUsed), white},
            {"失ったルク", "-" + num(res.coinsLost), red},
            {"のこりルク", num(profile.getCoins()), gold},
        };
        stars.push_back(res.defeatReason.empty() ? gDefeatReason : res.defeatReason);
        stars.push_back("倉庫の道具は 無事だった");
    }
    else
    {
        stars.push_back(_victory ? gLastResult : gDefeatReason);
    }

    TextCache& text = TextCache::Instance();
    constexpr int W = 404, ROW_H = 27;
    const int x = SCREEN_WIDTH - W - 22, h = 96 + static_cast<int>(rows.size()) * ROW_H + static_cast<int>(stars.size()) * 24;
    const int y = std::max(20, (SCREEN_HEIGHT - 110 - h) / 2);
    const SDL_Color accent = _victory ? SDL_Color{255, 214, 96, 235} : SDL_Color{190, 110, 130, 225};
    drawGlassPanel(_renderer, {x, y, W, h}, accent, 185);
    text.draw(_renderer, _victory ? (res.valid && res.endless ? "帰還！" : "灯火、とどく！") : "灯が 消えた……", x + W / 2, y + 16, _victory ? gold : red, 42, true, TextCache::CENTER);
    fillRect(_renderer, x + 24, y + 70, W - 48, 2, accent);

    // 依頼主からの返事（左下）
    if (_victory && res.valid && !res.clearText.empty())
    {
        const float t = std::clamp((_seconds - 1.0f) / 0.6f, 0.0f, 1.0f);
        if (t > 0.0f)
        {
            const SDL_Rect letter = {22, SCREEN_HEIGHT - 128, SCREEN_WIDTH - W - 66, 106};
            drawGlassPanel(_renderer, letter, {214, 170, 104, static_cast<Uint8>(225.0f * t)}, static_cast<Uint8>(185.0f * t));
            if (t >= 1.0f)
            {
                text.drawWrapped(_renderer, res.clearText, letter.x + 20, letter.y + 18, white, 14, letter.w - 40, 25);
            }
        }
    }

    // 1行ずつ現れる
    int line = 0;
    const auto reveal = [&]() {
        const float t = std::clamp((_seconds - 0.35f - 0.11f * static_cast<float>(line++)) / 0.25f, 0.0f, 1.0f);
        return static_cast<Uint8>(255.0f * t);
    };
    int rowY = y + 82;
    for (const Row& row : rows)
    {
        const Uint8 a = reveal();
        text.draw(_renderer, row.label, x + 26, rowY, sub, 14, false, TextCache::LEFT, a);
        text.draw(_renderer, row.value, x + W - 26, rowY, row.color, 14, true, TextCache::RIGHT, a);
        rowY += ROW_H;
    }
    for (const std::string& s : stars)
    {
        text.draw(_renderer, (_victory ? "★ " : "") + s, x + W / 2, rowY + 2, _victory ? gold : sub, 14, false, TextCache::CENTER, reveal());
        rowY += 24;
    }
}

void renderResultButtons(SDL_Renderer* _renderer, bool _homePressed, bool _menuPressed)
{
    const char* labels[2] = {"宿へもどる", "もういちど出る"};
    const bool pressed[2] = {_homePressed, _menuPressed};
    constexpr int W = 197, H = 52;
    for (int i = 0; i < 2; ++i)
    {
        const int x = SCREEN_WIDTH - 22 - 404 + i * (W + 10), y = SCREEN_HEIGHT - 74 + (pressed[i] ? 3 : 0);
        drawGlassPanel(_renderer, {x, y, W, H}, {255, 222, 110, 235}, pressed[i] ? 235 : 180);
        TextCache::Instance().draw(_renderer, std::to_string(i + 1), x + 24, y + 11, {255, 222, 110, 255}, 28, true, TextCache::CENTER);
        TextCache::Instance().draw(_renderer, labels[i], x + 116, y + 18, {255, 255, 255, 255}, 14, true, TextCache::CENTER);
    }
}
