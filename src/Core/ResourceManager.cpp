#include "ResourceManager.h"
#include "../Functions/Util.h"

ResourceManager::ResourceManager()
{
}

ResourceManager::~ResourceManager()
{
    Shutdown();
}

bool ResourceManager::Init()
{
    mFontNormal = GetFont("JF-Dot-K14.ttf", 30);
    if (!mFontNormal)
    {
        SDL_Log("ResourceManager: Failed to load normal font");
        return false;
    }

    mFontBold = GetFont("JF-Dot-K14B.ttf", 30);
    if (!mFontBold)
    {
        SDL_Log("ResourceManager: Failed to load bold font");
        return false;
    }

    mClickSound = GetSound("click.mp3");
    if (!mClickSound)
    {
        SDL_Log("ResourceManager: Failed to load click sound");
        return false;
    }

    return true;
}

void ResourceManager::Shutdown()
{
    StopMusic();

    for (auto& pair : mMusics)
    {
        if (pair.second)
        {
            Mix_FreeMusic(pair.second);
        }
    }
    mMusics.clear();
    mCurrentMusic = nullptr;

    for (auto& pair : mSounds)
    {
        if (pair.second)
        {
            Mix_FreeChunk(pair.second);
        }
    }
    mSounds.clear();
    mClickSound = nullptr;

    for (auto& pair : mFonts)
    {
        if (pair.second)
        {
            TTF_CloseFont(pair.second);
        }
    }
    mFonts.clear();
    mFontNormal = nullptr;
    mFontBold = nullptr;
}

TTF_Font* ResourceManager::GetFont(const std::string& filename, int ptsize)
{
    std::string key = filename + "_" + std::to_string(ptsize);
    auto it = mFonts.find(key);
    if (it != mFonts.end())
    {
        return it->second;
    }

    std::string fullPath = resource_path(filename.c_str());
    TTF_Font* font = TTF_OpenFont(fullPath.c_str(), ptsize);
    if (font)
    {
        mFonts[key] = font;
    }
    return font;
}

Mix_Chunk* ResourceManager::GetSound(const std::string& filename)
{
    auto it = mSounds.find(filename);
    if (it != mSounds.end())
    {
        return it->second;
    }

    std::string fullPath = resource_path(filename.c_str());
    Mix_Chunk* chunk = Mix_LoadWAV(fullPath.c_str());
    if (chunk)
    {
        mSounds[filename] = chunk;
    }
    return chunk;
}

Mix_Music* ResourceManager::GetMusic(const std::string& filename)
{
    auto it = mMusics.find(filename);
    if (it != mMusics.end())
    {
        return it->second;
    }

    std::string fullPath = resource_path(filename.c_str());
    Mix_Music* music = Mix_LoadMUS(fullPath.c_str());
    if (music)
    {
        mMusics[filename] = music;
    }
    return music;
}

void ResourceManager::PlayClickSound()
{
    if (mClickSound)
    {
        Mix_PlayChannel(-1, mClickSound, 0);
    }
}

void ResourceManager::PlayMusic(const std::string& filename, int loops)
{
    Mix_Music* music = GetMusic(filename);
    if (music)
    {
        mCurrentMusic = music;
        Mix_PlayMusic(music, loops);
    }
}

void ResourceManager::StopMusic()
{
    Mix_HaltMusic();
}
