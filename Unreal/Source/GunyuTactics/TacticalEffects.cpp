#include "TacticalTrial.h"
#include "TacticalTacticEffects.h"
#include "TacticalState.h"
#include "TacticalTargetVisual.h"
#include "TacticalPositionEffects.h"
#include "TacticalGroundAtmosphere.h"
#include "TacticalWeaponMotion.h"
#include "TacticalBattleResponse.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "ProfilingDebugging/CsvProfiler.h"

namespace
{
    void Commit(UInstancedStaticMeshComponent* Mesh, const TArray<FTransform>& Transforms)
    {
        if (Mesh->GetInstanceCount() == Transforms.Num())
            Mesh->BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
        else
        {
            Mesh->ClearInstances();
            Mesh->AddInstances(Transforms, false, false);
        }
    }
}
void ATacticalField::RenderEffects()
{
    CSV_SCOPED_TIMING_STAT_GLOBAL(GunyuEffects);
    TArray<FVector> Vertices, Normals;
    TArray<int32> Triangles;
    TArray<FVector2D> UVs;
    TArray<FLinearColor> Colors;
    TArray<FTransform> DustParts;
    auto Quad = [&](FVector A, FVector B, FVector C, FVector D, FLinearColor Color)
    {
        const int Base = Vertices.Num();
        Vertices.Append({A, B, C, D});
        Triangles.Append({Base, Base + 1, Base + 2, Base, Base + 2, Base + 3});
        for (int N = 0; N < 4; ++N) { Normals.Add(FVector::UpVector); UVs.Add(FVector2D::ZeroVector); Colors.Add(Color); }
    };
    auto Ring = [&](FVector Center, float Radius, float Width, FLinearColor Color, bool bGround = false)
    {
        for (int I = 0; I < 48; ++I)
        {
            const float A = I * 2 * PI / 48, B = (I + 1) * 2 * PI / 48;
            const FVector VA(FMath::Cos(A), FMath::Sin(A), 0), VB(FMath::Cos(B), FMath::Sin(B), 0);
            FVector P=Center+VA*Radius,Q=Center+VB*Radius,R=Center+VB*(Radius+Width),S=Center+VA*(Radius+Width);
            if (bGround)
            {
                const float Lift=Center.Z-SurfaceHeight(Center);
                for (FVector* Point : {&P,&Q,&R,&S}) Point->Z=SurfaceHeight(*Point)+Lift;
            }
            Quad(P,Q,R,S,Color);
        }
    };
    const auto* Beat = CurrentBeat();
    const float Progress = BeatProgress();
    const auto Mission=ReadMissionSignals();
    const auto& Cart=Mission.Cart;
    if(Cart.Weight>.01f)
    {
        FLinearColor Color=gunyumission::SignalColor(Cart.Kind);
        const FVector Direction=(Cart.Position-Cart.Origin).GetSafeNormal2D();
        const FVector Across(-Direction.Y,Direction.X,0);
        auto Mark=[&](FVector From,FVector To,float Width,float Opacity)
        {
            const FVector Side=FVector::CrossProduct((To-From).GetSafeNormal2D(),FVector::UpVector)*Width;
            FVector A=From-Side,B=From+Side,C=To+Side,D=To-Side;
            for(FVector* P:{&A,&B,&C,&D}) P->Z=SurfaceHeight(*P)+15;
            auto Ink=Color;Ink.A=Opacity*Cart.Weight;
            Quad(A,B,C,D,Ink);
        };
        for(float Offset:{-46.f,46.f})
        {
            const FVector From=Cart.Origin+Across*Offset,To=Cart.Position+Across*Offset;
            const FVector Tip=FMath::Lerp(From,To,.74);
            const float ArrowSize=FMath::Min(26.,FVector::Dist2D(From,To)*.27);
            Mark(From,To,8,.19f);
            Mark(From,To,3,.82f);
            Mark(Tip-Direction*ArrowSize+Across*ArrowSize*.54f,Tip,3,.88f);
            Mark(Tip-Direction*ArrowSize-Across*ArrowSize*.54f,Tip,3,.88f);
        }
        Color.A=.78f*Cart.Weight;
        Ring(Cart.Position+FVector(0,0,16),91,4,Color,true);
    }
    for(const auto& Wing:Mission.Wings)
    {
        if(Wing.Weight<=.01f) continue;
        const FVector Center=SurfaceLocation(Wing.Tile)+FVector(0,0,16);
        auto Color=gunyumission::SignalColor(Wing.Kind);
        Color.A=.92f*Wing.Weight;
        Ring(Center,108,6,Color,true);
        auto Halo=Color;
        Halo.A*=.14f+.32f*(1-Wing.Phase);
        Ring(Center,113+Wing.Phase*39,8,Halo,true);
        for(int Side=0;Side<6;++Side)
        {
            const double Angle=FMath::DegreesToRadians(30.+60.*Side);
            const FVector Along(FMath::Cos(Angle),FMath::Sin(Angle),0);
            const FVector Across(-Along.Y,Along.X,0);
            const FVector Foot=Center+Along*108;
            const FVector Base(Foot.X,Foot.Y,SurfaceHeight(Foot)+16);
            const FVector Top=Base+FVector(0,0,22+45*(1-Wing.Phase));
            auto Ray=Color;Ray.A*=.60f;
            Quad(Base-Across*6,Base+Across*6,Top+Across*2,Top-Across*2,Ray);
        }
    }
    const bool bWeaponSwing=gunyuweapon::IsAttack(State->Units,Beat,Progress);
    const auto& H = State->HUD;
    const auto& J=State->Journey;
    if(!Beat && H.bBattle && J.mission==frontline::YellowTurbanMission && J.GuangzongCommandsLeft()>0)
    {
        const auto Road=SurfaceLocation(frontline::GuangzongRoad)+FVector(0,0,16);
        const auto Front=SurfaceLocation(J.goal)+FVector(0,0,16);
        const bool bEvacuated=J.battleReview.guangzong.roadOfficer>=0;
        Ring(Road,108,5,bEvacuated ? FLinearColor(.42f,.95f,.73f,.95f):FLinearColor(.38f,.76f,1.f,.94f),true);
        Ring(Front,114,5,FLinearColor(1.f,.69f,.28f,.90f),true);
    }
    if(!Beat && H.bPortOpening)
    {
        const auto Center=SurfaceLocation(H.GoalTile)+FVector(0,0,16);
        Ring(Center,116,5,FLinearColor(.33f,1.f,.78f,.85f),true);
    }
    if(Beat && Beat->PortCaptor>=0 && Progress>=.84f && State->Units.IsValidIndex(Beat->PortCaptor))
    {
        const auto Center=State->Units[Beat->PortCaptor].Position+FVector(0,0,16);
        Ring(Center,118,7,FLinearColor(1.f,.78f,.26f,.94f),true);
        Ring(Center,128+28*FMath::SmoothStep(.84f,1.f,Progress),4,FLinearColor(1.f,.78f,.26f,.43f),true);
    }
    if (!Beat && H.bBattle && H.bThreatOverlay)
    {
        // Estimate only: dashed hexes and one-cell route. Do not draw final
        // simulation positions during playback or any unobserved enemy data.
        const FLinearColor Threat(.95f,.23f,.09f,.66f);
        for (int Tile : H.ThreatCells)
        {
            const FVector Center = SurfaceLocation(Tile) + FVector(0,0,12);
            for (int Edge = 0; Edge < 6; ++Edge)
            {
                const float A = (Edge * 60.f + 30.f) * PI / 180.f;
                const float B = ((Edge + 1) * 60.f + 30.f) * PI / 180.f;
                FVector P = Center + FVector(FMath::Cos(A),FMath::Sin(A),0) * 105;
                FVector Q = Center + FVector(FMath::Cos(B),FMath::Sin(B),0) * 105;
                P.Z=SurfaceHeight(P)+12; Q.Z=SurfaceHeight(Q)+12;
                const FVector Side = FVector::CrossProduct((Q-P).GetSafeNormal(), FVector::UpVector) * 2;
                Quad(P-Side, P+Side, Q+Side, Q-Side, Threat);
            }
        }
        if (H.ThreatFrom >= 0 && H.ThreatNext >= 0 && H.ThreatFrom != H.ThreatNext)
        {
            const FVector A = SurfaceLocation(H.ThreatFrom) + FVector(0,0,16);
            const FVector B = SurfaceLocation(H.ThreatNext) + FVector(0,0,16);
            const FVector Side = FVector::CrossProduct((B-A).GetSafeNormal(), FVector::UpVector) * 4;
            for (int I = 0; I < 5; ++I)
            {
                const FVector P = FMath::Lerp(A,B,I/5.f), Q = FMath::Lerp(A,B,(I+.55f)/5.f);
                Quad(P-Side, P+Side, Q+Side, Q-Side, Threat);
            }
            Ring(B, 23, 4, Threat,true);
            const FVector Along=(B-A).GetSafeNormal2D(),Across(-Along.Y,Along.X,0);
            for(int Sign:{-1,1})
            {
                FVector P=B-Along*35+Across*(Sign*24);
                P.Z=SurfaceHeight(P)+16;
                const FVector Edge=FVector::CrossProduct((B-P).GetSafeNormal(),FVector::UpVector)*3;
                Quad(P-Edge,P+Edge,B+Edge,B-Edge,FLinearColor(1,.34f,.12f,.9f));
            }
        }
    }
    if(!Beat && H.bBattle && H.bTacticTargetOverlay)
        for(const auto& Read:H.TacticTargets)
        {
            if(!Read.bReady) continue;
            const auto Center=SurfaceLocation(Read.Tile);auto Color=gunyutargetui::Color(Read);
            Color.A=Read.bSelected ? .95f:.65f;
            // Outside the team ring: dashed corners mark a prediction, not a hit.
            for(int Edge=0;Edge<6;++Edge) for(int Segment=0;Segment<2;++Segment)
            {
                const float A=(Edge*60.f+30.f)*PI/180.f,B=((Edge+1)*60.f+30.f)*PI/180.f;
                const auto P=Center+FVector(FMath::Cos(A),FMath::Sin(A),0)*117;
                const auto Q=Center+FVector(FMath::Cos(B),FMath::Sin(B),0)*117;
                auto V=FMath::Lerp(P,Q,Segment==0 ? 0.f:.74f),W=FMath::Lerp(P,Q,Segment==0 ? .26f:1.f);
                V.Z=SurfaceHeight(V)+18;W.Z=SurfaceHeight(W)+18;
                const auto Side=FVector::CrossProduct((W-V).GetSafeNormal(),FVector::UpVector)*(Read.bSelected ? 3.5f:2.f);
                Quad(V-Side,V+Side,W+Side,W-Side,Color);
            }
        }
    if(!Beat) gunyupositionfx::Draw(H.Position,[this](int Tile) { return SurfaceLocation(Tile); },[this](FVector Point) { return SurfaceHeight(Point); },Quad);
    // Soft formation footprint and a segmented facing-independent selection halo.
    for (const auto& Unit : State->Units)
    {
        if (Unit.Id < 0 || Unit.Troops <= 0) continue;
        const FLinearColor Team = Unit.bEnemy ? FLinearColor(1.f, .24f, .08f, .45f) : FLinearColor(.18f, .72f, .88f, .4f);
        Ring(Unit.Position + FVector(0, 0, 7), 79, Unit.Id == State->Selected ? 3.5f : 1.5f, Unit.Id == State->Selected ? FLinearColor(1.f, .75f, .22f, .8f) : Team,true);
        if (Unit.Id == State->Selected)
            Ring(Unit.Position + FVector(0, 0, 5), 91, 1.5f, FLinearColor(1.f, .8f, .4f, .55f),true);
        if (Unit.bDisordered || Unit.bPressured || Unit.bInspired)
            Ring(Unit.Position + FVector(0, 0, 9), 85, 1.2f, Unit.bInspired ? FLinearColor(1,.82f,.25f,.45f) : Unit.bDisordered ? FLinearColor(.8f,.35f,1,.45f) : FLinearColor(1,.5f,.15f,.45f),true);
    }
    if (Beat)
    {
        const int FocusId = Beat->Target >= 0 ? Beat->Target : Beat->Actor;
        if (State->Units.IsValidIndex(FocusId) && State->Units[FocusId].Id >= 0)
        {
            const FVector Center = State->Units[FocusId].Position + FVector(0, 0, 12);
            // A short spray in world space, tied to actual troop loss.
            if(Beat->Combo>=2 && Beat->Kind!=EBattleCue::Stop && Beat->Target==FocusId &&
                State->Units[FocusId].bEnemy && State->Units[FocusId].Loss>0 && Progress>=.48f && Progress<.85f)
            {
                const float Age=(Progress-.48f)/.37f;
                const bool Final=Beat->Combo>=3;
                const bool Pursuit=Beat->Combo==4 && Beat->Kind==EBattleCue::Feint;
                for(int K=0;K<(Pursuit ? 26:Final ? 40:22);++K)
                {
                    const float A=K*2.39996f;
                    const FVector Dir(FMath::Cos(A),FMath::Sin(A),0);
                    const FVector Side(-Dir.Y,Dir.X,0);
                    const float T=Age*1.17f-.04f*(K%5);
                    if(T<=0 || T>=1) continue;
                    auto At=[&](float U)
                    {
                        const float R=22+U*(Final ? 200:138)*(.68f+.05f*(K%9));
                        const float Height=28+U*(160+27*(K%7))-U*U*212;
                        return Center+Dir*R+FVector(0,0,Height);
                    };
                    const auto Head=At(T),Tail=At(FMath::Max(0.f,T-.045f-.019f*(K%4)));
                    const auto W=(Side+FVector(0,0,.54f))*(Final ? 2.3f:1.7f)*(1-T);
                    const auto Tint=Pursuit && K%2 ? FLinearColor(1,.22f,.74f,1-T):
                        Final ? FLinearColor(1,.49f+.06f*(K%6),.09f,1-T):FLinearColor(.24f,1,.79f,1-T);
                    Quad(Tail-W*.2,Tail+W*.2,Head+W,Head-W,Tint);
                }
            }
            const bool bHit = Beat->Kind == EBattleCue::Strike || Beat->Kind == EBattleCue::Disrupt;
            const float Start=bHit || bWeaponSwing ? .48f:.40f;
            const float Pulse = FMath::Clamp((Progress - Start) / (.90f-Start), 0.f, 1.f);
            FLinearColor Color = Beat->Kind == EBattleCue::Ambush ? FLinearColor(.20f, 1.f, .5f, 1) : Beat->Kind == EBattleCue::Lure ? FLinearColor(.15f, .75f, 1.f, 1) : FLinearColor(1.f, .52f, .12f, 1);
            if (Beat->Kind == EBattleCue::AzureDragon) Color = FLinearColor(.12f,1.f,.65f,1);
            if (Beat->Kind == EBattleCue::Rally) Color = FLinearColor(1.f,.85f,.25f,1);
            if (Beat->Kind == EBattleCue::SerpentRoar) Color = FLinearColor(1.f,.23f,.10f,1);
            Color.A = 1 - Pulse;
            if (Progress > Start && Progress < .90f && Beat->Kind != EBattleCue::Stop)
            {
                auto ImpactColor=Color;if(bWeaponSwing) ImpactColor.A*=.45f;
                Ring(Center,bWeaponSwing ? 22+Pulse*60:35+Pulse*150,bWeaponSwing ? 3*(1-Pulse)+.6f:8*(1-Pulse)+1,ImpactColor);
                if (Beat->Kind == EBattleCue::SerpentRoar)
                    for (int I = 1; I < 4; ++I) Ring(Center, (25 + Pulse * 140) * I * .65f, 5, Color);
                if (Beat->Kind == EBattleCue::Rally)
                    for (const auto& Ally : State->Units)
                        if (Ally.Id >= 0 && Ally.bInspired && !Ally.bEnemy) Ring(Ally.Position + FVector(0,0,10), 55 + Pulse * 65, 5, Color);
                if (bHit)
                    for (int I = 0; I < (bWeaponSwing ? 8:12); ++I)
                    {
                        const float Spark=bWeaponSwing ? FMath::Clamp((Progress-.48f)/.16f,0.f,1.f):Pulse;
                        if(bWeaponSwing && Spark>=1) break;
                        const float Angle = I * 2 * PI / (bWeaponSwing ? 8:12);
                        const FVector Ray(FMath::Cos(Angle), FMath::Sin(Angle), .6);
                        const FVector Side(-Ray.Y, Ray.X, 0);auto Tint=Color;
                        Tint.A*=bWeaponSwing ? 1-Spark:1;
                        const FVector A = Center + Ray * (bWeaponSwing ? 12+Spark*25:25+Pulse*70);
                        const FVector B = Center + Ray * (bWeaponSwing ? 45+Spark*35:80+Pulse*100);
                        const auto Width=Side*(bWeaponSwing ? 1.7f:3.f);
                        Quad(A - Width, A + Width, B + Width, B - Width, Tint);
                    }
                if (bHit && !bWeaponSwing)
                {
                    // Curved weapon trails rise out of the battle, grounded at the real victim.
                    for (int Arc = 0; Arc < 3; ++Arc) for (int Segment = 0; Segment < 18; ++Segment)
                    {
                        const float A = (Segment / 18.f) * PI * .92f;
                        const float B = ((Segment + 1) / 18.f) * PI * .92f;
                        const float R = (65 + Arc * 23 + Pulse * 85) * (Beat->Kind == EBattleCue::AzureDragon ? 1.4f : 1.f);
                        const FVector Axis = FVector(FMath::Cos(Arc * 1.9f), FMath::Sin(Arc * 1.9f), 0);
                        const FVector P = Center + Axis * (FMath::Cos(A) * R) + FVector(0, 0, FMath::Sin(A) * R * .85f);
                        const FVector Q = Center + Axis * (FMath::Cos(B) * R) + FVector(0, 0, FMath::Sin(B) * R * .85f);
                        const FVector Side = FVector::CrossProduct((Q - P).GetSafeNormal(), FVector(0, -1, .5f)).GetSafeNormal() * (4 + 8 * (1 - Pulse));
                        Quad(P - Side, P + Side, Q + Side, Q - Side, Color);
                    }
                }
            }
            if (!bWeaponSwing && Beat->Before.IsValidIndex(Beat->Actor) && Beat->Before.IsValidIndex(Beat->Target) && Beat->Kind != EBattleCue::Stop)
            {
                const FVector A = State->Units[Beat->Actor].Position + FVector(0, 0, 20), B = Center;
                const FVector Side = FVector::CrossProduct((B - A).GetSafeNormal(), FVector::UpVector) * 4;
                Color.A = .65f;
                Quad(A - Side, A + Side, B + Side, B - Side, Color);
            }
        }
    }
    if(Beat) gunyufx::Tactic(*Beat,State->Units,Progress,Quad);
    for(const auto& Stroke:gunyuweapon::Ribbons(State->Units,Beat,Progress,State->VisualTime,[this](FVector P) { return SurfaceHeight(P); }))
    {
        Quad(Stroke.A,Stroke.B,Stroke.C,Stroke.D,Stroke.Color);
        const auto Side=FVector::CrossProduct((Stroke.C-Stroke.B).GetSafeNormal(),FVector(0,-1,.5f)).GetSafeNormal()*1.1f;
        auto Edge=Stroke.Color*2.2f;Edge.A=Stroke.Color.A*.65f;
        Quad(Stroke.B-Side,Stroke.B+Side,Stroke.C+Side,Stroke.C-Side,Edge);
    }
    const auto* Section=Effects->GetProcMeshSection(0);
    // All effects use independent quads, so equal counts mean equal topology.
    if (Section && Section->ProcVertexBuffer.Num()==Vertices.Num() && Section->ProcIndexBuffer.Num()==Triangles.Num())
        Effects->UpdateMeshSection_LinearColor(0,Vertices,Normals,UVs,Colors,{},false);
    else Effects->CreateMeshSection_LinearColor(0,Vertices,Triangles,Normals,UVs,Colors,{},false);
    for(const auto& Cloud:gunyuatmosphere::GroundDust(State->Units,Beat,Progress))
    {
        auto P=Cloud.Position;P.Z=SurfaceHeight(P)+Cloud.Lift;
        DustParts.Add(FTransform(FRotator::ZeroRotator,P,Cloud.Scale));
    }
    Commit(Dust, DustParts);
}

void ATacticalField::PlayCueSound(bool bImpact)
{
    const auto* Beat = CurrentBeat();
    if (!Beat || EffectsVolume <= 0 || State->bNoPlayback || (!bImpact && Beat->Kind==EBattleCue::Stop)) return;
    if (bImpact && (Beat->Kind == EBattleCue::March || Beat->Kind == EBattleCue::Guard || Beat->Kind == EBattleCue::Conceal || Beat->Kind == EBattleCue::Withdraw)) return;
    if (bImpact && Beat->Kind==EBattleCue::Enemy && Beat->Duration<=1.f) return;
    const TCHAR* Path = bImpact ? TEXT("/Game/Audio/S_Impact.S_Impact") : Beat->Kind == EBattleCue::March || Beat->Kind == EBattleCue::Lure || Beat->Kind == EBattleCue::Enemy ? TEXT("/Game/Audio/S_March.S_March") : TEXT("/Game/Audio/S_Command.S_Command");
    const auto Response=bImpact ? gunyuresponse::Read(Beat,State->Units,BeatProgress()):gunyuresponse::FRead{};
    const TCHAR* ResponsePath=gunyuresponse::SoundPath(Response.Sound);
    if(bImpact && (Beat->Kind==EBattleCue::Rally || Beat->Kind==EBattleCue::Stop) && !ResponsePath) return;
    if(ResponsePath) Path=ResponsePath;
    if (auto* Sound = LoadObject<USoundBase>(nullptr, Path))
    {
        if(CueAudio) CueAudio->Stop();
        const float Pitch=ResponsePath ? 1.f:Beat->Kind==EBattleCue::SerpentRoar ? .76f : Beat->Kind==EBattleCue::AzureDragon ? 1.13f : Beat->Kind==EBattleCue::Rally ? .9f : 1.f;
        CueAudio = UGameplayStatics::SpawnSound2D(this, Sound, FMath::Clamp(EffectsVolume, 0.f, 1.f),Pitch);
        UE_LOG(LogTemp, Display, TEXT("GUNYU_CUE_AUDIO: %s playing=%d"), *Sound->GetName(), CueAudio && CueAudio->IsPlaying());
    }
}
