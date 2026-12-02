#pragma once
#include <vector>
namespace frontline
{
    class StrategistJourney;
    struct NpcTacticAim {int army=-1,previous=-1,target=-1;};
    // All non-player-controlled commanders use their own side's current contacts.
    std::vector<int> PlanJourneyNpcTactics(const StrategistJourney&);
    std::vector<NpcTacticAim> QueueJourneyNpcTactics(StrategistJourney&);
    void RestoreJourneyNpcTacticAims(StrategistJourney&,const std::vector<NpcTacticAim>&);
}
