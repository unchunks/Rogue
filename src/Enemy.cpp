#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Partner.h"

#include <vector>

Enemy::Enemy(const Enemy& other)
    : Character(other), ID(other.ID), EXP(other.EXP), elapsedTurn(other.elapsedTurn), enemy_type(other.enemy_type)
{
    maxHP = other.maxHP;
    STR   = other.STR;
    VIT   = other.VIT;
    mName = other.mName;
    mBox  = other.mBox;
    mState = other.mState;
    mDir   = other.mDir;
    mCategory  = other.mCategory;
    nowHP  = other.nowHP;
    isMoved = other.isMoved;
    sprile_clips = other.sprile_clips;
    route = other.route;
    goal = other.goal;
    nextPos = other.nextPos;
    mIsBoss = other.mIsBoss;
    mIsCharging = other.mIsCharging;
    mChargeTimer = other.mChargeTimer;
    mChargeCount = other.mChargeCount;
    mChargeShape = other.mChargeShape;
    mSightBonus = other.mSightBonus;
    mElite = other.mElite;
}

Enemy& Enemy::operator=(const Enemy& other)
{
    if (this != &other)
    {
        Character::operator=(other);
        ID = other.ID;
        EXP = other.EXP;
        elapsedTurn = other.elapsedTurn;
        enemy_type = other.enemy_type;
        route = other.route;
        goal = other.goal;
        nextPos = other.nextPos;
        mIsBoss = other.mIsBoss;
        mIsCharging = other.mIsCharging;
        mChargeTimer = other.mChargeTimer;
        mChargeCount = other.mChargeCount;
        mChargeShape = other.mChargeShape;
        mSightBonus = other.mSightBonus;
        mElite = other.mElite;
    }
    return *this;
}

const EnemySpec& Enemy::GetSpec(ENEMY_TYPE _type)
{
    // ENEMY_TYPE の並びと一致させる
    static const std::vector<EnemySpec> specs = {
        {DEKA, "デカ", DEKA_HP, DEKA_STR, DEKA_VIT, DEKA_EXP,
         ABILITY_THICK_SHELL, SKILL_EARTH_RUMBLE, SKILL_NONE, false,
         "岩のような体で 道をふさぐ。腹をすかせた影が 石を食べつづけた姿。"},
        {GURI, "グリ", GURI_HP, GURI_STR, GURI_VIT, GURI_EXP,
         ABILITY_BURR_COAT, SKILL_LANTERN_BASH, SKILL_SELF_BURN, true,
         "見つけた相手を どこまでも追ってくる。とげだらけの小さな狩人。"},
        {JELYF, "ジェリフ", JELYF_HP, JELYF_STR, JELYF_VIT, JELYF_EXP,
         ABILITY_CRACKLE_FUR, SKILL_SPARK_NEEDLE, SKILL_FROST_RAY, false,
         "水気をふくんだ影。触れた手が ぱちぱちと しびれる。"},
        {YUMMY, "ヤミー", YUMMY_HP, YUMMY_STR, YUMMY_VIT, YUMMY_EXP,
         ABILITY_LIGHT_GLEANER, SKILL_WARM_LIGHT, SKILL_ROOT_SIP, false,
         "なんでも のみこんで 傷を治す。やわらかいが しぶとい。"},
        {CRYSTAL, "クリスタル", CRYSTAL_HP, CRYSTAL_STR, CRYSTAL_VIT, CRYSTAL_EXP,
         ABILITY_EMBER_HEART, SKILL_FROST_RAY, SKILL_HEAVEN_DRUM, false,
         "凍った灯の かけら。硬く、最後の一撃を こらえる。"},
        {GROSSPIDER, "グロスパイダー", GROSSPIDER_HP, GROSSPIDER_STR, GROSSPIDER_VIT, GROSSPIDER_EXP,
         ABILITY_TOXIC_SCALES, SKILL_INK_BOMB, SKILL_LULLABY_POLLEN, false,
         "灯の糸を 食いやぶる大ぐも。殴ると どくの毛が ささる。"},
        {IRON, "アイアン", IRON_HP, IRON_STR, IRON_VIT, IRON_EXP,
         ABILITY_EMBER_HEART, SKILL_BELL_HAMMER, SKILL_MOON_CUT, false,
         "打ち捨てられた鐘や 鎖が寄りあつまった影。"},
        {TATSU, "タツ", TATSU_HP, TATSU_STR, TATSU_VIT, TATSU_EXP,
         ABILITY_KEEN_EYE, SKILL_DUSK_BREATH, SKILL_BONFIRE_WAVE, true,
         "夕闇を吐く 小さな竜。急所をねらって 追ってくる。"},
        {BALL, "ボール", BALL_HP, BALL_STR, BALL_VIT, BALL_EXP,
         ABILITY_NIGHT_WATCH, SKILL_HEAVEN_DRUM, SKILL_TAILWIND, false,
         "ころがるほどに 雷をためる玉。ねむらない。"},
        {SOOT, "煤だま", SOOT_HP, SOOT_STR, SOOT_VIT, SOOT_EXP,
         ABILITY_QUICK_STEP, SKILL_SPARK_NEEDLE, SKILL_SELF_BURN, true,
         "消えた灯の 煤があつまったもの。灯の匂いに 群がってくる。"},
        {KASA, "笠きのこ", KASA_HP, KASA_STR, KASA_VIT, KASA_EXP,
         ABILITY_TOXIC_SCALES, SKILL_LULLABY_POLLEN, SKILL_NIGHT_DEW, false,
         "夜にだけ 笠をひらく。胞子を吸うと ねむくなる。"},
        {MASKLING, "面わらし", MASKLING_HP, MASKLING_STR, MASKLING_VIT, MASKLING_EXP,
         ABILITY_KEEN_EYE, SKILL_MIRROR_SHARD, SKILL_MOON_CUT, false,
         "祭りの面に やどった影。笑い声のあと 会心の一撃がくる。"},
        {SICKLE, "鎌虫", SICKLE_HP, SICKLE_STR, SICKLE_VIT, SICKLE_EXP,
         ABILITY_FINISHER, SKILL_MOON_CUT, SKILL_FEATHER_FLURRY, true,
         "月明かりを刈る虫。弱った相手を 見のがさない。"},
        {WISP, "鬼火", WISP_HP, WISP_STR, WISP_VIT, WISP_EXP,
         ABILITY_FLARE_UP, SKILL_BONFIRE_WAVE, SKILL_SUNSET_FEAST, false,
         "帰れなかった灯。追いつめるほど 激しく燃える。"},
        {HUSK, "うつろ鎧", HUSK_HP, HUSK_STR, HUSK_VIT, HUSK_EXP,
         ABILITY_THICK_SHELL, SKILL_BELL_HAMMER, SKILL_SELF_BURN, false,
         "中身のない鎧。からっぽの足音だけが 近づいてくる。"},
        {GAZER, "のぞき眼", GAZER_HP, GAZER_STR, GAZER_VIT, GAZER_EXP,
         ABILITY_CRACKLE_FUR, SKILL_FROST_RAY, SKILL_DUSK_BREATH, false,
         "暗がりから こちらを見ている。目をそらしても むだ。"},
        {SCORPION, "熔岩さそり", SCORPION_HP, SCORPION_STR, SCORPION_VIT, SCORPION_EXP,
         ABILITY_BURR_COAT, SKILL_INK_BOMB, SKILL_STONE_HAIL, true,
         "炉の熱を ためこんだ さそり。毒の針と 岩を飛ばす。"},
        {RIME_HOUND, "氷柱狼", RIME_HOUND_HP, RIME_HOUND_STR, RIME_HOUND_VIT, RIME_HOUND_EXP,
         ABILITY_QUICK_STEP, SKILL_SNOW_LULLABY, SKILL_FROST_RAY, true,
         "吹雪の夜を かける狼。群れからはぐれた足あとを追う。"},
        {BOSS_ANTLER, "枯れ角の主", BOSS_ANTLER_HP, BOSS_ANTLER_STR, BOSS_ANTLER_VIT, BOSS_EXP,
         ABILITY_THICK_SHELL, SKILL_ROOT_SIP, SKILL_THORN_CAGE, true,
         "遺跡に根をはった 枯れ森の王。角の灯が ともると 大地が鳴る。",
         "枯れ野の足踏み", SKILL_EARTH_RUMBLE},
        {BOSS_ANGLER, "霧の提灯魚", BOSS_ANGLER_HP, BOSS_ANGLER_STR, BOSS_ANGLER_VIT, BOSS_EXP,
         ABILITY_NIGHT_WATCH, SKILL_TIDE_SPEAR, SKILL_INK_BOMB, true,
         "霧を泳ぐ大魚。やさしい灯で 迷い子を おびきよせる。",
         "よどみの大波", SKILL_NIGHT_DEW},
        {BOSS_GOLEM, "石仮面の番人", BOSS_GOLEM_HP, BOSS_GOLEM_STR, BOSS_GOLEM_VIT, BOSS_EXP,
         ABILITY_EMBER_HEART, SKILL_STONE_HAIL, SKILL_BELL_HAMMER, true,
         "砂の都を守りつづける石像。守るべき人は もういない。",
         "王墓の鉄槌", SKILL_EARTH_RUMBLE},
        {BOSS_FURNACE, "炉心の巨人", BOSS_FURNACE_HP, BOSS_FURNACE_STR, BOSS_FURNACE_VIT, BOSS_EXP,
         ABILITY_FLARE_UP, SKILL_BONFIRE_WAVE, SKILL_SELF_BURN, true,
         "炉の火を 独り占めにした巨人。胸の炉が 赤くなったら 離れること。",
         "炉心開放", SKILL_GREAT_DAWN},
        {BOSS_MOTH, "氷衣の女王", BOSS_MOTH_HP, BOSS_MOTH_STR, BOSS_MOTH_VIT, BOSS_EXP,
         ABILITY_TOXIC_SCALES, SKILL_FROST_RAY, SKILL_SNOW_LULLABY, true,
         "灯にこがれて 凍りついた蛾の女王。羽ばたきひとつで 吹雪になる。",
         "氷翅のひと振り", SKILL_STARFALL},
        {BOSS_CLOCK, "大時計の主", BOSS_CLOCK_HP, BOSS_CLOCK_STR, BOSS_CLOCK_VIT, BOSS_EXP,
         ABILITY_INSPIRATION, SKILL_COMET_THRUST, SKILL_HEAVEN_DRUM, true,
         "夜明けの時刻を 盗んだ大時計。針が重なると 時が落ちてくる。",
         "零時の鐘", SKILL_GREAT_DAWN},
        {BOSS_YONAKA, "ヨナカ", BOSS_YONAKA_HP, BOSS_YONAKA_STR, BOSS_YONAKA_VIT, BOSS_EXP,
         ABILITY_NIGHT_WATCH, SKILL_SUNSET_FEAST, SKILL_DUSK_BREATH, true,
         "底なしの夜 そのもの。むかし いちばん大きな灯だった と言われている。",
         "よるのとばり", SKILL_STARFALL},
    };
    const auto index = static_cast<size_t>(_type);
    return index < specs.size() ? specs[index] : specs[DEKA];
}

Enemy::Enemy(ENEMY_TYPE _enemy_type, int _id)
    : ID(_id), EXP(0), elapsedTurn(0), enemy_type(_enemy_type), mIsBoss(IsBossType(_enemy_type))
{
    const EnemySpec& spec = GetSpec(_enemy_type);
    maxHP = spec.hp;
    STR   = spec.str;
    VIT   = spec.vit;
    EXP   = spec.exp;
    mName = spec.name;
    setAbility(spec.ability);
    setSkillSlot(0, spec.skill1);
    setSkillSlot(1, spec.skill2);

    mBox.x = 0;
    mBox.y = 0;
    mState = SEARCH;
    mDir = DOWN;
    mCategory = ENEMY;
    nowHP = maxHP;
}

Enemy::Enemy(int _x, int _y, int _maxHP, int _STR, int _VIT, int _id)
    : Character(_x, _y, _maxHP, _STR, _VIT, SEARCH, DOWN, ENEMY, "名もなき影")
    , ID(_id), EXP(DEKA_EXP), elapsedTurn(0), enemy_type(DEKA), mIsBoss(false)
{
}

void Enemy::applyThreat(int _level)
{
    if (_level <= 0)
    {
        return;
    }
    maxHP += maxHP * THREAT_HP_PERCENT * _level / 100;
    STR   += STR * THREAT_STR_PERCENT * _level / 100;
    VIT   += VIT * THREAT_VIT_PERCENT * _level / 100;
    nowHP = maxHP;
}

const EliteSpec& Enemy::GetEliteSpec(ELITE_TRAIT _trait)
{
    // ELITE_TRAIT の並びと一致させる
    static const std::vector<EliteSpec> specs = {
        {ELITE_TRAIT::NONE, "", ABILITY_NONE, ""},
        {ELITE_TRAIT::HARD, "岩肌の", ABILITY_THICK_SHELL, "岩のように 硬いらしい"},
        {ELITE_TRAIT::SWIFT, "疾風の", ABILITY_QUICK_STEP, "つづけて 二度おそってくるらしい"},
        {ELITE_TRAIT::THORN, "いばらの", ABILITY_BURR_COAT, "なぐると とげが返ってくるらしい"},
        {ELITE_TRAIT::VENOM, "毒まといの", ABILITY_TOXIC_SCALES, "触れると どくに おかされるらしい"},
        {ELITE_TRAIT::SPARK, "雷まといの", ABILITY_CRACKLE_FUR, "触れると しびれるらしい"},
        {ELITE_TRAIT::KEEN, "千里眼の", ABILITY_KEEN_EYE, "急所を ねらってくるらしい"},
        {ELITE_TRAIT::REAPER, "灯狩りの", ABILITY_FINISHER, "弱った相手を 見のがさないらしい"},
        {ELITE_TRAIT::BLAZE, "燃えさかる", ABILITY_FLARE_UP, "追いつめるほど 強くなるらしい"},
    };
    const auto index = static_cast<size_t>(_trait);
    return index < specs.size() ? specs[index] : specs[0];
}

void Enemy::promote(ELITE_TRAIT _trait)
{
    const EliteSpec& spec = GetEliteSpec(_trait);
    if (spec.trait == ELITE_TRAIT::NONE || mIsBoss || isElite())
    {
        return;
    }
    mElite = _trait;
    mName = spec.title + " " + mName;
    setAbility(spec.ability);
    maxHP = maxHP * ELITE_HP_PERCENT / 100;
    STR = STR * ELITE_STR_PERCENT / 100;
    EXP *= 3;
    nowHP = maxHP;
}

void Enemy::setCharging(bool _charging)
{
    if (_charging)
    {
        mChargeShape = chargeShapeOf(enemy_type, mChargeCount, nowHP * 2 <= maxHP);
        ++mChargeCount;
    }
    mIsCharging = _charging;
    mChargeTimer = 0;
}

Enemy::~Enemy()
{
    route.clear();
    route.shrink_to_fit();
}

void Enemy::walk(const std::vector<class Tile>& _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies, const std::vector<class Partner>* _partners)
{
    std::vector<Character> otherCharacters;
    if (_player.getState() != DEAD)
    {
        otherCharacters.push_back(static_cast<Character>(_player));
    }
    if (_partners != nullptr)
    {
        for (const auto& partner : *_partners)
        {
            if (partner.getState() != DEAD)
            {
                otherCharacters.push_back(static_cast<Character>(partner));
            }
        }
    }
    for (const auto& enemy : _otherEnemies)
    {
        if (enemy.getState() == DEAD || enemy.getDataPos() == getDataPos())
            continue;

        otherCharacters.push_back(static_cast<Character>(enemy));
    }

    bool touched = moveTo(nextPos, _tiles, otherCharacters);
    if (touched)
    {
        elapsedTurn = ENEMY_SEARCH_INTERVAL + 1;
    }

    if (onTileCenter() && (mState == SEARCH || !canPursue()))
    {
        if (!route.empty())
        {
            nextPos = route[0];
            route.pop_front();
        }
        elapsedTurn++;
    }
}

void Enemy::walkTo(Ivec2 _destination, const std::vector<class Tile>& _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies)
{
    _destination.x = _destination.x / TILE_W;
    _destination.y = _destination.y / TILE_H;

    nextPos = _destination;

    walk(_tiles, _player, _otherEnemies);
}

void Enemy::setGoal(CELL_TYPE _dungeon[FLOOR_H][FLOOR_W], Ivec2 _goal)
{
    if (_goal.x >= FLOOR_W || _goal.y >= FLOOR_H || _goal.x < 0 || _goal.y < 0)
    {
        SDL_Log("Goal position error");
        return;
    }
    goal = _goal;
    route.clear();

    route = AStar::AStar(_dungeon, getDataPos(), goal);
    if (!route.empty())
    {
        route.pop_front(); // 現在地をポップ
    }

    if (route.empty())
    {
        return;
    }

    nextPos = route.at(0);
    route.pop_front();
    elapsedTurn = 0;
}

std::string Enemy::attack(Character& _opponent)
{
    if (!onTileCenter())
    {
        return "";
    }
    
    elapsedTurn++;
    return Character::attack(_opponent);
}

bool Enemy::find(Character _opponent)
{
    if (!onTileCenter())
        return false;

    const int range = (mIsBoss ? BOSS_FIND_RANGE : ENEMY_FIND_RANGE) + mSightBonus;
    return (getDataPos().manhattan(_opponent.getDataPos()) <= range);
}

bool Enemy::mustUpdateRoute()
{
    if (!onTileCenter())
        return false;

    bool result = ((static_cast<int>(route.size()) < 1) || (elapsedTurn > ENEMY_SEARCH_INTERVAL));

    if (result)
    {
        routeClear();
    }
    return result;
}

bool Enemy::changeState(Character _opponent)
{
    if (!onTileCenter())
        return false;

    if (nowHP <= 0)
    {
        setState(DEAD);
        routeClear();
        return true;
    }
    else if (find(_opponent) && mState != FOUND)
    {
        setState(FOUND);
        routeClear();
        return true;
    }
    else if (!find(_opponent) && mState != SEARCH)
    {
        setState(SEARCH);
        routeClear();
        return false;
    }

    return false;
}
