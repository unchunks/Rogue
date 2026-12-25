#pragma once

#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <SDL.h>

#include "Core/EventBus.h"
#include "Core/GameEvents.h"
#include "Gameplay/Dungeon/NightMood.h"
#include "Gameplay/Dungeon/Trap.h"
#include "Gameplay/Dungeon/WaySite.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Item.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/RescueTarget.h"
#include "GenerateDungeon/Room.h"
#include "Render3D/DungeonBuilder.h"
#include "Render3D/Effects3D.h"
#include "Render3D/Renderer3D.h"

/// @brief ダンジョンの状態を写し取り、3Dの見た目として動かす。
/// ロジックは1手ぶんを一気に進め、こちらは移動・攻撃・被弾を順に見せる
class DungeonView3D
{
public:
    /// @brief ゲーム側の状態への参照
    struct Source
    {
        const CELL_TYPE (*floor)[FLOOR_W];
        const Player& player;
        const std::vector<Partner>& partners;
        std::vector<Enemy>& enemies;
        std::vector<Item>& items;
        std::vector<RescueTarget>& targets;
        const std::vector<Trap>& traps;
        const std::vector<WaySite>& sites;
        const std::vector<WayLamp>& lamps;
    };

    void SubscribeTo(EventBus& _bus);

    /// @brief フロアの世界を作り直す
    void loadFloor(const Source& _src, const DungeonPlan& _plan, const std::shared_ptr<VoxelWorld>& _world);
    /// @brief ロジックの1ステップごとに状態を写す
    void sync(const Source& _src);
    /// @brief 描画フレームごとに動かし、レンダラーへ登録する
    void frame(float _time, float _dt);

    /// @brief ダメージ数値・HPバー・名前（UI座標）
    void renderLabels(SDL_Renderer* _renderer);
    void renderMinimap(SDL_Renderer* _renderer, const SDL_Rect& _area, bool _large);

    /// @brief 演出の途中で、次の入力を待つべきか
    bool isBusy() const;
    void setDescend(float _t) { mDescend = _t; }

    /// @brief 床に光らせて示すマス（向いている先や、灯技が届くところ）
    struct Mark
    {
        Ivec2 tile;
        bool hit = false; // 当たる敵がいる
    };
    void setMarks(std::vector<Mark> _marks, const Vec3& _color) { mMarks = std::move(_marks); mMarkColor = _color; }
    /// @brief 灯技を確かめているあいだ、左の説明に隠れないよう引いて右へ寄せる
    void setInspect(bool _on) { mInspecting = _on; }
    /// @brief 直前の出来事が画面に見えるまでの秒数（音を合わせるのに使う）
    float cue() const { return mWorld ? mCue : 0.0f; }
    void zoom(float _steps) { mZoomTarget = std::min(1.7f, std::max(0.62f, mZoomTarget * std::pow(0.9f, _steps))); }
    bool hasFloor() const { return mWorld != nullptr; }
    const char* themeTitle() const { return dungeon3d::themeName(mTheme); }
    void reset();
    /// @brief この階の地図をすべて明かす（星図）
    void revealAll();
    /// @brief 場所のわかっているマスを、地図に書きこむ
    void markKnown(Ivec2 _tile, int _reach = 1);
    void setMood(NIGHT_MOOD _mood) { mMood = _mood; }

private:
    enum class Kind { HERO, PARTNER, ENEMY };

    struct Actor
    {
        Kind kind = Kind::ENEMY;
        const VoxelModel* model = nullptr;
        std::string name;
        Vec3 goal;                 // ロジック上の位置
        Vec3 pos;                  // 見た目の位置
        float yaw = 0.0f;
        float yawGoal = 0.0f;
        float walk = 0.0f;
        float walkPhase = 0.0f;
        float attack = -1.0f;
        float hurt = 0.0f;
        float flash = 0.0f;
        Vec3 flashColor{1.0f, 1.0f, 1.0f};
        float appear = 1.0f;       // 出現の進み具合
        float dissolve = 0.0f;
        float barTimer = 0.0f;     // HPバーを出しておく残り時間
        float shownHp = 1.0f;
        float statusTimer = 0.0f;
        int hp = 1, maxHp = 1;
        int type = -1;
        bool dead = false;
        bool boss = false;
        float ring = 0.0f;       // 足元の輪の大きさ
        bool elite = false;        // 名うての影
        bool charging = false;     // 大技を溜めている
        CHARGE_SHAPE shape = CHARGE_SHAPE::SQUARE; // その大技の形
        float veil = 0.0f;         // 霧に隠れている度合い
        bool ghost = false;        // 倒れる演出のために残した分身
        bool asleep = false, stunned = false, poisoned = false, fast = false;
        float seed = 0.0f;
    };

    struct Pending
    {
        float delay;
        std::function<void()> action;
    };

    struct Popup
    {
        Vec3 pos;
        std::string text;
        SDL_Color color;
        float age = 0.0f;
        float life = 1.0f;
        bool large = false;
        float drift = 0.0f;
    };

    struct Pickup
    {
        ITEM_TYPE type;
        Ivec2 tile;
        float age = 0.0f;
        bool present = true;
    };

    static Vec3 tileCenter(int _x, int _y) { return {_x * 16.0f + 8.0f, dungeon3d::FLOOR_Y, _y * 16.0f + 8.0f}; }
    static float dirYaw(DIRECTION _dir);

    void place(int _key, Kind _kind, const VoxelModel& _model, int _type, const Character& _c);
    int findActor(const std::string& _name, const Vec3& _near) const;
    void schedule(float _delay, std::function<void()> _action) { mPending.push_back({_delay, std::move(_action)}); }
    void popup(const Vec3& _pos, const std::string& _text, SDL_Color _color, bool _large, float _life = 1.0f);
    void onCombat(const CombatEvent& _evt);
    void onSkill(const SkillUsedEvent& _evt);
    void updateActor(int _key, Actor& _actor, float _dt);
    void drawActor(int _key, const Actor& _actor) const;
    void drawCamera(float _dt);
    void reveal();
    Vec3 floorTint(const Vec3& _pos) const;

    std::shared_ptr<VoxelWorld> mWorld;
    DungeonTheme mTheme = DungeonTheme::RUINS;
    std::map<int, Actor> mActors;
    std::vector<Pending> mPending;
    std::vector<Popup> mPopups;
    std::vector<Pickup> mPickups;
    struct Target { Ivec2 tile; std::string name; PARTNER_SPECIES species; };
    std::vector<Target> mTargets;
    std::vector<Trap> mTraps;
    std::vector<WaySite> mSites;
    struct Lamp { Ivec2 tile; bool lit; float glow; };
    std::vector<Lamp> mLamps;
    NIGHT_MOOD mMood = MOOD_CALM;
    std::vector<Ivec2> mStairs;
    std::vector<DungeonPlan::RoomRect> mRooms;
    std::array<std::array<uint8_t, FLOOR_W>, FLOOR_H> mCells{};
    std::array<std::array<uint8_t, FLOOR_W>, FLOOR_H> mSeen{};
    Effects3D mFx;

    float mTime = 0.0f;
    float mBeat = 0.0f;            // 順番に見せる演出の残り時間
    float mCue = 0.0f;             // 直前の出来事が見えるまでの時間
    float mSkillLand = -1.0f;      // 灯技の命中時刻（同じ手番のダメージをまとめる）
    std::string mSkillUser;
    float mDescend = 0.0f;
    float mIntro = 0.0f;
    float mZoom = 1.0f;
    float mZoomTarget = 1.0f;
    float mHurtScreen = 0.0f;
    float mOilRatio = 1.0f;        // ランタンの明るさに使う油の残り
    bool mSealed = false;          // 主がいて階段が封じられているか
    bool mRevealAll = false;
    float mStepCarry = 0.0f;
    bool mStepSound = false;       // 足音は2歩に1度だけ鳴らす
    std::vector<Mark> mMarks;
    Vec3 mMarkColor{1.0f, 1.0f, 1.0f};
    bool mInspecting = false;
    float mInspect = 0.0f;         // 引いて見せている度合い
    Vec3 mFocus;
    int mNextGhost = 100000;
};
