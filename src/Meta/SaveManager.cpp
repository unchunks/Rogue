#include "Meta/SaveManager.h"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

namespace
{
std::string trim(const std::string& _str)
{
    const size_t first = _str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
    {
        return "";
    }
    const size_t last = _str.find_last_not_of(" \t\r\n");
    return _str.substr(first, last - first + 1);
}

bool parseStrictInt(const std::string& _text, int& _outValue)
{
    if (_text.empty())
    {
        return false;
    }
    int value = 0;
    const char* begin = _text.data();
    const char* end = _text.data() + _text.size();
    const auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} || ptr != end)
    {
        return false;
    }
    _outValue = value;
    return true;
}
} // namespace

std::string SaveManager::getDefaultSavePath()
{
    std::filesystem::path dir;
#ifdef _WIN32
    char buffer[MAX_PATH] = {};
    const DWORD len = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (len > 0 && len < MAX_PATH)
    {
        dir = std::filesystem::path(buffer).parent_path();
    }
#elif defined(__linux__)
    char buffer[4096] = {};
    const ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (len > 0)
    {
        buffer[len] = '\0';
        dir = std::filesystem::path(buffer).parent_path();
    }
#endif
    if (dir.empty())
    {
        return SAVE_FILE_NAME;
    }
    return (dir / SAVE_FILE_NAME).string();
}

bool SaveManager::save(const Profile& _profile, const std::string& _filePath)
{
    std::fstream file(_filePath, std::ios::out | std::ios::trunc);
    if (!file.is_open())
    {
        return false;
    }

    file << "version=1\n";
    file << "rank=" << static_cast<int>(_profile.getRank()) << "\n";
    file << "rank_points=" << _profile.getRankPoints() << "\n";
    file << "coins=" << _profile.getCoins() << "\n";
    file << "missions_cleared=" << _profile.getMissionsCleared() << "\n";
    file << "missions_failed=" << _profile.getMissionsFailed() << "\n";
    file << "player_level=" << _profile.getPlayerLevel() << "\n";
    file << "player_exp=" << _profile.getPlayerExp() << "\n";

    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        const auto type = static_cast<ITEM_TYPE>(i);
        file << "item_" << i << "=" << _profile.getStorageCount(type) << "\n";
    }

    file.flush();
    return file.good();
}

bool SaveManager::load(Profile& _profile, const std::string& _filePath)
{
    std::fstream file(_filePath, std::ios::in);
    if (!file.is_open())
    {
        _profile.reset();
        return false;
    }

    Profile temp;
    temp.reset();

    int validKeys = 0;
    bool sawVersion = false;
    std::string line;

    while (std::getline(file, line))
    {
        const std::string trimmed = trim(line);
        if (trimmed.empty() || trimmed[0] == '#')
        {
            continue;
        }

        const size_t eqPos = trimmed.find('=');
        if (eqPos == std::string::npos || eqPos == 0)
        {
            _profile.reset();
            return false;
        }

        const std::string key = trim(trimmed.substr(0, eqPos));
        const std::string valStr = trim(trimmed.substr(eqPos + 1));

        int val = 0;
        if (!parseStrictInt(valStr, val))
        {
            _profile.reset();
            return false;
        }

        if (key == "version")
        {
            if (val != 1)
            {
                _profile.reset();
                return false;
            }
            sawVersion = true;
            validKeys++;
        }
        else if (key == "rank")
        {
            if (val < 0 || val >= static_cast<int>(RANK_COUNT))
            {
                _profile.reset();
                return false;
            }
            temp.setRank(static_cast<RESCUE_RANK>(val));
            validKeys++;
        }
        else if (key == "rank_points")
        {
            if (val < 0)
            {
                _profile.reset();
                return false;
            }
            temp.setRankPoints(val);
            validKeys++;
        }
        else if (key == "coins")
        {
            if (val < 0)
            {
                _profile.reset();
                return false;
            }
            temp.setCoins(val);
            validKeys++;
        }
        else if (key == "missions_cleared")
        {
            if (val < 0)
            {
                _profile.reset();
                return false;
            }
            temp.setMissionsCleared(val);
            validKeys++;
        }
        else if (key == "missions_failed")
        {
            if (val < 0)
            {
                _profile.reset();
                return false;
            }
            temp.setMissionsFailed(val);
            validKeys++;
        }
        else if (key == "player_level")
        {
            if (val < 1)
            {
                _profile.reset();
                return false;
            }
            temp.setPlayerLevel(val);
            validKeys++;
        }
        else if (key == "player_exp")
        {
            if (val < 0)
            {
                _profile.reset();
                return false;
            }
            temp.setPlayerExp(val);
            validKeys++;
        }
        else if (key.rfind("item_", 0) == 0)
        {
            int itemIdx = -1;
            if (!parseStrictInt(key.substr(5), itemIdx) || itemIdx < 0 || itemIdx >= static_cast<int>(ITEM_TYPE_NUMBER) || val < 0)
            {
                _profile.reset();
                return false;
            }
            temp.setStorageCount(static_cast<ITEM_TYPE>(itemIdx), val);
            validKeys++;
        }
    }

    if (validKeys == 0 || !sawVersion)
    {
        _profile.reset();
        return false;
    }

    // ポイントに対してランクが低ければ整合させる
    const RESCUE_RANK computed = Profile::computeRankForPoints(temp.getRankPoints());
    if (computed > temp.getRank())
    {
        temp.setRank(computed);
    }

    _profile = temp;
    return true;
}
