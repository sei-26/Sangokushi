#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"

using namespace gunyuui;

TSharedRef<SWidget> ATacticalController::OpeningOrderCard()
{
    auto Pressed=MakeShared<FOpeningOrderPresentation>();
    auto Full=[this]
    {
        const auto& H=Field->Presentation();
        return H.BattleChoices.IsEmpty() || H.BattleChoices[0].Attackers.IsEmpty() ? EVisibility::Visible:EVisibility::Collapsed;
    };
    return SNew(SBox).Visibility_Lambda([this] { return ShowOpeningOrder() ? EVisibility::Visible:EVisibility::Collapsed; })
        [SNew(STacticalChrome).Padding(5).Accent(FLinearColor(.34f,.71f,.60f))
         .ToolTipText_Lambda([this] { const auto& O=Field->Presentation().OpeningOrder;return FText::FromString(O.Place+TEXT("\n")+O.Instruction); })
         [SNew(SVerticalBox)
          + SVerticalBox::Slot().AutoHeight()
            [SNew(SHorizontalBox)
             + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
               [Label([this,Full] { const auto& O=Field->Presentation().OpeningOrder;
                  return Full()==EVisibility::Visible ? TEXT("軍議の一手 ／ ")+O.Name:O.Name+TEXT(" ／ ")+O.Place; },13,FLinearColor(.68f,.94f,.86f))]
             + SHorizontalBox::Slot().AutoWidth()
               [Button([] { return TEXT("閉じる"); },[this] { Field->DismissOpeningOrder(); },[] { return true; },true)]]
          + SVerticalBox::Slot().AutoHeight()[SNew(SVerticalBox).Visibility_Lambda(Full)
          + SVerticalBox::Slot().AutoHeight().Padding(0,3)
            [Label([this] { return Field->Presentation().OpeningOrder.Place; },17,Gold)]
          + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)
            [Label([this] { return Field->Presentation().OpeningOrder.Instruction; },14)]]
          + SVerticalBox::Slot().AutoHeight()
            [SNew(SButton).ButtonStyle(&CommandStyle()).IsFocusable(false).ContentPadding(FMargin(7,5))
             .IsEnabled_Lambda([this] { return !Field->IsPlaying(); })
             .OnPressed_Lambda([this,Pressed] { *Pressed=Field->Presentation().OpeningOrder; })
             .OnClicked_Lambda([this,Pressed]
              { if(Pressed->Action==EOpeningOrderAction::Solo) Field->UseFirstStrike(Pressed->SoloVersion,Pressed->SoloTarget);else OpenFirstCommand();return FReply::Handled(); })
             [Label([this] { return Field->Presentation().OpeningOrder.ActionLabel; },14,Gold)]]]];
}
