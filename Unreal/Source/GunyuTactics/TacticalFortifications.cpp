#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalMapMesh.h"
#include "TacticalCommandPost.h"
#include "JourneyBattlefield.hpp"
#include "Components/InstancedStaticMeshComponent.h"

// Site markers use only public cities and mission goals. They never inspect
// enemy armies or create an additional movement/collision rule.
void ATacticalField::BuildFortifications()
{
    TacticalMap::FSurface Cloth;
    auto Wood=[&](FVector P,FVector Size,FRotator R=FRotator::ZeroRotator)
    { Buildings->AddInstance(FTransform(R,P,Size/100)); };
    auto Flag=[&](FVector Pole,FLinearColor Color,float Scale)
    {
        Pole.Z=SurfaceHeight(Pole);
        Wood(Pole+FVector(0,0,75)*Scale,FVector(3,3,150)*Scale);
        auto Point=[&](float U,float V)
        { return Pole+FVector(U*54,4*FMath::Sin(U*PI),143-V*36)*Scale; };
        for (int Y=0;Y<6;++Y) for (int X=0;X<10;++X)
        {
            const FVector A=Point(X/10.f,Y/6.f),B=Point((X+1)/10.f,Y/6.f);
            const FVector C=Point((X+1)/10.f,(Y+1)/6.f),D=Point(X/10.f,(Y+1)/6.f);
            const bool Trim=X==0 || X==9 || Y==0 || Y==5;
            const bool Emblem=(X==4 || X==5) && Y>=2 && Y<=3;
            const FLinearColor Tint=Trim || Emblem ? FLinearColor(.78f,.52f,.13f) : Color;
            Cloth.Triangle(A,B,C,Tint,Tint,Tint);Cloth.Triangle(A,C,D,Tint,Tint,Tint);
        }
    };
    const auto& J=State->Journey;
    for (const auto& City : J.world.cities)
    {
        if (!frontline::StrategistJourney::OnMap(City.tile)) continue;
        const FVector Center=SurfaceLocation(City.tile);
        // All pieces fit within the existing impassable city cell.
        FVector Tent=Center+FVector(-18,17,0);Tent.Z=SurfaceHeight(Tent);
        Tents->AddInstance(FTransform(FRotator(0,12,0),Tent,FVector(.92)));
        const FVector Tower=Center+FVector(-43,-44,0);
        Watchtowers->AddInstance(FTransform(FRotator::ZeroRotator,FVector(Tower.X,Tower.Y,SurfaceHeight(Tower)),FVector(.56)));
        Roofs->AddInstance(FTransform(FRotator::ZeroRotator,FVector(Tower.X,Tower.Y,SurfaceHeight(Tower)+66),FVector(.36,.37,.22)));
        for (int Post=0;Post<30;++Post)
        {
            const double Angle=Post*2*PI/30;
            if (FMath::Abs(FMath::UnwindRadians(Angle))<.4) continue;
            FVector P=Center+FVector(FMath::Cos(Angle)*88,FMath::Sin(Angle)*88,0);
            P.Z=SurfaceHeight(P);
            Palisades->AddInstance(FTransform(FRotator(0,Post*13,0),P,FVector(.8,.8,.72+(Post%3)*.04)));
        }
        for (int Crate=0;Crate<3;++Crate)
        {
            FVector P=Center+FVector(35+(Crate%2)*23,-34+(Crate/2)*24,0);P.Z=SurfaceHeight(P);
            SupplyCrates->AddInstance(FTransform(FRotator(0,Crate*11,0),P,FVector(.47)));
        }
        Flag(Center+FVector(23,48,0),City.owner==0 ? FLinearColor(.025f,.27f,.30f) : FLinearColor(.40f,.04f,.025f),.95f);
    }
    auto Gate=[&](int Tile,float Yaw=0.f)
    {
        if (Tile<0) return;
        const FVector P=SurfaceLocation(Tile);
        const FRotator Facing(0,Yaw,0);
        const auto At=[&](FVector Offset) { return P+Facing.RotateVector(Offset); };
        // A 176-wide, 246-high opening clears the formation and its standard.
        // Stone feet and carved-looking braces give the landmark a silhouette
        // without filling the destination with a solid proxy building.
        for (int Side : {-1,1})
        {
            Stonework->AddInstance(FTransform(Facing,At(FVector(0,Side*96,13)),FVector(.38,.34,.26)));
            Wood(At(FVector(0,Side*96,140)),FVector(16,16,228),Facing);
            Wood(At(FVector(0,Side*110,230)),FVector(12,42,8),FRotator(0,Yaw,Side*30));
            Wood(At(FVector(0,Side*96,258)),FVector(27,25,13),Facing);
        }
        Wood(At(FVector(0,0,254)),FVector(22,226,16),Facing);
        Wood(At(FVector(0,0,268)),FVector(17,244,9),Facing);
        Roofs->AddInstance(FTransform(Facing,At(FVector(0,0,275)),FVector(.92,2.58,.48)));
        Flag(At(FVector(10,127,0)),FLinearColor(.48f,.24f,.035f),.95f);
    };
    if (J.Definition().kind==frontline::JourneyObjective::HoldPositions)
    {
        // Actual defense sites have beacon towers, rather than two exit gates.
        // Keep the fire and structure in a corner, clear of the formation center.
        for (int Tile : {J.goal,J.Definition().secondGoal})
        {
            const FVector P=SurfaceLocation(Tile)+FVector(-75,-62,0);
            Watchtowers->AddInstance(FTransform(FRotator::ZeroRotator,P,FVector(.60)));
            Stonework->AddInstance(FTransform(FRotator::ZeroRotator,P+FVector(0,0,64),FVector(.39,.39,.13)));
            for (int Side : {-1,1})
            {
                Wood(P+FVector(0,Side*10,75),FVector(34,7,7),FRotator(0,Side*25,0));
                const FVector A=P+FVector(-15,Side*9,77),B=P+FVector(16,Side*9,77);
                Cloth.Triangle(A,B,P+FVector(Side*5,0,122),FLinearColor(1,.24f,.015f),FLinearColor(1,.35f,.02f),FLinearColor(1,.85f,.25f));
            }
            Flag(P+FVector(26,0,0),FLinearColor(.48f,.24f,.035f),.90f);
        }
    }
    else
    {
        if(J.HasCoalitionBattle())
        {
            // Both are friendly assembly sites, not an enemy camp to capture.
            // Keep the entire formation center and the west/east path open.
            const FVector P=SurfaceLocation(J.goal);
            const bool Return=J.coalitionPlan==frontline::CoalitionPlan::Protect;
            for(int Side:{-1,1})
            {
                FVector Foot=P+FVector(0,Side*120,0);Foot.Z=SurfaceHeight(Foot);
                Stonework->AddInstance(FTransform(FRotator::ZeroRotator,Foot+FVector(0,0,9),FVector(.32,.32,.18)));
                Flag(Foot,Return ? FLinearColor(.025f,.32f,.28f):FLinearColor(.035f,.14f,.40f),1.18f);
                for(int I=0;I<3;++I)
                    Wood(Foot+FVector((I-1)*36,Side*15,17),FVector(5,5,34));
            }
            if(!Return)
                for(int I=0;I<2;++I)
                    SupplyCrates->AddInstance(FTransform(FRotator(0,I*12,0),P+FVector(50+I*30,-90,0),FVector(.38)));
        }
        else if(J.HasGrandStrategy())
        {
            for(int Tile:{J.goal,frontline::GrandLeftAnchor})
            {
                const FVector P=SurfaceLocation(Tile);
                for(int Side:{-1,1})
                {
                    FVector Foot=P+FVector(0,Side*112,0);Foot.Z=SurfaceHeight(Foot);
                    Stonework->AddInstance(FTransform(FRotator::ZeroRotator,Foot+FVector(0,0,8),FVector(.28,.28,.16)));
                    Flag(Foot,Tile==J.goal ? FLinearColor(.52f,.30f,.035f):FLinearColor(.025f,.30f,.28f),1.05f);
                }
            }
        }
        else if(J.HasYangrenStrategy())
        {
            // The heroes hold the crossroads; Sun Jian arrives at the adjacent
            // southern site. Neither destination is an enemy headquarters.
            for(int Tile:{J.goal,frontline::YangrenRally})
            {
                const FVector P=SurfaceLocation(Tile);
                for(int Side:{-1,1})
                {
                    FVector Foot=P+FVector(Side*110,0,0);Foot.Z=SurfaceHeight(Foot);
                    Stonework->AddInstance(FTransform(FRotator::ZeroRotator,Foot+FVector(0,0,8),FVector(.28,.28,.16)));
                    Flag(Foot,Tile==J.goal ? FLinearColor(.025f,.30f,.28f):FLinearColor(.58f,.22f,.035f),1.02f);
                }
            }
        }
        else if(J.HasXuzhou())
        {
            const FVector P=SurfaceLocation(J.goal);
            for(int Side:{-1,1}) Flag(P+FVector(0,Side*120,0),FLinearColor(.025f,.30f,.28f),1.05f);
            Gate(frontline::XuzhouArrival);
        }
        else if(J.Definition().kind==frontline::JourneyObjective::CaptureCamp)
        {
            const FVector P=SurfaceLocation(J.goal);
            if(J.luoyangPlan==frontline::LuoyangPlan::SouthGate)
            {
                Gate(J.goal,90.f);
                for(int Side:{-1,1}) for(int I=0;I<4;++I)
                {
                    FVector Wall=P+FVector(Side*(200+I*105),-35,0);
                    Wall.Z=SurfaceHeight(Wall)+38;
                    Stonework->AddInstance(FTransform(FRotator(0,90,0),Wall,FVector(.44,.99,.73)));
                }
            }
            else if(J.depotInterception) Gate(J.goal);
            else TacticalMap::CommandPost(P,[this](FVector Q) { return SurfaceHeight(Q); },Wood,Cloth);
            Flag(P+FVector(94,54,0),FLinearColor(.28f,.14f,.06f),1.12f);
        }
        else if(J.Battlefield()==frontline::JourneyMap::Retreat && !J.HasConvoy())
        {
            // An open road marker: no lintel or roof in front of the goal/formation.
            const FVector P=SurfaceLocation(J.goal);
            for(int Side:{-1,1})
            {
                FVector Foot=P+FVector(4,Side*132,0);Foot.Z=SurfaceHeight(Foot);
                Stonework->AddInstance(FTransform(FRotator::ZeroRotator,Foot+FVector(0,0,12),FVector(.35,.34,.24)));
                Flag(Foot,FLinearColor(.52f,.32f,.075f),1.08f);
                for(int Post=0;Post<4;++Post)
                {
                    FVector Stake=P+FVector(74+Post*54,Side*(133+Post*4),0);Stake.Z=SurfaceHeight(Stake);
                    Wood(Stake+FVector(0,0,27),FVector(7,7,54));
                    if(Post<3) Wood(Stake+FVector(26,0,24),FVector(58,5,5));
                }
            }
        }
        else Gate(J.goal);
        if (J.mission==1 || (J.mission==frontline::LuoyangMission && J.luoyangPlan==frontline::LuoyangPlan::WesternDepot && !J.depotInterception))
            for (int I=0;I<4;++I)
            {
                const FVector P=SurfaceLocation(J.goal)+FVector(-62+(I%2)*28,70+(I/2)*22,0);
                SupplyCrates->AddInstance(FTransform(FRotator(0,I*11,0),P,FVector(.42)));
            }
    }
    Cloth.Submit(FieldBanners,0);
}
