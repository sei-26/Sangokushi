#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "TacticalCommandOverlayLayout.h"
#include "TacticalTeamProposal.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SBox.h"
using namespace gunyuui;
void ATacticalController::BuildBattleFeed(TSharedRef<SCanvas> Canvas)
{
    auto ShowTeam=[this]
    {
        return bCommandHints && !bDetailedBattle && !Field->IsPlaying() &&
            gunyuteam::Show(Field->Presentation(),HoveredBattleChoice,HoveredBattleChoiceVersion);
    };
    auto Team=SNew(SHorizontalBox)
        .Visibility_Lambda([ShowTeam] { return ShowTeam() ? EVisibility::HitTestInvisible:EVisibility::Collapsed; });
    for(int Step=0;Step<3;++Step)
    {
        auto Voice=[this,Step]() -> const FTacticalPresentation::FProposalVoice&
        {
            static const FTacticalPresentation::FProposalVoice Empty;
            const auto& Voices=Field->Presentation().TeamProposal;
            return Voices.IsValidIndex(Step) ? Voices[Step]:Empty;
        };
        Team->AddSlot().FillWidth(1).Padding(4,0)
          [SNew(SHorizontalBox)
           .Visibility_Lambda([Voice] { return Voice().Actor>=0 ? EVisibility::HitTestInvisible:EVisibility::Collapsed; })
           + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
             [PortraitWidget([Voice] { return Voice().Actor; },48,58)]
           + SHorizontalBox::Slot().FillWidth(1).Padding(9,0).VAlign(VAlign_Center)
             [SNew(SVerticalBox)
              + SVerticalBox::Slot().AutoHeight()[Label([Voice] { return Voice().Role; },14,Gold)]
              + SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[Label([Voice] { return Voice().Line; },16)]]];
    }
    auto Tools=SNew(SHorizontalBox)
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)
          [Button([this] { return bCommandHints ? TEXT("助言 ON"):TEXT("助言 OFF"); },[this] { bCommandHints=!bCommandHints; },[] { return true; },true)]
        + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
          [SNew(SBox).Visibility_Lambda([this] { return bCommandHints ? EVisibility::Visible:EVisibility::Collapsed; })
           [Label([this,ShowTeam]
           {
               if(Field->IsPlaying()) return FString(TEXT("行動を再生中。完了後に次の一手へ。"));
               const auto& H=Field->Presentation();
               if(ShowTeam() && HoveredBattleChoice==1)
                   return TEXT("クリックで連鎖を発動。")+H.BattleChoices[1].Remaining+TEXT("。");
               return H.CommandGuide;
           },14,Gold)]]
        + SHorizontalBox::Slot().AutoWidth().Padding(8,0)
          [Button([] { return TEXT("戦法記録 / Y"); },[this] { ToggleChainReview(); },[this] { return Field->HasChainReview(); },true)]
        + SHorizontalBox::Slot().AutoWidth().Padding(0,0,8,0)
          [Button([this] { return Field->Presentation().bAlertPause ? TEXT("節目停止 ON"):TEXT("節目停止 OFF"); },[this] { Field->Issue(ETacticalCommand::RealtimeAlertPause); },[this] { return Field->CanIssue(ETacticalCommand::RealtimeAlertPause); },true)]
        + SHorizontalBox::Slot().AutoWidth()
          [Button([this] { return FString::Printf(TEXT("履歴 %d / L"),Field->Presentation().BattleNotices.Num()); },[this] { ToggleBattleLog(); },[this] { return Field->bRealtimeCommand; },true)];
    auto Feed=SNew(SVerticalBox)
        + SVerticalBox::Slot().FillHeight(1)[Team]
        + SVerticalBox::Slot().FillHeight(1)
          [SNew(SHorizontalBox)
           .Visibility_Lambda([ShowTeam] { return ShowTeam() ? EVisibility::Collapsed:EVisibility::Visible; })
           + SHorizontalBox::Slot().AutoWidth()
             [SNew(SBox).WidthOverride(466).Padding(FMargin(0,0,12,0))
              .Visibility_Lambda([this]
              {
                  const auto& H=Field->Presentation();
                  return bCommandHints && !bDetailedBattle && !Field->IsPlaying() &&
                      (H.OfficerReply.Speaker>=0 || H.AmbushCall!=EAmbushCall::None) ?
                      EVisibility::HitTestInvisible:EVisibility::Collapsed;
              })
              [SNew(SHorizontalBox)
               + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                 [PortraitWidget([this]
                    { const auto& H=Field->Presentation();return H.AmbushCall!=EAmbushCall::None ? 1:H.OfficerReply.Speaker; },43,52)]
               + SHorizontalBox::Slot().FillWidth(1).Padding(9,0).VAlign(VAlign_Center)
                 [SNew(SVerticalBox)
                  + SVerticalBox::Slot().AutoHeight()[Label([this]
                    {
                        const auto& H=Field->Presentation();
                        if(H.AmbushCall==EAmbushCall::Ready) return FString(TEXT("関羽　／　伏兵＋25％"));
                        if(H.AmbushCall==EAmbushCall::Waiting) return FString(TEXT("関羽　／　潜伏待ち"));
                        return H.OfficerReply.Speaker>=0 && !H.BattleChoices.IsEmpty() ?
                        H.BattleChoices[0].Officers+TEXT("　／　")+H.BattleChoices[0].Techniques:FString(); },14,Gold)]
                  + SVerticalBox::Slot().AutoHeight()[Label([this]
                    {
                        const auto& H=Field->Presentation();
                        if(H.AmbushCall==EAmbushCall::Ready) return FString(TEXT("軍師殿、森に伏せました。合図を。"));
                        if(H.AmbushCall==EAmbushCall::Waiting) return FString(TEXT("まだ近い。敵が背を向けるまで待とう。"));
                        return H.OfficerReply.Line;
                    },16)]]]]
           + SHorizontalBox::Slot().FillWidth(1)
             [SNew(SScrollBox).ScrollBarThickness(FVector2D(8,8))+SScrollBox::Slot()
              [Label([this] { return Field->Presentation().Report; },15)]]]
        + SVerticalBox::Slot().AutoHeight().Padding(0,2,0,0)[Tools];
    // Leave three full result lines next to the reply at the 720p layout.
    AddBattlePanel(Canvas,FVector2D(16,gunyucommandlayout::FeedTop),FVector2D(gunyucommandlayout::FeedWidth,gunyucommandlayout::FeedHeight),Feed,4);
}
