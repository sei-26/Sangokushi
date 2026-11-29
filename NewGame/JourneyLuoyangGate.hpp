#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    inline constexpr int LuoyangEntry=12+4*Width;
    bool HasLuoyangColumn(const StrategistJourney&);
    void PrepareLuoyangColumn(StrategistJourney&);
    void AdvanceLuoyangColumn(StrategistJourney&);
    int CheckLuoyangColumn(StrategistJourney&);
    struct LuoyangEntryRead { std::vector<int> route;bool safe=false; };
    LuoyangEntryRead ReadLuoyangEntry(const StrategistJourney&);
    enum class ColumnStop { Unavailable, Gate, Flag, FlagThreat, Disorder, Contact, Ally, NoPath, Arrived, Ready };
    struct ColumnRead { ColumnStop reason=ColumnStop::Unavailable;int tile=-1,blocker=-1;bool safe=false; };
    ColumnRead ReadLuoyangColumn(const StrategistJourney&);
    std::u32string LuoyangColumnReason(const StrategistJourney&);
    bool CanGuideColumn(const StrategistJourney&,int officer);
    bool GuideColumn(StrategistJourney&,int officer);
}
