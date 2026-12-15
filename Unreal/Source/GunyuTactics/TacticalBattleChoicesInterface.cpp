#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "TacticalTeamProposal.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SToolTip.h"
using namespace gunyuui;
namespace
{
    using FCard=FTacticalPresentation::FBattleChoice;
    using FReadCard=TFunction<const FCard&()>;

    TSharedRef<SWidget> AttackSummary(FReadCard Read)
    {
        return SNew(SVerticalBox)
          .Visibility_Lambda([Read] { return Read().Attackers.IsEmpty() ? EVisibility::Collapsed:EVisibility::Visible; })
          + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
              [Label([Read] { return Read().Attackers.Num()>1 ? TEXT("連鎖"):TEXT("単独"); },16,Gold)]
            + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label([Read] { return Read().Officers; },14)]
            + SHorizontalBox::Slot().AutoWidth()[Label([Read] { return Read().Damage; },16,Gold)]]
          + SVerticalBox::Slot().AutoHeight().Padding(0,2)[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1)[Label([Read] { return Read().Techniques; },13)]
            + SHorizontalBox::Slot().AutoWidth()[Label([Read] { return Read().Payment; },13)]]
          + SVerticalBox::Slot().AutoHeight()[SNew(SBox)
            .Visibility_Lambda([Read] { return Read().Effect.IsEmpty() ? EVisibility::Collapsed:EVisibility::Visible; })
            [Label([Read] { return Read().Effect; },14,Gold)]]
          + SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)
            [Label([Read] { return Read().Remaining; },14,FLinearColor(.56f,.94f,.85f))];
    }
}
TSharedRef<SWidget> ATacticalController::BuildBattleChoicesInterface()
{
    auto Choices=SNew(SVerticalBox);
    Choices->AddSlot().AutoHeight().Padding(0,0,0,4)[SNew(SHorizontalBox)
      + SHorizontalBox::Slot().FillWidth(1)[Label([this]
        { const auto& H=Field->Presentation();return !H.BattleChoicePrompt.IsEmpty() ? H.BattleChoicePrompt:H.BattleChoiceTarget.IsEmpty() ? TEXT("次の一手"):H.BattleChoiceTarget; },16,Gold)]
      + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[SNew(SBox)
        .Visibility_Lambda([this] { const auto& H=Field->Presentation();return !H.BattleChoices.IsEmpty() && H.BattleChoices[0].bCanDraft ? EVisibility::Visible:EVisibility::Collapsed; })
        [Button([] { return TEXT("連鎖を組む"); },[this] { OpenChainDesk(); },[this]
            { return !Field->IsPlaying() && !Field->IsAutoBattle(); },true,15)]]];
    for(int Index=0;Index<2;++Index)
    {
        auto Read=[this,Index]() -> const FCard& { static const FCard Empty;const auto& H=Field->Presentation();return H.BattleChoices.IsValidIndex(Index) ? H.BattleChoices[Index]:Empty; };
        auto PressedVersion=MakeShared<int>(-1);
        auto Card=SNew(SButton).ButtonStyle(&CommandStyle()).IsFocusable(false).ContentPadding(FMargin(9,5)).HAlign(HAlign_Fill)
          .ButtonColorAndOpacity_Lambda([this,Index]
          {
              const auto& H=Field->Presentation();
              const bool Team=!bDetailedBattle && gunyuteam::Show(H,HoveredBattleChoice,HoveredBattleChoiceVersion);
              const bool Highlight=Team ? Index==1:Index==0 && H.OfficerReply.Speaker>=0;
              return bCommandHints && Highlight && !Field->IsPlaying() ?
                  FSlateColor(FLinearColor(1.7f,2.25f,1.4f)):FSlateColor(FLinearColor::White);
          })
          .Visibility_Lambda([this,Index] { return Field->Presentation().BattleChoices.IsValidIndex(Index) ? EVisibility::Visible:EVisibility::Collapsed; })
          .IsEnabled_Lambda([this,Index] { return !Field->IsPlaying() && !Field->IsAutoBattle() && Field->Presentation().BattleChoices.IsValidIndex(Index); })
          .ToolTip(SNew(SToolTip)[SNew(SBox).WidthOverride(520)[Label([Read] { return Read().Detail; },14)]])
          .OnHovered_Lambda([this,Index] { HoveredBattleChoice=Index;HoveredBattleChoiceVersion=Field->Presentation().BattleChoiceVersion; })
          .OnUnhovered_Lambda([this,Index] { if(HoveredBattleChoice==Index) HoveredBattleChoice=-1; })
          .OnPressed_Lambda([this,PressedVersion] { *PressedVersion=Field->Presentation().BattleChoiceVersion; })
          .OnClicked_Lambda([this,Index,PressedVersion] { Field->UseBattleChoice(Index,*PressedVersion);return FReply::Handled(); })
          [SNew(SVerticalBox)
           + SVerticalBox::Slot().AutoHeight()[AttackSummary(Read)]
           + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
            .Visibility_Lambda([Read] { return Read().Attackers.IsEmpty() ? EVisibility::Visible:EVisibility::Collapsed; })
            + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[PortraitWidget([Read] { return Read().Actor; },38,46)]
            + SHorizontalBox::Slot().FillWidth(1).Padding(9,0)[SNew(SVerticalBox)
              + SVerticalBox::Slot().AutoHeight()[Label([Read] { return Read().Title; },17,Gold)]
              + SVerticalBox::Slot().AutoHeight().Padding(0,3)[Label([Read] { return Read().Outcome; },15)]
              + SVerticalBox::Slot().AutoHeight()[Label([Read] { return Read().Cost; },14)]]]];
        Choices->AddSlot().AutoHeight().Padding(0,0,0,4)[SNew(SBox)
          .Visibility_Lambda([this,Index] { return Field->Presentation().BattleChoices.IsValidIndex(Index) ? EVisibility::Visible:EVisibility::Collapsed; })[Card]];
    }
    Choices->AddSlot().AutoHeight()[SNew(SBox)
      .Visibility_Lambda([this] { const auto& H=Field->Presentation();return H.BattleChoices.IsEmpty() && H.SupportChoices.IsEmpty() ? EVisibility::Visible:EVisibility::Collapsed; })
      [Label([this] { return Field->Presentation().BattleChoiceReason; },15)]];
    return SNew(SBox)
      .Visibility_Lambda([this] { const auto& H=Field->Presentation();return H.BattleChoices.IsEmpty() && !H.SupportChoices.IsEmpty() ? EVisibility::Collapsed:EVisibility::Visible; })[Choices];
}
