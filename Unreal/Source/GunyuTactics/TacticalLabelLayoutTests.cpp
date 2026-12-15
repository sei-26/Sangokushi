#include "TacticalTrial.h"
#include "TacticalChrome.h"
#include "TacticalBattleResponse.h"
#include "TacticalTargetVisual.h"
#include "TacticalCommandOverlayLayout.h"
#include "TacticalMarchRead.h"
#include "JourneySave.hpp"
#include <memory>

bool ATacticalController::LabelLayoutSmokeTest(bool bExerciseInput)
{
    auto Check=[](bool V,const TCHAR* Why){if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_LABEL_LAYOUT: FAIL %s"),Why);return V;};
    if(!Check(Field && Field->Presentation().bBattle && !Field->IsPlaying(),TEXT("a settled real battle supplies the rendered label test"))) return false;
    std::vector<std::uint8_t> Before,After;
    if(!Field->ExportSession(Before)) return false;
    LayoutMapLabels();const auto First=UnitLabelPositions;const auto Goals=GoalLabelPositions;
    LayoutMapLabels();
    if(!Check(First==UnitLabelPositions && Goals==GoalLabelPositions,TEXT("an unchanged rendered scene keeps every label in the same place"))) return false;
    const auto& Units=Field->VisualUnits();
    TArray<FSlateRect> Rects;int Shown=0,Short=0;double TotalLeaderDistance=0,Maximum=0;
    for(int Id=0;Id<Units.Num();++Id)
    {
        const auto& U=Units[Id];const auto P=LabelPosition(Id),S=UnitLabelSize(Id);
        if(U.Id<0 || U.Troops<=0)
        { if(!Check(P==gunyumaplabel::Hidden,TEXT("unknown and absent formations receive no label"))) return false;continue; }
        const auto Anchor=MapLabelPosition(U.Position+FVector(0,0,70),FVector2D::ZeroVector);
        const bool OnScreen=Anchor.X>=gunyulayout::MapOrigin.X && Anchor.X<gunyulayout::MapOrigin.X+gunyulayout::MapSize.X &&
            Anchor.Y>=gunyulayout::MapOrigin.Y && Anchor.Y<gunyulayout::MapOrigin.Y+gunyulayout::MapSize.Y;
        if(OnScreen && !Check(P!=gunyumaplabel::Hidden,TEXT("visible formations retain their own accessible nameplates"))) return false;
        if(P==gunyumaplabel::Hidden) continue;
        ++Shown;const FSlateRect R(P.X,P.Y,P.X+S.X,P.Y+S.Y);
        if(!Check(P.X>=16 && P.Y>=174 && R.Right<=1256.5 && R.Bottom<=712.5,TEXT("labels stay inside the playable view and clear of the command panel"))) return false;
        if(!bDetailedBattle && !bTacticPickerOpen &&
            !Check(!gunyumaplabel::Intersects(R,FSlateRect(16,gunyucommandlayout::EnemyTop,16+gunyucommandlayout::EnemyWidth,gunyucommandlayout::EnemyTop+gunyucommandlayout::EnemyHeight)),TEXT("nameplates remain clear of the normal observed-enemy read"))) return false;
        if((bDetailedBattle || !bTacticCinema || !Field->ReadTacticCinema().bVisible) &&
            !Check(!gunyumaplabel::Intersects(R,FSlateRect(16,gunyucommandlayout::FeedTop,16+gunyucommandlayout::FeedWidth,gunyucommandlayout::FeedTop+gunyucommandlayout::FeedHeight)),TEXT("nameplates remain clear of the report and command guide"))) return false;
        if(bEnemyDetailsOpen && !Field->Presentation().Position.bVisible && (!bTacticCinema || Field->ReadMissionResponse().Weight<=.001f))
        {
            const float Top=gunyucommandlayout::EnemyDetailTop(bDetailedBattle);
            if(!Check(!gunyumaplabel::Intersects(R,FSlateRect(16,Top,716,Top+gunyucommandlayout::EnemyDetailHeight)),TEXT("open enemy details cannot conceal a nameplate below their former height")))return false;
        }
        for(const auto& Other:Rects) if(!Check(!gunyumaplabel::Intersects(R,Other),TEXT("real nameplates do not overlap each other"))) return false;
        Rects.Add(R);
        for(const auto& V:Units) if(V.Id>=0 && V.Troops>0)
        {
            const auto Body=MapLabelPosition(V.Position+FVector(0,0,60),FVector2D::ZeroVector);
            if(!Check(!(Body.X>=R.Left && Body.X<=R.Right && Body.Y>=R.Top && Body.Y<=R.Bottom),TEXT("nameplates do not conceal displayed formation centers"))) return false;
        }
        if(!Check(UnitLabelContents.IsValidIndex(Id) && UnitLabelContents[Id].IsValid() && UnitLabelContents[Id]->GetDesiredSize().Y+2<=S.Y+.5,
            TEXT("the rendered name, status and actual loss fit inside the allocated plate"))) return false;
        if(Id<3 && U.Loss==0)
        { ++Short;if(!Check(S.Y<82,TEXT("a loss-free officer has no reserved empty casualty row"))) return false; }
        const auto Edge=gunyumaplabel::NearestEdge(Anchor,P,S);const double Length=FVector2D::Distance(Anchor,Edge);
        TotalLeaderDistance+=Length;Maximum=FMath::Max(Maximum,Length);
        if(Length>5)
        {
            const auto* Leader=MapLabelLeaders.FindByPredicate([Id](const gunyumaplabel::FLeader& L){return L.Army==Id;});
            if(!Check(Leader && Leader->From.Equals(Anchor,.1) && Leader->To.Equals(Edge,.1),TEXT("each connection starts at its displayed formation and ends on its own nearest edge"))) return false;
        }
    }
    const auto& H=Field->Presentation();
    if(gunyumarch::Selected(H) && !bMarchPlanOpen && !bBattleLogOpen)
        for(int I=0;I<H.MarchPoints.Num();++I)
        {
            const auto Tile=H.MarchPoints[I].Tile;
            const auto P=MapLabelPosition(Field->SurfaceLocation(Tile)+FVector(0,0,15),FVector2D::ZeroVector);
            const auto Max=gunyulayout::MapOrigin+gunyulayout::MapSize;
            if(P.X<gunyulayout::MapOrigin.X || P.X>Max.X || P.Y<gunyulayout::MapOrigin.Y || P.Y>Max.Y) continue;
            const bool Merged=I==H.MarchPoints.Num()-1 && (Tile==H.GoalTile || Tile==H.SecondGoalTile || Tile==SelectedDutyTile());
            if(!Check((GoalLabelPosition(gunyumarch::FirstMarker+I)==gunyumaplabel::Hidden)==Merged,
                TEXT("each visible waypoint has a pin unless the objective already carries its arrival")))return false;
            for(const auto& R:Rects) if(!Check(!R.ContainsPoint(P),TEXT("the actual waypoint stays clear of unit nameplates")))return false;
        }
    for(int I=0;I<GoalLabelPositions.Num();++I)
        if(GoalLabelPositions[I]!=gunyumaplabel::Hidden)
        {
            const auto P=GoalLabelPositions[I],S=GoalLabelSize(I);const FSlateRect G(P.X,P.Y,P.X+S.X,P.Y+S.Y);
            for(const auto& R:Rects) if(!Check(!gunyumaplabel::Intersects(R,G),TEXT("unit names and mission plates remain separate"))) return false;
            Rects.Add(G);
        }
    if(!Check(Shown>0 && Short>0 && Field->ExportSession(After) && Before==After,TEXT("measuring, arranging and reading labels cannot spend resources or edit the session"))) return false;
    if(bExerciseInput)
    {
        auto A=std::make_unique<frontline::JourneySaveData>(),B=std::make_unique<frontline::JourneySaveData>();
        if(!frontline::DecodeJourneySave(Before,*A)) return false;
        const auto OldFocus=Focus;const bool EnemyDetails=bEnemyDetailsOpen;
        const float OldDistance=Distance;
        const FPointerEvent Pointer;
        for(const auto& Weak:{RosterCards[1],MapUnitCards[1]})
        {
            const auto Card=Weak.Pin();
            if(!Check(Card.IsValid(),TEXT("both the roster and the map expose the same displayed officer")))return false;
            Card->OnMouseEnter(Card->GetCachedGeometry(),Pointer);
            const int Pointed=PointedUnit();
            Card->OnMouseLeave(Pointer);
            if(!Check(Pointed==1 && PointedUnit()!=1 && Focus.Equals(OldFocus) && Field->ExportSession(After) && After==Before,
                TEXT("hover links both plates without moving the camera, selecting a unit or changing an order")))return false;
        }
        SelectMapUnit(1);
        if(!Check(Field->Presentation().Selected==1,TEXT("the Guan Yu plate selects Guan Yu after compaction"))) return false;
        if(!Field->ExportSession(After)) return false;
        PickRosterOfficer(1);
        std::vector<std::uint8_t> Zoomed;
        if(!Check(Focus.Equals(Field->VisualUnits()[1].Position) && Distance<=2600.f && Field->ExportSession(Zoomed) && Zoomed==After,
            TEXT("pressing the selected card again finds its displayed unit without touching the orders")))return false;
        Focus=OldFocus;Distance=OldDistance;
        PickRosterOfficer(0);
        if(!Check(Field->Presentation().Selected==0 && Focus.Equals(OldFocus),TEXT("selecting a visible officer keeps the overview")))return false;
        // A zoomed/panned view can leave an officer with no plate in the playable area.
        const auto PrevPlate=UnitLabelPositions[1];
        UnitLabelPositions[1]=gunyumaplabel::Hidden;LabelLayoutFrame=GFrameCounter;
        PickRosterOfficer(1);
        if(!Check(Field->Presentation().Selected==1 && Focus.Equals(Field->VisualUnits()[1].Position),
            TEXT("an officer without a visible plate is brought into view on the first click")))return false;
        UnitLabelPositions[1]=PrevPlate;Focus=OldFocus;Distance=OldDistance;LabelLayoutFrame=MAX_uint64;
        SelectMapUnit(1);
        int Enemy=-1;for(int Id=3;Id<Units.Num();++Id) if(Units[Id].Id>=0 && Units[Id].bEnemy && Units[Id].Troops>0){Enemy=Id;break;}
        if(Enemy>=0)
        {
            SelectMapUnit(Enemy);
            if(!Check(bEnemyDetailsOpen && gunyutargetui::MapTargetSelected(Field->Presentation(),Field->VisualUnits()[Enemy]),TEXT("an enemy plate selects and highlights that observed enemy"))) return false;
        }
        if(!Field->ExportSession(After) || !frontline::DecodeJourneySave(After,*B)) return false;
        B->selected=A->selected;B->target=A->target;
        std::vector<std::uint8_t> Normalized;
        if(!Check(frontline::EncodeJourneySave(*B,Normalized) && Before==Normalized,TEXT("plate selection changes only the selected officer and observed target"))) return false;
        if(!Field->ImportSession(Before)) return false;
        Focus=OldFocus;bEnemyDetailsOpen=EnemyDetails;LabelLayoutFrame=MAX_uint64;
    }
    UE_LOG(LogTemp,Display,TEXT("GUNYU_LABEL_LAYOUT: PASS (rendered=%d compact=%d mean-leader=%.1f max-leader=%.1f; measured content, stable layout, nonoverlap, public anchors, immutable view and correct selection)"),Shown,Short,Shown ? TotalLeaderDistance/Shown:0,Maximum);
    return true;
}
