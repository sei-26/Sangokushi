#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    struct JourneyReserveWork { int officer=-1,priority=0;std::u32string text; };
    std::vector<JourneyReserveWork> ReadReserveWork(const StrategistJourney&,const std::vector<ChainOrder>& prefix);
}
