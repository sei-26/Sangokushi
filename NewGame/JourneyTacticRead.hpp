#pragma once
#include "JourneyEnemyPlan.hpp"
namespace frontline
{
    class StrategistJourney;
    enum class NpcTacticReadState { Unknown, Conditions, Disrupted, Active, InRange, Approaching, OutOfRange, Support, Cooling };
    struct NpcTacticRead
    {
        NpcTacticReadState state=NpcTacticReadState::Unknown;
        std::u32string summary,counter,detail;
        std::vector<int> targets,area;
    };
    // A public range estimate, never the NPC's private order or cooldown.
    NpcTacticRead ReadNpcTacticThreat(const StrategistJourney&,const JourneyEnemyPlan&);
    std::u32string NpcTacticReport(const Campaign&,const TacticEvent&);
    // Exact, dated receipts of observed casts; later messages cannot hide them.
    std::u32string ReadNpcTacticNotice(const StrategistJourney&);
}
