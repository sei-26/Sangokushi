#include "TacticalTrial.h"
#include "TacticalChrome.h"
#include "JourneyGrandBattle.hpp"
#include "Campaign.hpp"
#include "TacticalTargetVisual.h"
#include "TacticalActionFocus.h"
#include "TacticalBattleResponse.h"
#include "TacticalMapLabelLayout.h"
#include "TacticalMarchRead.h"
#include "TacticalCommandOverlayLayout.h"
#include "TacticalMissionSignals.h"
#include "HexGrid.hpp"

void ATacticalController::LayoutMapLabels()
{
    using namespace gunyumaplabel;
    LabelLayoutFrame=GFrameCounter;UnitLabelPositions.Init(Hidden,frontline::GrandBattleArmyCount);GoalLabelPositions.Init(Hidden,gunyumarch::FirstMarker+gunyumarch::MaxMarkers);MapLabelLeaders.Reset();
    if(!Field || Field->Presentation().Journey.bVisible) return;
    const auto& Units=Field->VisualUnits();const auto& H=Field->Presentation();
    const bool WideShot=bTacticCinema && Field->ReadTacticCinema().bVisible;
    const auto Action=Field->ReadActionFocus();
    const bool Focused=WideShot && Action.bActive && Action.bHasTarget && Action.Weight>.20f;
    const FVector2D Min=gunyulayout::MapOrigin,Max=WideShot ? FVector2D(1584,718):Min+gunyulayout::MapSize;
    TArray<FSlateRect> Occupied;
    if(bTacticCinema && Field->ReadMissionResponse().Weight>.001f) Occupied.Add(FSlateRect(32,120,732,120+gunyucommandlayout::MissionResponseHeight));
    if(bTacticCinema && !bTacticPickerOpen && !bEpisodeOpen && !bSaveMenuOpen && !bBattleLogOpen && !bMarchPlanOpen && Field->ReadGrandMoment().Weight>.001f)
        Occupied.Add(FSlateRect(30,116,1020,270));
    auto Protect=[&](FVector Center,FVector Extent)
    {
        FVector2D Lo(1e9,1e9),Hi(-1e9,-1e9);bool Valid=true;
        for(int X:{-1,1}) for(int Y:{-1,1}) for(int Z:{-1,1})
        {
            const auto P=MapLabelPosition(Center+Extent*FVector(X,Y,Z),FVector2D::ZeroVector);
            if(P.X<-1000) { Valid=false;continue; }
            Lo.X=FMath::Min(Lo.X,P.X);Lo.Y=FMath::Min(Lo.Y,P.Y);Hi.X=FMath::Max(Hi.X,P.X);Hi.Y=FMath::Max(Hi.Y,P.Y);
        }
        if(Valid) Occupied.Add(FSlateRect(Lo.X-6,Lo.Y-6,Hi.X+6,Hi.Y+6));
    };
    if(Field->Presentation().Position.bVisible) Occupied.Add(FSlateRect(16,174,Field->Presentation().Position.Relief.bVisible ? 408:368,Field->Presentation().Position.Relief.bVisible ? 694:534));
    // Leave the displayed formations and cart themselves readable, too.
    for(const auto& U:Units)
        if(U.Id>=0 && (U.Troops>0 || Field->IsPlaying()))
        {
            Protect(U.Position+FVector(0,0,45),FVector(110,110,45));
        }
    if(Focused) for(const auto& Subject:Action.Clearings) Protect(Subject.Center,FVector(Subject.Radius));
    if(bDetailedBattle && !WideShot && !Field->Presentation().Position.bVisible) Occupied.Add(FSlateRect(16,gunyucommandlayout::FlowTop(Field->bRealtimeCommand),246,gunyucommandlayout::FeedTop-8));
    if(bDetailedBattle && Field->bRealtimeCommand && !Field->IsPlaying() && !bTacticPickerOpen) Occupied.Add(FSlateRect(gunyulayout::CommandOrigin.X-332,174,gunyulayout::CommandOrigin.X-16,278));
    if(Field->IsPlaying())
    {
        const auto C=Field->ReadTacticCinema();
        if(bTacticCinema && C.bVisible)
        {
            if(gunyuresponse::Read(Field->CurrentBeat(),Units,Field->BeatProgress()).Weight>.001f) Occupied.Add(FSlateRect(984,168,1572,304));
            if(C.Intro>.001f) { Occupied.Add(FSlateRect(20,180,340,660));Occupied.Add(FSlateRect(300,220,760,400)); }
            if(C.Impact>.001f && !C.Primary.IsEmpty()) { const auto P=TacticResultPosition();Occupied.Add(FSlateRect(P.X,P.Y,P.X+380,P.Y+142)); }
        }
        else Occupied.Add(FSlateRect(290,106,1050,210));
    }
    if(!Field->IsPlaying() && !bTacticPickerOpen)
    {
        if(!bDetailedBattle) Occupied.Add(FSlateRect(16,gunyucommandlayout::EnemyTop,16+gunyucommandlayout::EnemyWidth,gunyucommandlayout::EnemyTop+gunyucommandlayout::EnemyHeight));
        else Occupied.Add(FSlateRect(16,116,716,166));
        if(bEnemyDetailsOpen)
        { const float Top=gunyucommandlayout::EnemyDetailTop(bDetailedBattle);Occupied.Add(FSlateRect(16,Top,716,Top+gunyucommandlayout::EnemyDetailHeight)); }
    }
    if(!WideShot || bDetailedBattle)
        Occupied.Add(FSlateRect(16,gunyucommandlayout::FeedTop,16+gunyucommandlayout::FeedWidth,gunyucommandlayout::FeedTop+gunyucommandlayout::FeedHeight));
    const bool MarchVisible=gunyumarch::Selected(H) && !Field->IsPlaying() && !bBattleLogOpen && !bMarchPlanOpen;
    if(MarchVisible)
        for(const auto& Point:H.MarchPoints)
        {
            const auto P=MapLabelPosition(Field->SurfaceLocation(Point.Tile)+FVector(0,0,15),FVector2D::ZeroVector);
            if(P.X>=Min.X && P.X<=Max.X && P.Y>=Min.Y && P.Y<=Max.Y)
                Occupied.Add(FSlateRect(P.X-10,P.Y-10,P.X+10,P.Y+10));
        }
    TArray<int> Priority;
    if(Action.bActive && Action.bHasTarget) { Priority.AddUnique(Action.Actor);Priority.AddUnique(Action.Target); }
    Priority.AddUnique(H.Selected);
    for(int Id=0;Id<Units.Num();++Id) if(gunyutargetui::MapTargetSelected(H,Units[Id])) Priority.AddUnique(Id);
    if(H.MissionFocusTile>=0)
        for(int Id=5;Id<Units.Num();++Id)
            if(Units[Id].Id>=0 && !Units[Id].bEnemy && FVector::DistSquared2D(Units[Id].Position,Field->SurfaceLocation(H.MissionFocusTile))<1)
                Priority.AddUnique(Id);
    const int AttentionCount=Priority.Num();
    for(int Id=0;Id<3;++Id) Priority.AddUnique(Id);
    Priority.AddUnique(5);
    for(int Id=0;Id<Units.Num();++Id) Priority.AddUnique(Id);
    auto PlaceUnit=[&](int Id)
    {
        if(!Units.IsValidIndex(Id) || Units[Id].Id<0 || (Units[Id].Troops<=0 && !Field->IsPlaying())) return;
        if(Focused && Id!=Action.Actor && Id!=Action.Target) return;
        const auto& U=Units[Id];const auto Anchor=MapLabelPosition(U.Position+FVector(0,0,70),FVector2D::ZeroVector);
        if(Anchor.X<Min.X-60 || Anchor.X>Max.X+60 || Anchor.Y<Min.Y-60 || Anchor.Y>Max.Y+60) return;
        const auto Size=UnitLabelSize(Id);
        // In a crowd, prefer the nearest free side of a formation over a distant spot above it.
        const auto Base=H.bGrandBattle && !WideShot ? Anchor-Size*.5-FVector2D(0,10):MapLabelPosition(U.Position+FVector(0,0,240),Size);
        const auto Chosen=Reserve(Base,Size,Min,Max,Occupied);
        UnitLabelPositions[Id]=Chosen;
        if(Chosen==Hidden) return;
        const auto Edge=NearestEdge(Anchor,Chosen,Size);
        if(FVector2D::Distance(Anchor,Edge)>5)
        {
            const auto* Read=gunyutargetui::Find(H,Id);
            const FLinearColor Color=Read && Read->bSelected ? gunyutargetui::Color(*Read):
                Id==H.Selected ? FLinearColor(1.f,.81f,.35f):U.bEnemy ? FLinearColor(.98f,.48f,.31f):FLinearColor(.44f,.88f,.82f);
            MapLabelLeaders.Add({Anchor,Edge,Color,Id,Id==H.Selected || gunyutargetui::MapTargetSelected(H,U) ? 1.8f:1.1f});
        }
    };
    // The currently controlled formation and observed target get space first.
    for(int I=0;I<AttentionCount;++I) PlaceUnit(Priority[I]);
    const int DutyTile=SelectedDutyTile();
    const int TrafficTile=DutyTile>=0 && H.DutyProgress.bTraffic ? H.DutyProgress.InspectTile:-1;
    const int Tiles[]={H.GoalTile,H.SecondGoalTile,DutyTile,TrafficTile,ShowOpeningOrder() ? H.OpeningOrder.Tile:-1,
        H.Crossings[0].Tile,H.Crossings[1].Tile};
    for(int Index=0;Index<UE_ARRAY_COUNT(Tiles) && H.bBattle;++Index)
    {
        const int Tile=Tiles[Index];
        if(Tile<0 || TConstArrayView<int>(Tiles,Index).Contains(Tile)) continue;
        const auto Surface=Field->SurfaceLocation(Tile);
        const auto Anchor=MapLabelPosition(Surface+FVector(0,0,22),FVector2D::ZeroVector);
        if(Anchor.X<0 || Anchor.X>1600 || Anchor.Y<0 || Anchor.Y>900) continue;
        const FVector2D PlateSize=GoalLabelSize(Index);
        const auto Base=MapLabelPosition(Surface+FVector(0,0,240),PlateSize);
        const auto P=Reserve(Base,PlateSize,gunyulayout::LabelOrigin,Max,Occupied);
        GoalLabelPositions[Index]=P;
        if(P!=Hidden && (Index>=2 || !P.Equals(Base,3)))
        {
            const FVector2D Edge=NearestEdge(Anchor,P,PlateSize);
            MapLabelLeaders.Add({Anchor,Edge,FLinearColor(.95f,.83f,.52f),-1,1.1f});
        }
    }
    for(int I=AttentionCount;I<Priority.Num();++I) PlaceUnit(Priority[I]);
    // The endpoint shares the objective plate when possible. Loose pins use the
    // same collision pass as formations, so they never cover a selectable face.
    if(!MarchVisible) return;
    for(int I=H.MarchPoints.Num()-1;I>=0;--I)
    {
        const int Tile=H.MarchPoints[I].Tile;
        if(I==H.MarchPoints.Num()-1 && (Tile==H.GoalTile || Tile==H.SecondGoalTile || Tile==DutyTile)) continue;
        const auto Anchor=MapLabelPosition(Field->SurfaceLocation(Tile)+FVector(0,0,15),FVector2D::ZeroVector);
        if(Anchor.X<Min.X || Anchor.X>Max.X || Anchor.Y<Min.Y || Anchor.Y>Max.Y) continue;
        const auto Size=gunyumarch::MarkerSize(H,I);
        const auto P=Reserve(Anchor-FVector2D(Size.X*.5,Size.Y+12),Size,Min,Max,Occupied);
        GoalLabelPositions[gunyumarch::FirstMarker+I]=P;
        if(P!=Hidden) MapLabelLeaders.Add({Anchor,NearestEdge(Anchor,P,Size),FLinearColor(1.f,.81f,.28f),-1,1.8f});
    }
}
FString ATacticalController::UnitMapStatus(int Index) const
{
    const auto& Units=Field->VisualUnits();if(!Units.IsValidIndex(Index) || Units[Index].Id<0) return FString();
    const auto& U=Units[Index];
    if(U.bTransport && !U.bEnemy)
    {
        const auto Cart=Field->ReadMissionSignals().Cart;
        if(Cart.Weight>.03f)
        {
            if(Cart.Count==0) return TEXT("護送車が前進中");
            return FString::Printf(TEXT("%s %d/%d"),Cart.Kind==gunyumission::ESignal::RoadOpened ? TEXT("車道再開"):TEXT("護送が前進"),Cart.Count,Cart.Total);
        }
    }
    if(Field->IsPlaying()) return Field->ReadUnitActivity(Index).Caption;
    if(Index==5 && !Field->Presentation().ColumnStatus.IsEmpty()) return Field->Presentation().ColumnStatus;
    if(U.Troops<=0) return TEXT("戦闘不能");
    if(U.bEnemy && Field->Presentation().bMomentumEnabled && (Index==3 || Index==8 || Index==9))
    {
        if(Field->Presentation().MomentumBroken&(1<<Index)) return U.Morale<=25 ? TEXT("指揮崩壊・敗走"):TEXT("旗崩し済／戦意回復");
        if(U.bPressured) return TEXT("指揮旗・隙あり");
        return U.bDisordered ? TEXT("指揮旗・混乱"):U.bGuarded ? TEXT("指揮旗・固守"):TEXT("指揮旗を支援");
    }
    if(U.bEnemy && !bDetailedBattle && !Field->Presentation().GrandOrderStatus.IsEmpty())
    {
        if(U.Morale<25) return TEXT("戦意低下・敗走");
        if(U.bDisordered) return TEXT("混乱");
        if(U.bPressured) return TEXT("戦意動揺・隙あり");
        if(U.bGuarded) return TEXT("固守");
        return Index==8 ? TEXT("北の敵軍"):Index==9 ? TEXT("南の敵軍"):Index==10 ? TEXT("敵本陣"):TEXT("前陣の敵軍");
    }
    if(Field->Presentation().Position.Relief.bVisible && Field->Presentation().Position.Relief.Incoming==Index) return TEXT("後任を比較中");
    const auto& View=Field->Presentation();
    if(!bDetailedBattle && View.OfficerReply.Target==Index && !View.BattleChoices.IsEmpty())
    {
        const auto* Selected=gunyutargetui::Find(View,Index);
        if(!Selected || !Selected->bReady) return View.BattleChoices[0].Officers+TEXT("の")+View.BattleChoices[0].Techniques+TEXT("可");
    }
    if(const auto* Read=gunyutargetui::Find(Field->Presentation(),Index))
        return Read->Badge+(U.bDisordered ? TEXT(" / 混乱"):U.bPressured ? TEXT(" / 隙"):U.bGuarded ? TEXT(" / 固守"):TEXT(""));
    if(U.bDisordered) return TEXT("混乱");
    if(U.bPressured) return TEXT("隙あり");
    if(U.Motion>.01f) return TEXT("行軍中");
    const auto& H=Field->Presentation();
    const auto& O=H.Officers;
    // Reservations are deliberate waits; do not hide them behind concealment or guard.
    if(Index<3 && O.IsValidIndex(Index) && (O[Index].Command==TEXT("合図待ち") || O[Index].Command==TEXT("連鎖予約")))
        return O[Index].Command;
    if(Index<3 && O.IsValidIndex(Index))
    {
        const auto& Command=O[Index].Command;
        if(Command==TEXT("行軍指示") || Command==TEXT("攻撃指示"))
            return H.bRealtime && H.bRealtimePaused ? (Command==TEXT("行軍指示") ? TEXT("再開で行軍"):TEXT("再開で攻撃")):Command;
        if(Command==TEXT("進路待ち") || Command==TEXT("再捕捉待ち")) return Command;
    }
    if(U.bConcealed) return Index<3 ? TEXT("潜伏・指示待ち"):TEXT("潜伏中");
    if(Index==7 && !H.VeteranStatus.IsEmpty()) return H.VeteranStatus;
    if(H.bGrandBattle && H.Mission==frontline::CoalitionMission && Index>=5 && Index<=6 && !H.CoalitionAllyStatus[Index-5].IsEmpty())
        return H.CoalitionAllyStatus[Index-5];
    if(U.bGuarded) return TEXT("固守");
    if(U.bInspired) return TEXT("鼓舞");
    if(Index<3 && O.IsValidIndex(Index)) return O[Index].Command;
    if(U.bTransport) return TEXT("護送車");
    if(U.bCavalry) return TEXT("騎兵");
    return Index>=5 && !U.bEnemy ? TEXT("共闘・自動進軍"):FString();
}

void ATacticalController::SelectMapUnit(int Index)
{
    const auto& Units=Field->VisualUnits();
    if(!Units.IsValidIndex(Index) || Units[Index].Id<0 || Units[Index].Troops<=0 || (Field->IsPlaying() && !Field->bRealtimeCommand)) return;
    const auto& Unit=Units[Index];
    if(Index<3) Field->SelectOfficer(Index);
    else if(Unit.bEnemy)
    {
        const auto Cell=hexgrid::Pick(Unit.Position.X/200.,Unit.Position.Y/200.);
        Field->SelectAt(frontline::Campaign::At(Cell.first,Cell.second));bEnemyDetailsOpen=true;
    }
    else Focus=Unit.Position;
    IgnoreMapInputThroughFrame=Frames+1;LabelLayoutFrame=MAX_uint64;
}
