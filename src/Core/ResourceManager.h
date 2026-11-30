#pragma once

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <memory>
#include <SDL.h>
#include <SDL_ttf.h>
#include <SDL_mixer.h>

class ResourceManager
{
public:
    ResourceManager();
    ~ResourceManager();

    // コピー禁止
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;

    bool Init();
    void Shutdown();

    TTF_Font* GetFont(const std::string& filename, int ptsize = 30);
    Mix_Chunk* GetSound(const std::string& filename);
    Mix_Music* GetMusic(const std::string& filename);

    TTF_Font* GetNormalFont() const { return mFontNormal; }
    TTF_Font* GetBoldFont() const { return mFontBold; }
    Mix_Chunk* GetClickSound() const { return mClickSound; }

    void PlayClickSound();
    void PlaySound(const std::string& filename, int volume = MIX_MAX_VOLUME);
    void PlayMusic(const std::string& filename, int loops = -1);
    void StopMusic();

private:
    TTF_Font* mFontNormal = nullptr;
    TTF_Font* mFontBold = nullptr;
    Mix_Chunk* mClickSound = nullptr;
    Mix_Music* mCurrentMusic = nullptr;
    std::string mCurrentMusicName;

    std::unordered_map<std::string, TTF_Font*> mFonts;
    std::unordered_map<std::string, Mix_Chunk*> mSounds;
    std::unordered_map<std::string, Mix_Music*> mMusics;
    std::unordered_set<std::string> mMissingSounds;
    std::unordered_set<std::string> mMissingMusics;
};
