#pragma once
#include "CoreMinimal.h"

namespace gunyuopening
{
    // A presentation-only vignette. Seeking derives everything from time; no orders
    // or rewards are sent to the live campaign, even when replayed in a battle.
    constexpr float RescueStart=21.6f,RescueEnd=44.f;
    enum class ERescueBeat : uint8 { Threat,Decision,Signal,Flank,OpenRoad,Withdrawal,Reunited };
    struct FRescueRead
    {
        bool bActive=false,bRoadOpen=false,bReunited=false;
        ERescueBeat Beat=ERescueBeat::Threat;
        float Time=0,ReadPath=0,Signal=0,Flank=0,EnemyTurn=0,Withdrawal=0,Portrait=0;
        FString Heading,Speaker,Line;
    };
    FRescueRead ReadRescue(float FilmTime);
    FVector2f FlankPosition(float Progress);
    FVector2f WithdrawalPosition(float Progress);
}
