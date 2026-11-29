#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    inline constexpr int MomentumMoraleLoss=12;
    inline constexpr int MomentumSources=(1<<3)|(1<<8)|(1<<9);
    struct BattleMomentumForecast
    {
        int sources=0,affected=0,moraleLoss=0,newPressure=0;
    };
    // Reads only current contacts and their predicted changes; no hidden units.
    BattleMomentumForecast ReadBattleMomentumForecast(const StrategistJourney&,const ChainResult&);
    int ReadBattleMomentumNeighbours(const StrategistJourney&,int source);
    void PrepareBattleMomentum(StrategistJourney&);
    void RecordBattleMomentum(StrategistJourney&,ChainResult&);
    void RecordBattleMomentumAttack(StrategistJourney&,int actor,int target);
    int PreviewBattleMomentum(const StrategistJourney&,const std::vector<ChainOrder>&);
}
