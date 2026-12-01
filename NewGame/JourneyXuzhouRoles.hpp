#pragma once
#include <array>
#include <string>
#include <vector>
#include "JourneyEpisode.hpp"
namespace frontline
{
    class StrategistJourney;
    struct JourneyXuzhouRoles
    {
        bool tracked=false;
        std::array<int,2> crossedBy{-1,-1},crossedOn{};
        int flagBy=-1;
        bool operator==(const JourneyXuzhouRoles& other) const
        {return tracked==other.tracked && crossedBy==other.crossedBy && crossedOn==other.crossedOn && flagBy==other.flagBy;}
    };
    void RecordXuzhouCrossing(StrategistJourney&,int officer,int from,int to);
    void SettleXuzhouRoles(StrategistJourney&,bool won);
    std::array<int,3> XuzhouRoleTrust(const JourneyXuzhouRoles&,bool won);
    std::u32string XuzhouRoleSummary(const JourneyXuzhouRoles&);
    std::vector<JourneyEpisodeLine> XuzhouRoleVoices(const StrategistJourney&);
}
