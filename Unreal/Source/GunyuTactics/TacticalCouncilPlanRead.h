#pragma once
#include "TacticalPreparationMap.h"
#include "JourneyAssignment.hpp"

// Read only the currently assigned duties. Advice markers are not orders.
namespace gunyucouncil
{
    inline const FPlanningDuty* Duty(const FPreparationMap& Map,int Officer)
    { return Map.Duties.FindByPredicate([Officer](const FPlanningDuty& D) { return D.Officer==Officer; }); }
    inline bool Assigned(const FPlanningDuty* D)
    { return D && D->Tile>=0 && D->Kind!=int(frontline::JourneyDuty::None); }
    inline FString Role(const FPreparationMap& Map,int Officer)
    {
        const auto* D=Duty(Map,Officer);
        if(!Assigned(D))return TEXT("自由指揮 ／ 君が動かす隊");
        if(D->Kind==int(frontline::JourneyDuty::Ambush))return TEXT("伏兵担当 ／ 林で合図を待つ");
        return TEXT("守備担当 ／ 指定地点へ向かう");
    }
    inline int FocusTile(const FPreparationMap& Map,int Officer)
    {
        if(Officer>=0)
        {
            const auto* D=Duty(Map,Officer);
            if(Assigned(D))return D->Tile;
            return Map.CouncilRoles.IsValidIndex(Officer) ? Map.CouncilRoles[Officer].Tile:-1;
        }
        for(const auto& D:Map.Duties)if(Assigned(&D))return D.Tile;
        return Map.CouncilRoles.IsEmpty() ? -1:Map.CouncilRoles[0].Tile;
    }
    inline FString FirstStep(const FPreparationMap& Map)
    {
        const auto* Liu=Duty(Map,0);const auto* Guan=Duty(Map,1);const auto* Zhang=Duty(Map,2);
        if(Assigned(Guan) && Guan->Kind==int(frontline::JourneyDuty::Ambush) && !Assigned(Liu) && !Assigned(Zhang))
            return TEXT("最初の一手：敵を伏兵へ誘い、関羽の戦法につなぐ。");
        if(Assigned(Liu) && Liu->Kind==int(frontline::JourneyDuty::Hold) && !Assigned(Guan) && !Assigned(Zhang))
            return TEXT("最初の一手：劉備の進路を空け、二人で追手を引き離す。");
        return TEXT("最初の一手：決めた担当を確認し、自由な隊を動かそう。");
    }
}
