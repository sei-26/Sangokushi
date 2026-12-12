#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Notifications/SProgressBar.h"
using namespace gunyuui;
void ATacticalController::PickRosterOfficer(int Index)
{
    const auto& H=Field->Presentation();
    if(!H.bBattle || !H.Officers.IsValidIndex(Index) || !H.Officers[Index].bLiving) return;
    const bool Again=H.Selected==Index && !Field->IsPlaying();
    if(!Again) Field->SelectOfficer(Index);
    const auto& Units=Field->VisualUnits();
    if(!Field->IsPlaying() && H.Selected==Index && Units.IsValidIndex(Index))
    {
        const auto P=MapLabelPosition(Units[Index].Position+FVector(0,0,70),FVector2D::ZeroVector);
        const auto Max=gunyulayout::MapOrigin+gunyulayout::MapSize;
        if(Again || P.X<gunyulayout::MapOrigin.X || P.Y<gunyulayout::MapOrigin.Y ||
            P.X>Max.X || P.Y>Max.Y || LabelPosition(Index)==gunyumaplabel::Hidden) FocusSelectedOfficer();
    }
    IgnoreMapInputThroughFrame=Frames+1;
}

int ATacticalController::PointedUnit() const
{
    if(!Field || Field->IsPlaying() || !Field->Presentation().bBattle || bMarchPlanOpen || bBattleLogOpen ||
        bSaveMenuOpen || bEpisodeOpen || bChainReviewOpen || !bInterfaceVisible) return -1;
    const auto& Units=Field->VisualUnits();
    for(int Id=0;Id<Units.Num();++Id)
    {
        if(Units[Id].Id<0 || Units[Id].Troops<=0) continue;
        if(Id<3)
            if(auto Card=RosterCards[Id].Pin();Card && Card->IsHovered()) return Id;
        if(MapUnitCards.IsValidIndex(Id))
            if(auto Plate=MapUnitCards[Id].Pin();Plate && Plate->IsHovered()) return Id;
    }
    return -1;
}

void ATacticalController::BuildRosterInterface(TSharedRef<SCanvas> Canvas)
{
    auto Roster=SNew(SHorizontalBox);
    for(int Index=0;Index<3;++Index)
    {
        auto Card=SNew(SBorder).Padding(2).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor_Lambda([this,Index] { return PointedUnit()==Index ? FLinearColor(.43f,1.f,.93f):Field->Presentation().Selected==Index ? Gold : FLinearColor(.18f,.23f,.24f); })
            [SNew(SButton).ButtonStyle(&CommandStyle()).IsFocusable(false).ContentPadding(8)
             .ToolTipText_Lambda([this,Index]
             {
                 const auto& O=Field->Presentation().Officers;
                 if(!O.IsValidIndex(Index)) return FText::GetEmpty();
                 const FString Tip=O[Index].bSelected ? TEXT("もう一度押すと、この隊に視点が寄ります。"):TEXT("押して選択。もう一度押すと、この隊に視点が寄ります。");
                 return FText::FromString(Tip+TEXT("\n")+O[Index].Duty+TEXT("\n")+O[Index].Status+TEXT("\n戦法：")+O[Index].Tactic);
             })
             .IsEnabled_Lambda([this,Index] { return (!Field->IsPlaying() || Field->bRealtimeCommand) && Field->Presentation().Officers.IsValidIndex(Index) && Field->Presentation().Officers[Index].bLiving; })
             .OnClicked_Lambda([this,Index] { PickRosterOfficer(Index);return FReply::Handled(); })
             .ButtonColorAndOpacity_Lambda([this,Index] { return Field->Presentation().Selected==Index ? FLinearColor(1.8f,2.5f,1.35f):FLinearColor::White; })
             [SNew(SHorizontalBox)
              + SHorizontalBox::Slot().AutoWidth()[PortraitWidget([Index] { return Index; },66,84)]
              + SHorizontalBox::Slot().FillWidth(1).Padding(12,0)
                [SNew(SVerticalBox)
                 + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                    + SHorizontalBox::Slot().AutoWidth()[Label([this,Index] { const auto& O=Field->Presentation().Officers;return O.IsValidIndex(Index) ? O[Index].Name:FString(); },20,Gold)]
                    + SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right).VAlign(VAlign_Center)
                      [Label([this,Index] { const auto& O=Field->Presentation().Officers;return O.IsValidIndex(Index) ? (O[Index].DutyBadge.IsEmpty() ? O[Index].CurrentRole:O[Index].DutyBadge):FString(); },13,Gold)]]
                 + SVerticalBox::Slot().AutoHeight().Padding(0,2)[Label([this,Index]
                    { const auto& U=Field->VisualUnits();return U.IsValidIndex(Index) ? FString::Printf(TEXT("兵 %d    士気 %d"),U[Index].Troops,U[Index].Morale) : FString(); },16)]
                 + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
                   + SHorizontalBox::Slot().AutoWidth()[Label([this,Index]
                    {
                        const auto& O=Field->Presentation().Officers;
                        if(!O.IsValidIndex(Index)) return FString();
                        // The compact row shows action availability; the map and tooltip carry conditions and duty detail.
                        TArray<FString> Lines;O[Index].Status.ParseIntoArrayLines(Lines);
                        return Lines.IsValidIndex(1) ? Lines[1]:FString();
                    },14,FLinearColor(.48f,.82f,.78f))]
                   + SHorizontalBox::Slot().FillWidth(1).HAlign(HAlign_Right).VAlign(VAlign_Center)
                     [Label([this,Index]
                     {
                         const auto& O=Field->Presentation().Officers;
                         return !Field->IsPlaying() && O.IsValidIndex(Index) ? O[Index].March.Badge:FString();
                     },12,Gold)]]
                 + SVerticalBox::Slot().AutoHeight().Padding(0,6)[SNew(SBox).HeightOverride(3)
                    [SNew(SProgressBar).Style(&ProgressStyle()).Percent_Lambda([this,Index] { const auto& U=Field->VisualUnits();return U.IsValidIndex(Index) ? FMath::Clamp(U[Index].Morale/100.f,0.f,1.f):0.f; })
                     .FillColorAndOpacity(FLinearColor(.23f,.62f,.57f))]]]]];
        RosterCards[Index]=Card;
        Roster->AddSlot().FillWidth(1).Padding(0,0,Index<2 ? 10:0,0)[Card];
    }
    auto Panel=SNew(STacticalChrome).Padding(4)
        .Visibility_Lambda([this] { return Field->Presentation().Journey.bVisible || (bTacticCinema && Field->ReadTacticCinema().bVisible) ? EVisibility::Collapsed:EVisibility::Visible; })[Roster];
    InputPanels.Add(Panel);Canvas->AddSlot().Position(FVector2D(16,776)).Size(FVector2D(gunyulayout::MapSize.X,108))[Panel];
}
