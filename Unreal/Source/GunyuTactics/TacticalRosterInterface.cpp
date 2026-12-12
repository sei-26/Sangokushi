#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Notifications/SProgressBar.h"
using namespace gunyuui;
void ATacticalController::BuildRosterInterface(TSharedRef<SCanvas> Canvas)
{
    auto Roster=SNew(SHorizontalBox);
    for(int Index=0;Index<3;++Index)
    {
        auto Card=SNew(SBorder).Padding(1).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor_Lambda([this,Index] { return Field->Presentation().Selected==Index ? Gold : FLinearColor(.18f,.23f,.24f); })
            [SNew(SButton).ButtonStyle(&CommandStyle()).IsFocusable(false).ContentPadding(8)
             .ToolTipText_Lambda([this,Index] { const auto& O=Field->Presentation().Officers;return FText::FromString(O.IsValidIndex(Index) ? O[Index].Duty+TEXT("\n")+O[Index].Status+TEXT("\n戦法：")+O[Index].Tactic:FString()); })
             .IsEnabled_Lambda([this,Index] { return (!Field->IsPlaying() || Field->bRealtimeCommand) && Field->Presentation().Officers.IsValidIndex(Index) && Field->Presentation().Officers[Index].bLiving; })
             .OnClicked_Lambda([this,Index] { Field->SelectOfficer(Index);return FReply::Handled(); })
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
        Roster->AddSlot().FillWidth(1).Padding(0,0,Index<2 ? 10:0,0)[Card];
    }
    auto Panel=SNew(STacticalChrome).Padding(4)
        .Visibility_Lambda([this] { return Field->Presentation().Journey.bVisible || (bTacticCinema && Field->ReadTacticCinema().bVisible) ? EVisibility::Collapsed:EVisibility::Visible; })[Roster];
    InputPanels.Add(Panel);Canvas->AddSlot().Position(FVector2D(16,776)).Size(FVector2D(gunyulayout::MapSize.X,108))[Panel];
}
