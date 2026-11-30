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
        SDL_Log("ResourceManager: Click sound unavailable; continuing without click SE");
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
    mMissingMusics.clear();
    mCurrentMusic = nullptr;
    mCurrentMusicName.clear();

    for (auto& pair : mSounds)
    {
        if (pair.second)
        {
            Mix_FreeChunk(pair.second);
        }
    }
    mSounds.clear();
    mMissingSounds.clear();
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

    if (mMissingSounds.find(filename) != mMissingSounds.end())
    {
        return nullptr;
    }

    std::string fullPath = resource_path(filename.c_str());
    Mix_Chunk* chunk = Mix_LoadWAV(fullPath.c_str());
    if (chunk)
    {
        mSounds[filename] = chunk;
    }
    else
    {
        mMissingSounds.insert(filename);
        SDL_Log("ResourceManager: Missing or unreadable sound '%s': %s", filename.c_str(), Mix_GetError());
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

    if (mMissingMusics.find(filename) != mMissingMusics.end())
    {
        return nullptr;
    }

    std::string fullPath = resource_path(filename.c_str());
    Mix_Music* music = Mix_LoadMUS(fullPath.c_str());
    if (music)
    {
        mMusics[filename] = music;
    }
    else
    {
        mMissingMusics.insert(filename);
        SDL_Log("ResourceManager: Missing or unreadable music '%s': %s", filename.c_str(), Mix_GetError());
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

void ResourceManager::PlaySound(const std::string& filename, int volume)
{
    Mix_Chunk* chunk = GetSound(filename);
    if (!chunk)
    {
        return;
    }

    int channel = Mix_PlayChannel(-1, chunk, 0);
    if (channel >= 0)
    {
        int clamped = (volume < 0) ? 0 : (volume > MIX_MAX_VOLUME ? MIX_MAX_VOLUME : volume);
        Mix_Volume(channel, clamped);
    }
}

void ResourceManager::PlayMusic(const std::string& filename, int loops)
{
    if (mCurrentMusicName == filename && Mix_PlayingMusic())
    {
        return;
    }

    Mix_Music* music = GetMusic(filename);
    if (music)
    {
        mCurrentMusic = music;
        mCurrentMusicName = filename;
        Mix_PlayMusic(music, loops);
    }
}

void ResourceManager::StopMusic()
{
    Mix_HaltMusic();
    mCurrentMusic = nullptr;
    mCurrentMusicName.clear();
}
