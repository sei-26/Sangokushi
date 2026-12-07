#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "TacticalCommandOverlayLayout.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBox.h"
using namespace gunyuui;
void ATacticalController::BuildBattleFeed(TSharedRef<SCanvas> Canvas)
{
    auto Tools=SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)
          [Button([this] { return bCommandHints ? TEXT("助言 ON"):TEXT("助言 OFF"); },[this] { bCommandHints=!bCommandHints; },[] { return true; },true)]
        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
          [SNew(SBox).Visibility_Lambda([this] { return bCommandHints ? EVisibility::Visible:EVisibility::Collapsed; })
           [Label([this] { return Field->IsPlaying() ? FString(TEXT("行動を再生中。完了後に次の一手へ。")):Field->Presentation().CommandGuide; },14,Gold)]]
        + SHorizontalBox::Slot().AutoWidth().Padding(8,0)
          [Button([] { return TEXT("戦法記録 / Y"); },[this] { ToggleChainReview(); },[this] { return Field->HasChainReview(); },true)]
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
          [Button([this] { return Field->Presentation().bAlertPause ? TEXT("節目停止 ON"):TEXT("節目停止 OFF"); },[this] { Field->Issue(ETacticalCommand::RealtimeAlertPause); },[this] { return Field->CanIssue(ETacticalCommand::RealtimeAlertPause); },true)]
        + SHorizontalBox::Slot().AutoWidth()
          [Button([this] { return FString::Printf(TEXT("履歴 %d / L"),Field->Presentation().BattleNotices.Num()); },[this] { ToggleBattleLog(); },[this] { return Field->bRealtimeCommand; },true)];
    auto Feed=SNew(SVerticalBox)
        + SVerticalBox::Slot().FillHeight(1)
          [SNew(SScrollBox).ScrollBarThickness(FVector2D(8,8))+SScrollBox::Slot()
           [Label([this] { return Field->Presentation().Report; },16)]]
        + SVerticalBox::Slot().AutoHeight().Padding(0,6,0,0)[Tools];
    AddBattlePanel(Canvas,FVector2D(16,gunyucommandlayout::FeedTop),FVector2D(gunyucommandlayout::FeedWidth,gunyucommandlayout::FeedHeight),Feed,8);
}
