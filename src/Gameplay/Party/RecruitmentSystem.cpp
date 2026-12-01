#include "Gameplay/Party/RecruitmentSystem.h"

#include <random>

#include "Core/GameEvents.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Partner.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

bool RecruitmentSystem::ShouldOfferToJoin(int _roll100, size_t _currentRosterCount, size_t _pendingCount)
{
    if (_currentRosterCount + _pendingCount >= static_cast<size_t>(MAX_ROSTER_SIZE))
    {
        return false;
    }
    const int normalized = ((_roll100 % 100) + 100) % 100;
    return normalized < RECRUIT_CHANCE_PERCENT;
}

RosterMember RecruitmentSystem::BuildRosterMember(PARTNER_SPECIES _species, const std::string& _customName)
{
    const PartnerSpeciesInfo info = Partner::GetSpeciesInfo(_species);
    RosterMember member;
    member.species = info.species;
    member.name = _customName.empty() ? info.name : _customName;
    member.level = 1;
    member.exp = 0;
    member.ability = info.ability;
    member.skill1 = info.skill1;
    member.skill2 = info.skill2;
    return member;
}

bool RecruitmentSystem::TryQueueRecruitOnRescue(
    const std::string& _rescuedName,
    size_t _currentRosterCount,
    std::vector<PARTNER_SPECIES>& _pendingRecruits,
    EventBus* _eventBus)
{
    const int roll = random_num(random_engine) % 100;
    if (!ShouldOfferToJoin(roll, _currentRosterCount, _pendingRecruits.size()))
    {
        return false;
    }

    const PARTNER_SPECIES species = Partner::SpeciesFromName(_rescuedName);
    _pendingRecruits.push_back(species);

    if (_eventBus)
    {
        _eventBus->Publish(LogMessageEvent{
            _rescuedName + "「ありがとう！ よかったら ぼくも 救助隊に いれてよ！」"
        });
        _eventBus->Publish(PartnerRecruitedEvent{species, _rescuedName});
    }
    return true;
}
