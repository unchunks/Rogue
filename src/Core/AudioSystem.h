#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "Core/EventBus.h"
#include "Core/GameEvents.h"
#include "Core/ResourceManager.h"
#include "GenerateDungeon/Enum.h"
#include "Ivec2.h"

/// @brief 曲と効果音を鳴らす。音は assets/music と assets/sound に、1つずつ名前を付けて置いてある。
/// リソースが設定されていないとき（テストなど）は何もしない
class AudioSystem
{
public:
    static AudioSystem& Instance();

    /// @brief リソースマネージャを設定する。nullptr を渡すと音をすべて止める
    void SetResources(ResourceManager* _resources);

    /// @brief ダンジョンの出来事を購読する
    void SubscribeTo(EventBus& _bus);

    /// @brief 直前の出来事が画面に見えるまでの秒数を返す関数を設定する（音を見た目に合わせる）
    void SetCue(std::function<float()> _cue) { mCue = std::move(_cue); }

    /// @brief 音を聞く位置（灯守のいるマス）
    void SetListener(Ivec2 _tile) { mListener = _tile; }

    /// @brief 足音の種類を土地に合わせる
    void SetGround(REALM_TYPE _realm) { mGround = _realm; }

    /// @brief 効果音を鳴らす
    /// @param _name assets/sound の下のファイル名（拡張子なし）
    void Play(const std::string& _name, float _delay = 0.0f);

    /// @brief マスの位置に合わせて、遠いほど小さく、左右に振って鳴らす
    void PlayAt(const std::string& _name, int _tileX, int _tileY, float _delay = 0.0f);

    void PlayStep();
    void PlayItem(ITEM_TYPE _type);

    /// @brief まだ鳴り始めていない効果音を取り消す
    void Cancel(const std::string& _name);

    /// @brief 曲を切り替える（同じ曲なら鳴らし続ける）
    void PlayMusic(const std::string& _song);
    /// @brief 短い知らせを1度だけ鳴らし、終わったら次の曲へ移る
    void PlayJingle(const std::string& _jingle, const std::string& _next);
    void FadeOutMusic(int _ms);

    /// @brief 土地ごとの曲名を返す
    static const char* RealmSong(REALM_TYPE _realm);

    /// @brief 画面に合わせて曲を切り替える。ダンジョンの曲は階ごとに Dungeon が選ぶ
    void OnSceneChanged(SCENE _scene);

    /// @brief 予約した効果音と、曲の切り替えを進める
    void Update(float _dt);

private:
    struct Pending
    {
        std::string name;
        float delay = 0.0f;
        float gain = 1.0f;
        float pan = 0.0f; // -1（左）..1（右）
    };

    AudioSystem() = default;

    float cue() const { return mCue ? mCue() : 0.0f; }
    void request(const Pending& _sound);
    void start(const Pending& _sound);
    void startMusic(const std::string& _song, bool _loop);
    void preloadNext();

    ResourceManager* mResources = nullptr;
    std::function<float()> mCue;
    Ivec2 mListener{0, 0};
    REALM_TYPE mGround = REALM_FOREST;
    bool mRightFoot = false;

    std::vector<Pending> mPending;
    std::unordered_map<std::string, float> mLastPlayed;
    float mClock = 0.0f;

    std::string mSong;          // 鳴らしたい曲
    std::string mNextSong;      // 知らせのあとに続ける曲
    bool mSongStarted = false;

    std::vector<std::string> mToLoad;
    bool mListed = false;
};
