#include "Meta/SaveManager.h"

#include <charconv>
#include <fstream>
#include <string>
#include <vector>

#include "GenerateDungeon/Partner.h"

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
constexpr int SAVE_VERSION = 3;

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

std::filesystem::path SaveManager::getDefaultSavePath()
{
    std::filesystem::path dir;
#ifdef _WIN32
    // 日本語などを含むフォルダーでも読めるように、ワイド文字で受け取る
    wchar_t buffer[MAX_PATH] = {};
    const DWORD len = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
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
    return dir / SAVE_FILE_NAME;
}

bool SaveManager::save(const Profile& _profile, const std::filesystem::path& _filePath)
{
    std::fstream file(_filePath, std::ios::out | std::ios::trunc);
    if (!file.is_open())
    {
        return false;
    }

    file << "version=" << SAVE_VERSION << "\n";
    file << "rank=" << static_cast<int>(_profile.getRank()) << "\n";
    file << "rank_points=" << _profile.getRankPoints() << "\n";
    file << "coins=" << _profile.getCoins() << "\n";
    file << "missions_cleared=" << _profile.getMissionsCleared() << "\n";
    file << "missions_failed=" << _profile.getMissionsFailed() << "\n";
    file << "player_level=" << _profile.getPlayerLevel() << "\n";
    file << "player_exp=" << _profile.getPlayerExp() << "\n";
    file << "player_ability=" << static_cast<int>(_profile.getPlayerAbility()) << "\n";
    for (int s = 0; s < SKILL_SLOT_COUNT; ++s)
    {
        file << "player_skill_" << s << "=" << static_cast<int>(_profile.getPlayerSkill(s)) << "\n";
    }

    for (int i = 0; i < static_cast<int>(ITEM_TYPE_NUMBER); ++i)
    {
        const auto type = static_cast<ITEM_TYPE>(i);
        file << "item_" << i << "=" << _profile.getStorageCount(type) << "\n";
    }

    for (int i = 0; i < static_cast<int>(UPGRADE_TYPE_NUMBER); ++i)
    {
        file << "upgrade_" << i << "=" << _profile.getUpgradeLevel(static_cast<UPGRADE_TYPE>(i)) << "\n";
    }
    for (int i = 0; i < MAX_MISSION_KINDS; ++i)
    {
        const int count = _profile.getMissionClearCount(static_cast<size_t>(i));
        if (count > 0)
        {
            file << "cleared_" << i << "=" << count << "\n";
        }
    }
    for (int i = 0; i < static_cast<int>(ENEMY_TYPE_NUMBER); ++i)
    {
        const int count = _profile.getEnemyDefeatCount(static_cast<ENEMY_TYPE>(i));
        if (count > 0)
        {
            file << "defeated_" << i << "=" << count << "\n";
        }
    }
    file << "best_depth=" << _profile.getBestDepth() << "\n";

    const auto& roster = _profile.getRoster();
    file << "roster_count=" << roster.size() << "\n";
    for (size_t i = 0; i < roster.size(); ++i)
    {
        const RosterMember& member = roster[i];
        file << "roster_" << i << "_species=" << static_cast<int>(member.species) << "\n";
        file << "roster_" << i << "_level=" << member.level << "\n";
        file << "roster_" << i << "_exp=" << member.exp << "\n";
        file << "roster_" << i << "_ability=" << static_cast<int>(member.ability) << "\n";
        file << "roster_" << i << "_skill1=" << static_cast<int>(member.skill1) << "\n";
        file << "roster_" << i << "_skill2=" << static_cast<int>(member.skill2) << "\n";
        file << "roster_" << i << "_name=" << member.name << "\n";
    }

    const auto& activeIndices = _profile.getActivePartnerIndices();
    file << "party_count=" << activeIndices.size() << "\n";
    for (size_t j = 0; j < activeIndices.size(); ++j)
    {
        file << "party_" << j << "=" << activeIndices[j] << "\n";
    }

    file.flush();
    return file.good();
}

bool SaveManager::load(Profile& _profile, const std::filesystem::path& _filePath)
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
    int version = SAVE_VERSION;
    bool sawRoster = false;
    bool sawParty = false;
    std::vector<RosterMember> loadedRoster;
    std::vector<int> loadedParty;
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

        // 文字列値キー（roster_<i>_name）
        if (key.rfind("roster_", 0) == 0 && key.size() > 12 &&
            key.compare(key.size() - 5, 5, "_name") == 0)
        {
            const std::string idxStr = key.substr(7, key.size() - 12);
            int idx = -1;
            if (!sawRoster || !parseStrictInt(idxStr, idx) ||
                idx < 0 || idx >= static_cast<int>(loadedRoster.size()) || valStr.empty())
            {
                _profile.reset();
                return false;
            }
            // 旧版（version 2 以前）の仲間は、種族の新しい名前で迎えなおす
            loadedRoster[idx].name = (version < 3)
                ? Partner::GetSpeciesInfo(loadedRoster[idx].species).name
                : valStr;
            validKeys++;
            continue;
        }

        int val = 0;
        if (!parseStrictInt(valStr, val))
        {
            _profile.reset();
            return false;
        }

        if (key == "version")
        {
            if (val < 1 || val > SAVE_VERSION)
            {
                _profile.reset();
                return false;
            }
            sawVersion = true;
            version = val;
            validKeys++;
        }
        else if (key == "rank")
        {
            if (val < 0 || val >= static_cast<int>(RANK_COUNT))
            {
                _profile.reset();
                return false;
            }
            temp.setRank(static_cast<KEEPER_RANK>(val));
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
        else if (key == "player_ability")
        {
            if (val < 0 || val >= static_cast<int>(ABILITY_TYPE_NUMBER))
            {
                _profile.reset();
                return false;
            }
            temp.setPlayerAbility(static_cast<ABILITY_TYPE>(val));
            validKeys++;
        }
        else if (key.rfind("player_skill_", 0) == 0)
        {
            int slot = -1;
            if (!parseStrictInt(key.substr(13), slot) ||
                slot < 0 || slot >= SKILL_SLOT_COUNT ||
                val < 0 || val >= static_cast<int>(SKILL_ID_NUMBER))
            {
                _profile.reset();
                return false;
            }
            temp.setPlayerSkill(slot, static_cast<SKILL_ID>(val));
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
        else if (key.rfind("upgrade_", 0) == 0 || key.rfind("cleared_", 0) == 0 || key.rfind("defeated_", 0) == 0)
        {
            const size_t underscore = key.find('_');
            const std::string kind = key.substr(0, underscore);
            const int limit = (kind == "upgrade") ? static_cast<int>(UPGRADE_TYPE_NUMBER)
                : (kind == "cleared") ? MAX_MISSION_KINDS
                : static_cast<int>(ENEMY_TYPE_NUMBER);
            int idx = -1;
            if (!parseStrictInt(key.substr(underscore + 1), idx) || idx < 0 || idx >= limit || val < 0)
            {
                _profile.reset();
                return false;
            }
            if (kind == "upgrade")
            {
                temp.setUpgradeLevel(static_cast<UPGRADE_TYPE>(idx), val);
            }
            else if (kind == "cleared")
            {
                temp.setMissionClearCount(static_cast<size_t>(idx), val);
            }
            else
            {
                temp.setEnemyDefeatCount(static_cast<ENEMY_TYPE>(idx), val);
            }
            validKeys++;
        }
        else if (key == "best_depth")
        {
            if (val < 0)
            {
                _profile.reset();
                return false;
            }
            temp.setBestDepth(val);
            validKeys++;
        }
        else if (key == "roster_count")
        {
            if (val < 0 || val > MAX_ROSTER_SIZE)
            {
                _profile.reset();
                return false;
            }
            sawRoster = true;
            loadedRoster.assign(static_cast<size_t>(val), RosterMember{});
            validKeys++;
        }
        else if (key.rfind("roster_", 0) == 0)
        {
            const size_t secondUnderscore = key.find('_', 7);
            if (!sawRoster || secondUnderscore == std::string::npos)
            {
                _profile.reset();
                return false;
            }
            int idx = -1;
            const std::string idxStr = key.substr(7, secondUnderscore - 7);
            const std::string field = key.substr(secondUnderscore + 1);
            if (!parseStrictInt(idxStr, idx) || idx < 0 || idx >= static_cast<int>(loadedRoster.size()))
            {
                _profile.reset();
                return false;
            }

            RosterMember& member = loadedRoster[idx];
            if (field == "species")
            {
                if (val < 0 || val >= static_cast<int>(PARTNER_SPECIES_COUNT))
                {
                    _profile.reset();
                    return false;
                }
                const auto species = static_cast<PARTNER_SPECIES>(val);
                member.species = species;
                member.name = Partner::GetSpeciesInfo(species).name;
            }
            else if (field == "level")
            {
                if (val < 1)
                {
                    _profile.reset();
                    return false;
                }
                member.level = val;
            }
            else if (field == "exp")
            {
                if (val < 0)
                {
                    _profile.reset();
                    return false;
                }
                member.exp = val;
            }
            else if (field == "ability")
            {
                if (val < 0 || val >= static_cast<int>(ABILITY_TYPE_NUMBER))
                {
                    _profile.reset();
                    return false;
                }
                member.ability = static_cast<ABILITY_TYPE>(val);
            }
            else if (field == "skill1")
            {
                if (val < 0 || val >= static_cast<int>(SKILL_ID_NUMBER))
                {
                    _profile.reset();
                    return false;
                }
                member.skill1 = static_cast<SKILL_ID>(val);
            }
            else if (field == "skill2")
            {
                if (val < 0 || val >= static_cast<int>(SKILL_ID_NUMBER))
                {
                    _profile.reset();
                    return false;
                }
                member.skill2 = static_cast<SKILL_ID>(val);
            }
            else
            {
                _profile.reset();
                return false;
            }
            validKeys++;
        }
        else if (key == "party_count")
        {
            if (val < 0 || val > MAX_PARTY_PARTNERS)
            {
                _profile.reset();
                return false;
            }
            sawParty = true;
            loadedParty.assign(static_cast<size_t>(val), -1);
            validKeys++;
        }
        else if (key.rfind("party_", 0) == 0)
        {
            int slot = -1;
            if (!sawParty || !parseStrictInt(key.substr(6), slot) ||
                slot < 0 || slot >= static_cast<int>(loadedParty.size()))
            {
                _profile.reset();
                return false;
            }
            loadedParty[slot] = val;
            validKeys++;
        }
    }

    if (validKeys == 0 || !sawVersion)
    {
        _profile.reset();
        return false;
    }

    if (sawRoster)
    {
        temp.clearRoster();
        for (const auto& member : loadedRoster)
        {
            temp.addRosterMember(member);
        }
        if (sawParty)
        {
            for (int idx : loadedParty)
            {
                if (idx < 0 || idx >= static_cast<int>(loadedRoster.size()))
                {
                    _profile.reset();
                    return false;
                }
            }
            temp.setActivePartnerIndices(loadedParty);
        }
    }

    // ポイントに対してランクが低ければ整合させる
    const KEEPER_RANK computed = Profile::computeRankForPoints(temp.getRankPoints());
    if (computed > temp.getRank())
    {
        temp.setRank(computed);
    }

    _profile = temp;
    return true;
}
