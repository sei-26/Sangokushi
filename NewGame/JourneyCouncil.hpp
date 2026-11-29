#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    using CouncilAim=JourneyBattleReview::CouncilAim;
    bool CanChooseCouncil(const StrategistJourney&,CouncilAim);
    bool ChooseCouncil(StrategistJourney&,CouncilAim);
    void ApplyCouncilDeployment(StrategistJourney&);
    void RecordCampaignDecision(StrategistJourney&,bool won);
    bool HasReturningPursuers(const StrategistJourney&);
    std::u32string CouncilMemory(const StrategistJourney&,int officer);
}
