#pragma once
#include "TacticalBattleResponse.h"
namespace frontline { class StrategistJourney; }

namespace gunyufinish
{
    enum class EResult { None, Hit, Opening, Disorder, Displaced, Defeated };
    struct FResult
    {
        EResult Kind=EResult::None;
        int Loss=0;
        FString Caption() const;
    };
    // Use settled, public snapshots only. Never sum forecasts or overkill.
    FResult Read(const TArray<FBattleBeat>& Beats);
    bool OpeningVictory(const frontline::StrategistJourney& Journey);
    gunyuresponse::FRead Exchange(const TArray<FBattleBeat>& Beats,const FResult& Result);
    bool SmokeTest(const TArray<FBattleBeat>& Beats);
}
