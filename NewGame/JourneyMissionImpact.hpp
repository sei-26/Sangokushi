#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    struct JourneyMissionImpact { std::u32string summary,next; };
    JourneyMissionImpact ReadJourneyMissionImpact(const StrategistJourney&,const std::vector<ChainOrder>&);
}
