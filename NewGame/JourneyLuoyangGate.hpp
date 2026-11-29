#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    inline constexpr int LuoyangEntry=12+4*Width;
    bool HasLuoyangColumn(const StrategistJourney&);
    void PrepareLuoyangColumn(StrategistJourney&);
    void AdvanceLuoyangColumn(StrategistJourney&);
    int CheckLuoyangColumn(StrategistJourney&);
}
