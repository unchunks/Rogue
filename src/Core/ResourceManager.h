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

private:
    TTF_Font* mFontNormal = nullptr;
    TTF_Font* mFontBold = nullptr;

    std::unordered_map<std::string, TTF_Font*> mFonts;
    std::unordered_map<std::string, Mix_Chunk*> mSounds;
    std::unordered_map<std::string, Mix_Music*> mMusics;
    std::unordered_set<std::string> mMissingSounds;
    std::unordered_set<std::string> mMissingMusics;
};
