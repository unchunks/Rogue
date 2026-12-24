#include "GenerateDungeon/Partner.h"

#include <algorithm>
#include <vector>

extern SDL_Renderer* gRenderer;

const PartnerSpeciesInfo& Partner::GetSpeciesInfo(PARTNER_SPECIES _species)
{
    // PARTNER_SPECIES の並びと一致させる
    static const std::vector<PartnerSpeciesInfo> infos = {
        {SPECIES_LEAF_FAWN, "モエギ", 95, 16, 18, ABILITY_CLEAN_BLOOD,
         SKILL_ROOT_SIP, SKILL_LULLABY_POLLEN, SDL_Color{120, 240, 140, 255},
         "若葉の子鹿", "頭の若葉で 朝露をのむ。森の迷い道は ぜんぶ覚えている。"},
        {SPECIES_EMBER_PANDA, "ヒタキ", 85, 21, 14, ABILITY_FLARE_UP,
         SKILL_BONFIRE_WAVE, SKILL_MOON_CUT, SDL_Color{255, 145, 95, 255},
         "残り火の小熊猫", "しっぽの先に 消えない火をともす。寒がりの番人。"},
        {SPECIES_OTTER, "ミナギ", 95, 17, 20, ABILITY_EMBER_HEART,
         SKILL_TIDE_SPEAR, SKILL_DAWN_BELL, SDL_Color{120, 200, 255, 255},
         "川守りのかわうそ", "首の小さな鐘を鳴らし 川霧の夜に 舟を導いてきた。"},
        {SPECIES_THUNDER_OWL, "ナルカ", 85, 19, 15, ABILITY_CRACKLE_FUR,
         SKILL_SPARK_NEEDLE, SKILL_HEAVEN_DRUM, SDL_Color{255, 235, 95, 255},
         "雷ふくろう", "雷雲のなかで生まれた。羽を逆立てると 火花がちる。"},
        {SPECIES_COTTON_HARE, "ワタゲ", 90, 18, 17, ABILITY_FINE_HANDS,
         SKILL_FEATHER_FLURRY, SKILL_TAILWIND, SDL_Color{235, 215, 185, 255},
         "綿毛うさぎ", "風に乗って どこまでも飛ぶ。手先がとても器用。"},
        {SPECIES_STONE_LANTERN, "トウロ", 120, 15, 25, ABILITY_THICK_SHELL,
         SKILL_BELL_HAMMER, SKILL_EARTH_RUMBLE, SDL_Color{190, 200, 205, 255},
         "石灯籠の精", "だれも来ない参道を 百年照らしつづけた。口数は少ない。"},
        {SPECIES_LAMP_MOTH, "ユウガ", 78, 20, 13, ABILITY_TOXIC_SCALES,
         SKILL_STARFALL, SKILL_NIGHT_DEW, SDL_Color{200, 165, 255, 255},
         "灯蛾", "灯にひかれて宿に住みついた。羽の模様は 星座になっている。"},
        {SPECIES_SNOW_HERON, "コユキ", 84, 21, 14, ABILITY_KEEN_EYE,
         SKILL_FROST_RAY, SKILL_MIRROR_SHARD, SDL_Color{205, 240, 255, 255},
         "雪鷺", "ひと声で 湖を凍らせる。舞うときは だれよりも静か。"},
        {SPECIES_BELL_CAT, "リンネ", 88, 18, 16, ABILITY_NIGHT_WATCH,
         SKILL_DAWN_BELL, SKILL_MOON_CUT, SDL_Color{255, 205, 120, 255},
         "鈴猫", "鈴の音で 影を寄せつけない。昼は だいたい寝ている。"},
        {SPECIES_MOLE_MINER, "ツチカ", 105, 20, 19, ABILITY_FINISHER,
         SKILL_STONE_HAIL, SKILL_EARTH_RUMBLE, SDL_Color{210, 160, 110, 255},
         "坑夫もぐら", "額の灯で どんな坑道も掘りぬく。弱った岩を 見のがさない。"},
        {SPECIES_TEAPOT_CRAB, "チャポン", 110, 14, 23, ABILITY_LIGHT_GLEANER,
         SKILL_DAWN_BELL, SKILL_TIDE_SPEAR, SDL_Color{240, 170, 150, 255},
         "急須やどかり", "急須に すんでいる。いれるお茶は ふしぎと傷にきく。"},
        {SPECIES_STAR_NEWT, "ホシミ", 82, 22, 15, ABILITY_INSPIRATION,
         SKILL_STARFALL, SKILL_COMET_THRUST, SDL_Color{150, 180, 255, 255},
         "星いもり", "背中の星は ほんものの夜空と つながっているらしい。"},
    };
    const auto index = static_cast<size_t>(_species);
    return index < infos.size() ? infos[index] : infos[SPECIES_THUNDER_OWL];
}

PARTNER_SPECIES Partner::SpeciesFromName(const std::string& _name)
{
    for (int i = 0; i < static_cast<int>(PARTNER_SPECIES_COUNT); ++i)
    {
        const auto species = static_cast<PARTNER_SPECIES>(i);
        const PartnerSpeciesInfo& info = GetSpeciesInfo(species);
        if (info.name == _name || info.kind == _name)
        {
            return species;
        }
    }
    return SPECIES_THUNDER_OWL;
}

int Partner::ComputeMaxHP(PARTNER_SPECIES _species, int _level)
{
    const PartnerSpeciesInfo& info = GetSpeciesInfo(_species);
    const int lv = std::max(1, _level);
    return info.baseHP + (lv - 1) * PARTNER_LEVEL_UP_HP_BONUS;
}

int Partner::ComputeSTR(PARTNER_SPECIES _species, int _level)
{
    const PartnerSpeciesInfo& info = GetSpeciesInfo(_species);
    const int lv = std::max(1, _level);
    return info.baseSTR + (lv - 1) * PARTNER_LEVEL_UP_STR_BONUS;
}

int Partner::ComputeVIT(PARTNER_SPECIES _species, int _level)
{
    const PartnerSpeciesInfo& info = GetSpeciesInfo(_species);
    const int lv = std::max(1, _level);
    return info.baseVIT + (lv - 1) * PARTNER_LEVEL_UP_VIT_BONUS;
}

Partner::Partner()
    : Partner(SPECIES_THUNDER_OWL, 1, 0, 0)
{
}

Partner::Partner(PARTNER_SPECIES _species, int _level, int _x, int _y)
    : Character(
        _x,
        _y,
        ComputeMaxHP(_species, _level),
        ComputeSTR(_species, _level),
        ComputeVIT(_species, _level),
        ALIVE,
        DOWN,
        PLAYER,
        GetSpeciesInfo(_species).name)
    , mSpecies(_species)
    , mLevel(std::max(1, _level))
    , mExp(0)
    , mRosterIndex(-1)
{
    const PartnerSpeciesInfo& info = GetSpeciesInfo(_species);
    mTintColor = info.tint;
    setAbility(info.ability);
    setSkillSlot(0, info.skill1);
    setSkillSlot(1, info.skill2);
    // characters.png では、灯守（1行）と影の行のあとに仲間が並ぶ
    const int row = 1 + static_cast<int>(ENEMY_TYPE_NUMBER) + static_cast<int>(_species);
    sprile_clips.resize(ANIMATION_FRAMES * static_cast<int>(NO_DIRECTION));
    for (size_t i = 0; i < sprile_clips.size(); ++i)
    {
        sprile_clips[i] = {SPRITE_CHAR_WIDTH * static_cast<int>(i), SPRITE_CHAR_HEIGHT * row, SPRITE_CHAR_WIDTH, SPRITE_CHAR_HEIGHT};
    }
}

Partner::Partner(const RosterMember& _member, int _rosterIndex)
    : Partner(_member.species, _member.level, 0, 0)
{
    if (!_member.name.empty())
    {
        mName = _member.name;
    }
    mExp = std::max(0, _member.exp);
    mRosterIndex = _rosterIndex;
    setAbility(_member.ability);
    setSkillSlot(0, _member.skill1);
    setSkillSlot(1, _member.skill2);
}

void Partner::applyBond(int _percent)
{
    if (_percent <= 0)
    {
        return;
    }
    maxHP += maxHP * _percent / 100;
    STR += STR * _percent / 100;
    VIT += VIT * _percent / 100;
    nowHP = maxHP;
}

void Partner::resetForNewFloor()
{
    isMoved = false;
    mSwappedThisTurn = false;
    resetFloorAbilityState();
    clearStatusConditions();
    mSpecialCooldown = 0;
    mSkillCooldowns.fill(0);
}

void Partner::render(SDL_Rect& _camera)
{
    if (mState == DEAD)
    {
        return;
    }

    const int HP_BAR_H = 5;
    const int safeMaxHp = std::max(1, maxHP);
    SDL_Rect hpBarFrame = {
        mBox.x - _camera.x,
        mBox.y - _camera.y - HP_BAR_H,
        SPRITE_CHAR_WIDTH,
        HP_BAR_H
    };
    SDL_Rect hpBar = {
        mBox.x - _camera.x,
        mBox.y - _camera.y - HP_BAR_H,
        SPRITE_CHAR_WIDTH * std::max(0, nowHP) / safeMaxHp,
        HP_BAR_H
    };

    // 味方専用のシアン系HPバー（敵の緑バーと視覚的に区別）
    SDL_SetRenderDrawColor(gRenderer, 70, 80, 95, 255);
    SDL_RenderFillRect(gRenderer, &hpBarFrame);

    SDL_SetRenderDrawColor(gRenderer, 80, 225, 255, 255);
    SDL_RenderFillRect(gRenderer, &hpBar);

    int spriteNum = static_cast<int>(mDir) * ANIMATION_FRAMES;
    if (isMoved)
    {
        mAnimFrame++;
        if (mAnimFrame >= ANIMATION_FRAMES * FPS / ANIM_SPEED)
        {
            mAnimFrame = 0;
        }
        spriteNum += (mAnimFrame * ANIM_SPEED / FPS);
    }
    else
    {
        mAnimFrame = 0;
    }

    if (spriteNum < 0 || spriteNum >= static_cast<int>(sprile_clips.size()))
    {
        spriteNum = 0;
    }

    SDL_Rect* clip = sprile_clips.empty() ? nullptr : &sprile_clips[spriteNum];
    mCharTexture.render(mBox.x - _camera.x, mBox.y - _camera.y, clip, receivingDamage);
    receivingDamage = false;
}
