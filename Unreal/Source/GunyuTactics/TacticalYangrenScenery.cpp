#include "TacticalTrial.h"
#include "TacticalMapMesh.h"
#include "JourneyMission.hpp"
#include "Campaign.hpp"
#include "Components/InstancedStaticMeshComponent.h"

void ATacticalField::BuildYangrenScenery(TacticalMap::FSurface& Surface)
{
    using namespace frontline;
    // Northern cavalry staging and Sun Jian's southern camp frame the actual
    // forest/plain battlefield. Every prop stays beyond the playable rims.
    for(int Side:{-1,1}) for(int I=0;I<3;++I)
    {
        FVector P=TileLocation(Campaign::At(Side<0 ? 10+I:6+I*2,Side<0 ? 0:13))+FVector(0,Side*110,0);
        P.Z=SurfaceHeight(P);
        Tents->AddInstance(FTransform(FRotator(0,Side*18+I*7,0),P,FVector(.88f+I*.06f)));
        for(int C=0;C<3;++C)
        {
            FVector Q=P+FVector(70+C*23,Side*44,0);Q.Z=SurfaceHeight(Q);
            SupplyCrates->AddInstance(FTransform(FRotator(0,C*13,0),Q,FVector(.46)));
        }
        if(I==1)
        {
            FVector Q=P+FVector(-110,0,0);Q.Z=SurfaceHeight(Q);
            Watchtowers->AddInstance(FTransform(FRotator(0,Side*12,0),Q,FVector(.68)));
            Roofs->AddInstance(FTransform(FRotator(0,Side*12,0),Q+FVector(0,0,80),FVector(.44,.45,.27)));
        }
    }
    // Worn, irregular ground at the two public rendezvous flags. This is
    // mesh colour only; occupancy, forests, paths and collisions stay intact.
    for(int Tile:{Campaign::At(11,8),YangrenRally})
    {
        FVector Center=SurfaceLocation(Tile);Center.Z+=1.6f;
        auto Rim=[&](int N)
        {
            const float A=N*2*PI/16,Radius=99+7*FMath::Sin(N*2.8f+Tile);
            FVector P=Center+FVector(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,0);
            P.Z=SurfaceHeight(P)+1.6f;return P;
        };
        for(int I=0;I<16;++I) Surface.Triangle(Center,Rim(I),Rim(I+1),FLinearColor(.20f,.145f,.065f),FLinearColor(.23f,.18f,.08f),FLinearColor(.23f,.18f,.08f));
    }
}
