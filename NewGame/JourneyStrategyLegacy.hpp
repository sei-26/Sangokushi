#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    std::array<int,3> StrategyTrustDelta(const JourneyBattleReview&,bool won);
    bool EarnedGuangzongDispatch(const StrategistJourney&);
    bool HasGuangzongDispatch(const StrategistJourney&);
    std::u32string StrategyLegacyMemory(const StrategistJourney&,int officer);
    std::u32string StrategyLegacyOutcome(const JourneyBattleReview&,bool won);
}
