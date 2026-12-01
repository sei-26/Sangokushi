#pragma once

#include "CoreMinimal.h"
#include "JourneyXuzhouOpportunity.hpp"

namespace frontline { class StrategistJourney; }

namespace gunyudecision
{
    enum class EKind { None, EscortBlocked, PortOpening, BeaconLost, GuangzongSplit, SunJianBlocked, DepotIntercept,
        GrandOpening,GrandRelief,GrandRally,GrandCounter,CoalitionReturned,GuangzongFlank,MainForceWorn,XuzhouNorthOpening,XuzhouSouthOpening };

    struct FMoment
    {
        EKind Kind=EKind::None;
        int Tile=-1;
        const TCHAR* Message=TEXT("");
    };

    struct FSnapshot
    {
        FMoment Moment;
        int HoldCount=0, LostBeacon=-1;
        bool bBattle=false;
        int VisibleFlankTile=-1;
        bool bFlankThreat=false;
        int MainForce=-1,MainTile=-1;
        frontline::XuzhouOpportunity Xuzhou;
    };

    bool CanSeePortOpening(const frontline::StrategistJourney&);
    FSnapshot Capture(const frontline::StrategistJourney&);
    FMoment Compare(const FSnapshot& Before,const FSnapshot& After);
}
