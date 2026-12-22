#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "TacticalMusic.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
using namespace gunyuui;

void ATacticalController::BuildSaveInterface(TSharedRef<SCanvas> Canvas)
{
    auto Open=Button([] { return TEXT("記録 F6"); },[this] { ToggleSaveMenu(); },[this] { return Field && !Field->IsPlaying(); },true);
    InputPanels.Add(Open);Canvas->AddSlot().Position(FVector2D(1160,36)).Size(FVector2D(120,42))[Open];
    auto Content=SNew(SVerticalBox);
    Content->AddSlot().AutoHeight()[SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1)[Label([] { return TEXT("軍師の記録 / 保存・再開"); },25,Gold)]
        + SHorizontalBox::Slot().AutoWidth()[Button([] { return TEXT("閉じる / F6・Esc"); },[this] { ToggleSaveMenu(); },[] { return true; },true)]];
    Content->AddSlot().AutoHeight().Padding(0,12)[Label([this] { return SaveStatus; },16,Gold)];
    for(int Slot=0;Slot<5;++Slot)
        Content->AddSlot().AutoHeight().Padding(0,5)
        [SNew(SBorder).Padding(12).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor_Lambda([this,Slot] { return PendingSaveSlot==Slot ? FLinearColor(.13f,.095f,.035f) : FLinearColor(.018f,.029f,.035f); })
         [SNew(SHorizontalBox)
          + SHorizontalBox::Slot().FillWidth(1)[SNew(SVerticalBox)
             + SVerticalBox::Slot().AutoHeight()[Label([Slot] { return Slot==4 ? FString(TEXT("章選択の自動記録")):Slot==3 ? FString(TEXT("本編の自動記録")) : FString::Printf(TEXT("手動記録 %d"),Slot+1); },18,Gold)]
             + SVerticalBox::Slot().AutoHeight().Padding(0,4)[Label([this,Slot] { return SaveSlotLabels.IsValidIndex(Slot) ? SaveSlotLabels[Slot] : FString(); },14)]]
          + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(8,0)
            [SNew(SBox).Visibility(Slot>=3 ? EVisibility::Collapsed : EVisibility::Visible)
             [Button([] { return TEXT("保存"); },[this,Slot] { RequestSaveAction(Slot,false); },[this] { return !Field->IsPlaying() && PendingSaveSlot<0; })]]
          + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
            [Button([] { return TEXT("再開"); },[this,Slot] { RequestSaveAction(Slot,true); },[this,Slot] { return PendingSaveSlot<0 && SaveSlotAvailable.IsValidIndex(Slot) && SaveSlotAvailable[Slot]; })] ]];
    Content->AddSlot().AutoHeight().Padding(0,12)
        [SNew(SHorizontalBox).Visibility_Lambda([this] { return PendingSaveSlot>=0 ? EVisibility::Visible : EVisibility::Collapsed; })
         + SHorizontalBox::Slot().FillWidth(1).Padding(0,0,12,0)[Button([this] { return bPendingLoad ? TEXT("選んだ記録から再開する") : TEXT("選んだ記録に上書き保存する"); },[this] { ConfirmSaveAction(); },[] { return true; })]
         + SHorizontalBox::Slot().FillWidth(1)[Button([] { return TEXT("戻る"); },[this] { PendingSaveSlot=-1;SaveStatus=TEXT("記録を選んでください。"); },[] { return true; })]];
    Content->AddSlot().AutoHeight().Padding(0,8)[Label([] { return TEXT("閲覧中と再開直後は一時停止。演出中は記録できません。旧作品のセーブとは別に保存します。"); },13)];
    Content->AddSlot().AutoHeight().Padding(0,6)[SNew(SHorizontalBox)
      + SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[Button([this] {return Music.IsValid() ? Music->SettingsLabel():FString(TEXT("BGM"));},[this] {if(Music.IsValid())Music->Toggle();})]
      + SHorizontalBox::Slot().AutoWidth().Padding(0,0,12,0)[Button([this] {return FString::Printf(TEXT("音量 %d%%"),Music.IsValid() ? Music->VolumePercent():60);},[this] {if(Music.IsValid())Music->CycleVolume();})]
      + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label([this] {return Music.IsValid() ? Music->NowPlaying():FString();},16,Gold)]];
    Content->AddSlot().AutoHeight().Padding(0,4)[Label([] {return TEXT("音楽提供：南雲莉翠（なぐもりずの音楽室） / PeriTune / Tak_mfk");},13)];
    Content->AddSlot().AutoHeight().Padding(0,6)[SNew(SHorizontalBox)
      + SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)[Button([] { return TEXT("10分の試遊記録／F8"); },[this] { Field->TogglePlaytest(); })]
      + SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)[Button([] {return TEXT("戦役の地図／F3");},[this]{ToggleCampaignChronicle();},[this]{return !Field->IsPlaying() && Field->Presentation().CampaignChapters.Num()==12;})]
      + SHorizontalBox::Slot().AutoWidth().Padding(0,0,10,0)[Button([] { return TEXT("オープニング"); },[this] { bSaveMenuOpen=false;StartOpening(); },[this] { return PendingSaveSlot<0 && !Field->IsPlaying(); },true)]
      + SHorizontalBox::Slot().FillWidth(1)[Label([this] { return Field->PlaytestStatus(); },12,Gold)]];
    auto Feedback=SNew(SHorizontalBox).Visibility_Lambda([this] { return Field->CanRatePlaytest() ? EVisibility::Visible:EVisibility::Collapsed; });
    const TCHAR* Questions[]={TEXT("目的が分かった？"),TEXT("自分で策を選べた？"),TEXT("一手の結果が伝わった？")};
    for(int Q=0;Q<3;++Q)
    {
        auto Answers=SNew(SHorizontalBox);
        for(int A=1;A>=0;--A) Answers->AddSlot().FillWidth(1).Padding(0,0,5,0)
          [Button([this,Q,A] { return FString(Field->PlaytestFeedback(Q)==A ? TEXT("● "):TEXT("○ "))+(A ? TEXT("できた"):TEXT("迷った")); },
            [this,Q,A] { Field->RatePlaytest(Q,A); },[this] { return Field->CanRatePlaytest(); },true)];
        Feedback->AddSlot().FillWidth(1).Padding(0,0,12,0)[SNew(SVerticalBox)
          + SVerticalBox::Slot().AutoHeight()[Label([Question=FString(Questions[Q])] { return Question; },13,Gold)]
          + SVerticalBox::Slot().AutoHeight().Padding(0,5)[Answers]];
    }
    Content->AddSlot().AutoHeight().Padding(0,8)
      [SNew(SVerticalBox).Visibility_Lambda([this] { return Field->CanRatePlaytest() ? EVisibility::Visible:EVisibility::Collapsed; })
       + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)[Label([] { return TEXT("任意：記録した試遊のふり返り"); },12,Gold)]
       + SVerticalBox::Slot().AutoHeight()[Feedback]];
    auto Shade=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0,0,0,.72f))
        .Visibility_Lambda([this] { return bSaveMenuOpen ? EVisibility::Visible : EVisibility::Collapsed; });
    auto Panel=SNew(STacticalChrome).Padding(24).Accent(FLinearColor(.56f,.42f,.18f))
        .Visibility_Lambda([this] { return bSaveMenuOpen ? EVisibility::Visible : EVisibility::Collapsed; })[SNew(SScrollBox)+SScrollBox::Slot()[Content]];
    InputPanels.Add(Shade);InputPanels.Add(Panel);
    Canvas->AddSlot().Position(FVector2D::ZeroVector).Size(FVector2D(1600,900))[Shade];
    Canvas->AddSlot().Position(FVector2D(300,90)).Size(FVector2D(1000,720))[Panel];
}
