#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SToolTip.h"
using namespace gunyuui;
TSharedRef<SWidget> ATacticalController::BuildBattleChoicesInterface()
{
    auto Choices=SNew(SVerticalBox);
    Choices->AddSlot().AutoHeight().Padding(0,0,0,6)[Label([this]
        { const auto& H=Field->Presentation();return !H.BattleChoicePrompt.IsEmpty() ? H.BattleChoicePrompt:H.BattleChoiceTarget.IsEmpty() ? TEXT("次の一手"):H.BattleChoiceTarget+TEXT("に、どう打つ？"); },17,Gold)];
    for(int Index=0;Index<2;++Index)
    {
        auto Read=[this,Index]() { const auto& H=Field->Presentation();return H.BattleChoices.IsValidIndex(Index) ? H.BattleChoices[Index]:FTacticalPresentation::FBattleChoice{}; };
        auto PressedVersion=MakeShared<int>(-1);
        auto Card=SNew(SButton).ButtonStyle(&CommandStyle()).IsFocusable(false).ContentPadding(FMargin(10,9))
          .Visibility_Lambda([this,Index] { return Field->Presentation().BattleChoices.IsValidIndex(Index) ? EVisibility::Visible:EVisibility::Collapsed; })
          .IsEnabled_Lambda([this,Index] { return !Field->IsPlaying() && !Field->IsAutoBattle() && Field->Presentation().BattleChoices.IsValidIndex(Index); })
          .ToolTip(SNew(SToolTip)[SNew(SBox).WidthOverride(520)[Label([Read] { return Read().Detail; },14)]])
          .OnHovered_Lambda([this,Index] { HoveredBattleChoice=Index;HoveredBattleChoiceVersion=Field->Presentation().BattleChoiceVersion; })
          .OnUnhovered_Lambda([this,Index] { if(HoveredBattleChoice==Index) HoveredBattleChoice=-1; })
          .OnPressed_Lambda([this,PressedVersion] { *PressedVersion=Field->Presentation().BattleChoiceVersion; })
          .OnClicked_Lambda([this,Index,PressedVersion] { Field->UseBattleChoice(Index,*PressedVersion);return FReply::Handled(); })
          [SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[PortraitWidget([Read] { return Read().Actor; },38,46)]
            + SHorizontalBox::Slot().FillWidth(1).Padding(9,0)[SNew(SVerticalBox)
              + SVerticalBox::Slot().AutoHeight()[Label([Read] { return Read().Title; },17,Gold)]
              + SVerticalBox::Slot().AutoHeight().Padding(0,3)[Label([Read] { return Read().Outcome; },15)]
              + SVerticalBox::Slot().AutoHeight()[Label([Read] { return Read().Cost; },14)]]];
        Choices->AddSlot().AutoHeight().Padding(0,0,0,7)[SNew(SBox)
          .Visibility_Lambda([this,Index] { return Field->Presentation().BattleChoices.IsValidIndex(Index) ? EVisibility::Visible:EVisibility::Collapsed; })[Card]];
    }
    Choices->AddSlot().AutoHeight()[SNew(SBox)
      .Visibility_Lambda([this] { const auto& H=Field->Presentation();return H.BattleChoices.IsEmpty() && H.SupportChoices.IsEmpty() ? EVisibility::Visible:EVisibility::Collapsed; })
      [Label([this] { return Field->Presentation().BattleChoiceReason; },15)]];
    return SNew(SBox)
      .Visibility_Lambda([this] { const auto& H=Field->Presentation();return H.BattleChoices.IsEmpty() && !H.SupportChoices.IsEmpty() ? EVisibility::Collapsed:EVisibility::Visible; })[Choices];
}
