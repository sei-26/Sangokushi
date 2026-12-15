#include "TacticalTrial.h"
#include "TacticalInkStroke.h"
#include "TacticalChainStamp.h"
#include "TacticalCinematicStyle.h"
#include "TacticalWidgets.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
using namespace gunyuui;
void ATacticalController::BuildTacticCinema(TSharedRef<SCanvas> Canvas)
{
    BuildTacticRelay(Canvas);
    auto Read=[this] { return Field->ReadTacticCinema(); };
    auto Speed=SNew(SBox).Visibility_Lambda([this,Read] { return bTacticCinema && Read().bVisible ? EVisibility::Visible:EVisibility::Collapsed; })
      [Button([this] { return TEXT("演出の速さ ")+Field->Presentation().SpeedLabel; },[this] { Field->Issue(ETacticalCommand::RealtimeSpeed); })];
    Canvas->AddSlot().Position(FVector2D(1268,772)).Size(FVector2D(316,36))[Speed];InputPanels.Add(Speed);
    auto Banner=SNew(SOverlay)
        + SOverlay::Slot()[SNew(STacticalInkStroke).Read(Read)]
        + SOverlay::Slot().Padding(24,20)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Label([Read] { return Read().Chain; },13,Gold)]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[Label([Read] { return Read().Officer; },20)]
            + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",34))
                .ColorAndOpacity_Lambda([Read] { return FSlateColor(Read().Accent); }).ShadowOffset(FVector2D(2,3)).ShadowColorAndOpacity(FLinearColor::Black)
                .Text_Lambda([Read] { return FText::FromString(Read().Tactic); })]
            + SVerticalBox::Slot().AutoHeight().Padding(0,7)[Label([Read] { return Read().Voice; },13)]];
    auto Intro=SNew(SOverlay).Visibility_Lambda([this,Read] { return bTacticCinema && Read().bVisible && Read().Intro>.001f ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
        + SOverlay::Slot().HAlign(HAlign_Left)[CutinPortraitWidget([Read] { return Read().Actor; },320,480)]
        + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(0,40,0,0)[SNew(SBox).WidthOverride(455).HeightOverride(180)[Banner]];
    Intro->ForceVolatile(true);Intro->SetRenderOpacity(0);CinematicIntro=Intro;
    Canvas->AddSlot().Position_Lambda([Read] { return FVector2D(20-(1-Read().Intro)*55,180); }).Size(FVector2D(740,480))[Intro];
    auto Result=SNew(SOverlay).Visibility_Lambda([this,Read] { return bTacticCinema && Read().bVisible && Read().Impact>.001f && !Read().Primary.IsEmpty() ? EVisibility::HitTestInvisible : EVisibility::Collapsed; })
        + SOverlay::Slot()[SNew(STacticalInkStroke).Read(Read)]
        + SOverlay::Slot().Padding(18,10)[SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Label([Read] { return Read().Officer+TEXT("  /  ")+Read().Tactic+TEXT("  /  ")+Read().Chain; },13,Gold)]
            + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",36))
                .ColorAndOpacity_Lambda([Read] { return FSlateColor(Read().Accent); }).ShadowOffset(FVector2D(2,3)).ShadowColorAndOpacity(FLinearColor::Black)
                .Text_Lambda([Read] { return FText::FromString(Read().Primary); })]
            + SVerticalBox::Slot().AutoHeight().Padding(0,3)[SNew(STextBlock).Text_Lambda([Read]{return FText::FromString(Read().Secondary);})
                .Font(gunyustyle::Font(12)).ColorAndOpacity(Ink).WrapTextAt_Lambda([this]{const auto* B=Field->CurrentBeat();return B && B->Combo>=2 ? 212.f:340.f;})]];
    Result->AddSlot()[SNew(SChainStamp).Read([this]
    {
        const auto* B=Field->CurrentBeat();
        const float P=Field->BeatProgress();
        if(!B || B->Combo<2 || B->Kind==EBattleCue::Stop || P<.48f || !B->Before.IsValidIndex(B->Target) ||
            !B->After.IsValidIndex(B->Target)) return FChainStampRead{};
        const auto& A=B->Before[B->Target];const auto& Z=B->After[B->Target];
        if(!A.bEnemy || A.Id!=B->Target || Z.Id!=A.Id || A.Troops<=Z.Troops) return FChainStampRead{};
        return FChainStampRead{B->Combo,P};
    })];
    Result->ForceVolatile(true);Result->SetRenderOpacity(0);CinematicResult=Result;
    Canvas->AddSlot().Position_Lambda([this] { return TacticResultPosition(); }).Size(FVector2D(380,142))[Result];
}
FVector2D ATacticalController::TacticResultPosition() const
{
    const auto* Beat=Field->CurrentBeat();const auto& U=Field->VisualUnits();const int Id=Beat ? gunyucinema::ResultUnit(*Beat,U):-1;
    if(!U.IsValidIndex(Id) || U[Id].Id<0) return FVector2D(-2000,-2000);
    if(bTacticCinema && Field->ReadTacticCinema().bVisible) return FVector2D(1192,530);
    auto P=MapLabelPosition(U[Id].Position+FVector(0,0,280),FVector2D(380,142));
    if(P.X<-1000) return FVector2D(-2000,-2000);
    P.X=FMath::Clamp(P.X,270.,850.);P.Y=FMath::Clamp(P.Y,224.,570.);return P;
}
