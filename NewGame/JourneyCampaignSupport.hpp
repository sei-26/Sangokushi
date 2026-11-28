#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    int BianshuiReliefOfficer(const StrategistJourney&);
    bool HasBianshuiSupport(const StrategistJourney&);
    void PrepareBianshuiSupport(StrategistJourney&);
    int BianshuiSupportTarget(const StrategistJourney&,const Campaign& observed,bool& occupy);
    void UpdateBianshuiSupport(StrategistJourney&);
    void ApplyYangrenCounterResponse(const Campaign& observed,const TacticChain&,bool released,std::vector<JourneyEnemyPlan>&);
}
