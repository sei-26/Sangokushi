#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "TacticalReadingPane.h"
#include "TacticalNovelLayout.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
using namespace gunyuui;
void ATacticalController::BuildEncounterInterface(TSharedRef<SCanvas> Canvas)
{
    auto Visible=[this] { const auto& J=Field->Presentation().Journey;return J.bVisible && !J.bPreparation && !J.bDebrief && !J.bComplete ? EVisibility::Visible:EVisibility::Collapsed; };
    auto Scene=SNew(SBox).Visibility_Lambda(Visible)[NovelBackdropWidget([] { return false; })];
    Canvas->AddSlot().Position(FVector2D::ZeroVector).Size(FVector2D(1600,900))[Scene];InputPanels.Add(Scene);
    for(int Slot=0;Slot<2;++Slot)
    {
        const FVector2D Size=Slot==0 ? FVector2D(gunyunovel::FullBodyWidth,gunyunovel::FullBodyHeight):FVector2D(650,975);
        auto Figure=SNew(SBox).Visibility_Lambda(Visible)
          [SNew(SScaleBox).Stretch(EStretch::ScaleToFit)
           [NovelPortraitWidget([this,Slot] { return Slot==0 ? 3:Field->Presentation().Journey.Portrait; },Size.X,Size.Y)]];
        if(Slot==1) { Figure->SetRenderTransformPivot(FVector2D(.5,.5));Figure->SetRenderTransform(FSlateRenderTransform(FScale2D(-1,1))); }
        Canvas->AddSlot().Position_Lambda([this,Slot]
          { return Field->CanChooseFirstRoad() ? FVector2D(Slot==0 ? -25:1175,150):Slot==0 ? FVector2D(-30,gunyunovel::FullBodyTop):FVector2D(850,60); })
          .Size_Lambda([this,Size] { return Field->CanChooseFirstRoad() ? FVector2D(450,675):Size; })[Figure];
    }
    auto Intro=SNew(STacticalChrome).Padding(FMargin(22,12)).Opacity(.88f).Visibility_Lambda(Visible)
        [SNew(SVerticalBox)
         + SVerticalBox::Slot().AutoHeight()[Label([] { return TEXT("一八四年  /  乱世への一歩"); },12,Gold)]
         + SVerticalBox::Slot().AutoHeight().Padding(0,5)[Label([this] { return Field->Presentation().Journey.Heading; },27)]];
    Canvas->AddSlot().Position(FVector2D(40,28)).Size(FVector2D(820,88))[Intro];InputPanels.Add(Intro);
    auto Dialogue=SNew(STacticalChrome).Padding(FMargin(34,20)).Accent(gunyustyle::Brass).Visibility_Lambda(Visible)
        [SNew(SVerticalBox)
         + SVerticalBox::Slot().AutoHeight()[Label([this] { return Field->Presentation().Journey.Speaker; },29,Gold)]
         + SVerticalBox::Slot().FillHeight(1).Padding(0,10)[SNew(SReadingPane)
           .Text_Lambda([this] { return Field->Presentation().Journey.Dialogue; })
           .PageKey_Lambda([this] { return Field->Presentation().Journey.Dialogue; })]
         + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
            + SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[Label([] { return TEXT("この出会いから、あなたの采配が始まる。"); },13)]
            + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(330)
              [Button([this] { return Field->Presentation().Journey.PrimaryLabel; },[this] { Field->Issue(ETacticalCommand::Dialogue); },[this] { return Field->CanIssue(ETacticalCommand::Dialogue); },false,18)]]]];
    Canvas->AddSlot().Position_Lambda([this] { return FVector2D(64,Field->CanChooseFirstRoad() ? 430:510); }).Size(FVector2D(1472,324))[Dialogue];InputPanels.Add(Dialogue);
    auto Roads=SNew(SHorizontalBox);
    const FString Choices[]={TEXT("1  森で追手を止める\n関羽を林へ。仲間と先鋒を崩して、道を開く。"),TEXT("2  出口を先に押さえる\n劉備を出口へ。関羽と張飛で追手を引き受ける。")};
    for(int Choice=0;Choice<2;++Choice)
        Roads->AddSlot().FillWidth(1).Padding(Choice==0 ? FMargin(0,0,10,0):FMargin(0))
          [Button([Text=Choices[Choice]] { return Text; },[this,Choice] { ChooseEncounterRoad(Choice); },[this] { return Field->CanChooseFirstRoad(); })];
    auto Decision=SNew(SBox).Visibility_Lambda([this] { return Field->CanChooseFirstRoad() ? EVisibility::Visible:EVisibility::Collapsed; })[Roads];
    InputPanels.Add(Decision);Canvas->AddSlot().Position(FVector2D(64,768)).Size(FVector2D(1472,66))[Decision];
    auto Context=SNew(SBox).Visibility_Lambda(Visible)[Label([this] { return Field->Presentation().Journey.Context; },12)];
    Canvas->AddSlot().Position(FVector2D(80,854)).Size(FVector2D(1440,30))[Context];
}
