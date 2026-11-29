#pragma once
#include "StrategistJourney.hpp"
#include <memory>
namespace frontline
{
    struct JourneyChoiceTradeoff
    {
        bool valid=false;
        std::array<int,3> moraleCost{},moraleAfter{};
        int participants=0,readyReserves=0;
        std::array<std::u32string,3> reserveReason;
    };
    // A private hypothetical world, containing current contacts only. Does not
    // observe from hypothetical positions or advance the actual journey.
    std::unique_ptr<StrategistJourney> ForecastJourneyChoice(const StrategistJourney&,const std::vector<ChainOrder>&);
    JourneyChoiceTradeoff ReadJourneyChoiceTradeoff(const StrategistJourney&,const std::vector<ChainOrder>&);
}
