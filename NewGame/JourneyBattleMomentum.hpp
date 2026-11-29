#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    inline constexpr int MomentumMoraleLoss=12;
    inline constexpr int MomentumSources=(1<<3)|(1<<8)|(1<<9);
    void PrepareBattleMomentum(StrategistJourney&);
    void RecordBattleMomentum(StrategistJourney&,ChainResult&);
    void RecordBattleMomentumAttack(StrategistJourney&,int actor,int target);
    int PreviewBattleMomentum(const StrategistJourney&,const std::vector<ChainOrder>&);
}
