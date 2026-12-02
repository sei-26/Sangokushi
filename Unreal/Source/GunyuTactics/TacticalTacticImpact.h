#pragma once
#include "TacticalBattleResponse.h"
namespace frontline { class StrategistJourney; }
namespace gunyutacticimpact
{
    // Copy only the public, pre-command read into the visual snapshot.
    void Capture(const frontline::StrategistJourney&,TArray<FVisualUnit>&);
    gunyuresponse::FRead Read(const FBattleBeat&,const TArray<FVisualUnit>& Visible);
    gunyuresponse::FRead Settled(const TArray<FBattleBeat>&);
    bool SmokeTest();
}
