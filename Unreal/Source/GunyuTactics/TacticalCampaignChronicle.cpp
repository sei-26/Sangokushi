#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "Widgets/SCanvas.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
using namespace gunyuui;
void ATacticalController::ToggleCampaignChronicle()
{
    if(bCampaignChronicleOpen) {bCampaignChronicleOpen=false;IgnoreMapInputThroughFrame=Frames+1;return;}
    if(!Field || Field->IsPlaying() || Field->Presentation().CampaignChapters.Num()!=12) return;
    if(Field->bRealtimeCommand && !Field->RealtimePaused()) Field->Issue(ETacticalCommand::RealtimePause);
    bSaveMenuOpen=false;PendingSaveSlot=-1;bMarchPlanOpen=bBattleLogOpen=bChainReviewOpen=bTacticPickerOpen=false;
    bInterfaceVisible=true;bCampaignChronicleOpen=true;IgnoreMapInputThroughFrame=Frames+1;
}
void ATacticalController::BuildCampaignChronicle(TSharedRef<SCanvas> Canvas)
{
    auto Shade=SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(FLinearColor(0,0,0,.82f))
      .Visibility_Lambda([this]{return bCampaignChronicleOpen ? EVisibility::Visible:EVisibility::Collapsed;});
    auto Content=SNew(SVerticalBox)
      + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
         + SHorizontalBox::Slot().FillWidth(1)[Label([]{return TEXT("戦役の地図 ／ 俺たちの旗が歩いた道");},28,Gold)]
         + SHorizontalBox::Slot().AutoWidth()[Button([]{return TEXT("戻る ／ F3・Esc");},[this]{ToggleCampaignChronicle();})]]
      + SVerticalBox::Slot().AutoHeight().Padding(0,8,0,24)[Label([]{return TEXT("いま選んだ采配が、次の戦いで誰の旗を支えるのか。実際に歩いた結果を振り返ろう。");},16)];
    auto List=SNew(SScrollBox);
    auto Row=SNew(SHorizontalBox);
    for(int I=0;I<12;++I)
    {
        if(I%3==0) {Row=SNew(SHorizontalBox);List->AddSlot().Padding(0,0,0,10)[Row];}
        auto Read=[this,I]{const auto& R=Field->Presentation().CampaignChapters;return R.IsValidIndex(I) ? R[I]:FTacticalPresentation::FCampaignChapter{};};
        Row->AddSlot().FillWidth(1).Padding(I%3==0 ? 0:10,0,0,0)
          [SNew(STacticalChrome).Padding(14).Accent(FLinearColor(.58f,.40f,.18f))
           [SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Label([Read]{return Read().Date;},14,Gold)]
            + SVerticalBox::Slot().AutoHeight().Padding(0,10)[SNew(SHorizontalBox)
               + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(70).HeightOverride(110)
                 [SNew(SImage).Image_Lambda([this,I]() -> const FSlateBrush*
                  {if(I==0) return CutinBrushes.IsEmpty() ? nullptr:CutinBrushes.Last().Get();const int Speakers[]={0,7,8,11,11,8,13,10,8,1,2,8};return HistoricalPortraitBrush(Speakers[I]);})
                  .ColorAndOpacity_Lambda([Read]{return FLinearColor(1,1,1,Read().bCurrent || Read().bCompleted ? 1.f:.4f);})]]
               + SHorizontalBox::Slot().FillWidth(1).Padding(8,0).VAlign(VAlign_Center)[Label([Read]{return Read().Title.Replace(TEXT("　"),TEXT("\n"));},20,Gold)]]
            + SVerticalBox::Slot().AutoHeight().Padding(0,0,0,18)[Label([Read]{auto P=Read();return P.bCurrent ? FString(TEXT("◆ いまの局面")):P.bCompleted ? FString(P.bWon ? TEXT("✓ 戦果を継いだ"):TEXT("◇ 結果を継いだ")):FString(TEXT("― この先の旅路"));},15,FLinearColor(.72f,.88f,.78f))]
            + SVerticalBox::Slot().AutoHeight()[Label([Read]{return Read().Purpose;},17)]
            + SVerticalBox::Slot().AutoHeight().Padding(0,22,0,12)[Label([Read]{return Read().Outcome;},16,Gold)]
            + SVerticalBox::Slot().AutoHeight()[Label([Read]{return Read().Memory;},15)]]];
    }
    Content->AddSlot().FillHeight(1)[List];
    Content->AddSlot().AutoHeight().Padding(0,18,0,0)[Label([]{return TEXT("史実を背景にした本作の軍師の旅路。閲覧中は一時停止。ここで戦果や物資は変わらない。");},13,Gold)];
    auto Panel=SNew(STacticalChrome).Padding(24).Accent(FLinearColor(.70f,.48f,.20f))
      .Visibility_Lambda([this]{return bCampaignChronicleOpen ? EVisibility::Visible:EVisibility::Collapsed;})[Content];
    Canvas->AddSlot().Position(FVector2D::ZeroVector).Size(FVector2D(1600,900))[Shade];
    Canvas->AddSlot().Position(FVector2D(50,90)).Size(FVector2D(1500,720))[Panel];InputPanels.Add(Shade);InputPanels.Add(Panel);
}
