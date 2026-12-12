#pragma once
#include "TacticalPresentation.h"

namespace gunyumarch
{
    inline constexpr int FirstMarker=7;
    inline constexpr int MaxMarkers=4;

    inline const FOfficerPresentation::FMarch* Selected(const FTacticalPresentation& H)
    {
        if(!H.bBattle || !H.bRealtime || !H.Officers.IsValidIndex(H.Selected) || H.MarchPoints.IsEmpty()) return nullptr;
        const auto& M=H.Officers[H.Selected].March;
        return M.Destination==H.MarchPoints.Last().Tile ? &M:nullptr;
    }
    inline FString Endpoint(const FTacticalPresentation& H)
    {
        const auto* M=Selected(H);
        if(!M) return {};
        if(!M->bComplete) return M->Steps>0 ? TEXT("途中で経路が途切れる"):TEXT("進路なし");
        return FString::Printf(TEXT("あと%dマス → %s"),M->Steps,*M->Arrival);
    }
    inline FVector2D MarkerSize(const FTacticalPresentation& H,int Index)
    {
        return Index==H.MarchPoints.Num()-1 ? FVector2D(202,30):FVector2D(36,28);
    }
}
