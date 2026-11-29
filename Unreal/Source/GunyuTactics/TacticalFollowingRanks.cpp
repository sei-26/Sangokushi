#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalInfantry.h"
#include "TacticalWeaponMotion.h"
#include "JourneyLuoyangGate.hpp"
void ATacticalField::BuildFollowingRanks(gunyuinfantry::FBatches& Body) const
{
    using namespace frontline;const auto& J=State->Journey;
    if(HasLuoyangColumn(J))
    {
        float Open=J.world.tiles[J.goal].owner==0 ? 1.f:0.f;
        if(const auto* Beat=CurrentBeat())
            Open=Beat->MissionBefore.Grand.Opened>0 ? 1.f:Beat->MissionAfter.Grand.Opened>0 ? FMath::SmoothStep(.55f,.95f,BeatProgress()):0.f;
        const FVector Gate=SurfaceLocation(J.goal)+FVector(0,0,122);
        for(int Side:{-1,1})
        {
            const FRotator Frame(0,90,0),Leaf(0,90+Side*Open*85,0);
            const FVector Hinge=Gate+Frame.RotateVector(FVector(0,Side*87,0));
            Body.Poles.Add(FTransform(Leaf,Hinge+Leaf.RotateVector(FVector(0,-Side*43,0)),FVector(.13,.86,2.18)));
        }
    }
    // These are representatives of the existing, publicly visible allied main
    // force, not additional armies, blockers or hidden enemy information.
    if((!J.HasGrandBattle() && !HasLuoyangColumn(J)) || !State->Units.IsValidIndex(5) || State->Units[5].Id!=5 || State->Units[5].Troops<=0) return;
    const bool West=J.HasGrandStrategy() || J.HasCoalitionBattle();
    const auto& Unit=State->Units[5];const auto* Beat=CurrentBeat();
    const auto Motion=gunyumotion::Read(Unit,State->Units,Beat,BeatProgress());
    const bool Moving=Beat && Beat->Before.IsValidIndex(5) && Beat->After.IsValidIndex(5) &&
        FVector::DistSquared2D(Beat->Before[5].Position,Beat->After[5].Position)>1;
    const FQuat Facing=Moving ? Motion.Facing.Rotation().Quaternion():FRotator(0,West ? 0:-90,0).Quaternion();
    for(int Block=0;Block<3;++Block) for(int Row=0;Row<3;++Row) for(int Col=0;Col<8;++Col)
    {
        FVector P=TileLocation(West ? Campaign::At(1,3+Block*3):Campaign::At(2,5+Block*3));
        P+=FVector(-45-Row*24,Col*19-65,0);
        if(Moving) P+=Motion.Facing*FMath::SmoothStep(.15f,.85f,BeatProgress())*75;
        P+=FVector(FMath::Sin(Col*2.1f+Row)*Motion.Disorder*16,FMath::Cos(Col+Row*2.8f)*Motion.Disorder*16,0);
        P.Z=SurfaceHeight(P);
        gunyucompany::FEquipment E;E.VisualScale=.60f;E.Weapon=gunyucompany::EWeapon::Spear;
        auto Pose=gunyuweapon::Pose(Motion,E,Col+Row*8,5,State->VisualTime);
        gunyuinfantry::Soldier(Body,Pose,P,Facing,E.VisualScale,Motion.Stature,E);
    }
}
