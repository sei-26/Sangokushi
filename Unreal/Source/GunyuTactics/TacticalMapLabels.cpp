#include "TacticalTrial.h"
#include "HexGrid.hpp"
#include "JourneyGrandBattle.hpp"
#include "WorldLayout.hpp"
#include "TacticalWidgets.h"
#include "TacticalTargetVisual.h"
#include "TacticalActionFocus.h"
#include "TacticalMapLabelLayout.h"
#include "TacticalMarchRead.h"
#include "TacticalBattleResponse.h"
#include "TacticalMissionSignals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
using namespace gunyuui;
FString ATacticalController::GoalDutyStatus(int Index) const
{
    if(Index>=3) return {};
    const auto& H=Field->Presentation();
    const int Tile=Index==0 ? H.GoalTile:Index==1 ? H.SecondGoalTile:SelectedDutyTile();
    const bool Duty=Tile>=0 && Tile==SelectedDutyTile() && Tile==H.DutyProgress.Tile;
    if(!Field->IsPlaying() && !bBattleLogOpen && !bMarchPlanOpen)
        if(const auto* Plan=gunyumarch::Selected(H);Plan && Plan->Destination==Tile)
        {
            if(Duty && (H.DutyProgress.bTraffic || H.DutyProgress.InspectTile>=0)) return H.DutyProgress.Caption;
            return gunyumarch::Endpoint(H);
        }
    return Duty ? H.DutyProgress.Caption:FString();
}

FVector2D ATacticalController::GoalLabelSize(int Index) const
{
    if(Index>=gunyumarch::FirstMarker) return gunyumarch::MarkerSize(Field->Presentation(),Index-gunyumarch::FirstMarker);
    auto Size=gunyumaplabel::GoalSize(Index,!Field->Presentation().Defenses.IsEmpty());
    const auto& H=Field->Presentation();
    if(Index<2 && H.bGrandBattle) Size=FVector2D(200,34);
    if(!GoalDutyStatus(Index).IsEmpty()) { Size.X=FMath::Max(Size.X,192.);Size.Y+=18; }
    return Size;
}

FVector2D ATacticalController::UnitLabelSize(int Index) const
{
    // Width stays fixed, so the Slate prepass can wrap names consistently.
    // The content includes the visible status, action progress and actual loss.
    const auto Widget=UnitLabelContents.IsValidIndex(Index) ? UnitLabelContents[Index]:nullptr;
    const float Desired=Widget.IsValid() ? Widget->GetDesiredSize().Y+2.f:86.f;
    const auto& Units=Field->VisualUnits();
    const bool Loss=Units.IsValidIndex(Index) && Units[Index].Loss>0;
    return FVector2D(132,FMath::Clamp(Desired>3 ? Desired:86.f,Loss ? 84.f:54.f,124.f));
}

void ATacticalController::BuildMapLabels(TSharedRef<SCanvas> Canvas)
{
    UnitLabelContents.SetNum(frontline::GrandBattleArmyCount);
    MapUnitCards.SetNum(frontline::GrandBattleArmyCount);
    for (int Index = 0; Index < 7; ++Index)
        Canvas->AddSlot().Position_Lambda([this,Index] { return GoalLabelPosition(Index); })
        .Size_Lambda([this,Index] { return GoalLabelSize(Index); })
        [SNew(SBorder).Visibility(EVisibility::HitTestInvisible).Clipping(EWidgetClipping::ClipToBounds).Padding(FMargin(8, 4))
         .BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor_Lambda([this,Index]
          {
              if(Index<2)
              {
                  const auto Mark=Field->ReadMissionSignals().Wings[Index];
                  if(Mark.Weight>.03f)
                  {
                      const auto Tint=gunyumission::SignalColor(Mark.Kind)*.18f;
                      return FLinearColor(Tint.R,Tint.G,Tint.B,.97f);
                  }
              }
              if(Index>=4 || (Index==0 && Field->Presentation().bPortOpening)) return FLinearColor(.025f,.15f,.13f,.96f);
              return FLinearColor(.07f,.055f,.02f,.94f);
          })
         [SNew(SVerticalBox)
          + SVerticalBox::Slot().AutoHeight()[Label([this,Index]
          {
              const auto& H=Field->Presentation();
              if(Index>=5) return H.Crossings[Index-5].Caption;
              if(Index==2 || Index==4)
                  for(int Bridge=0;Bridge<2;++Bridge)
                      if(H.Crossings[Bridge].Tile>=0 && H.Crossings[Bridge].Tile==(Index==4 ? H.OpeningOrder.Tile:SelectedDutyTile()))
                          return FString(Bridge==0 ? TEXT("北橋 ／ "):TEXT("南橋 ／ "))+
                              (Index==4 ? H.OpeningOrder.Name+TEXT("の目印"):FString(TEXT("軍議の担当地点")));
              if(Index==4) return TEXT("◆ ")+H.OpeningOrder.Name+TEXT("の目印");
              if(Index==3) return FString(TEXT("◆ 行軍が重なる地点"));
              if(Index==0 && H.bPortOpening) return FString(TEXT("◆ 占領の好機"));
              return Index==2 ? FString(TEXT("◆ 軍議の担当地点")):TEXT("◆ ")+(Index==0 ? H.GoalLabel:H.SecondGoalLabel);
          },13,Index>=4 ? FLinearColor(.72f,.98f,.90f):Gold)]
          + SVerticalBox::Slot().AutoHeight()[SNew(SVerticalBox)
             .Visibility_Lambda([this,Index] { return Field->Presentation().Defenses.IsValidIndex(Index) ? EVisibility::HitTestInvisible:EVisibility::Collapsed; })
             + SVerticalBox::Slot().AutoHeight()[Label([this,Index]
              {
                  if(Index<2)
                  {
                      const auto Mark=Field->ReadMissionSignals().Wings[Index];
                      const auto& Units=Field->VisualUnits();
                      if(Mark.Weight>.03f)
                      {
                          if(Mark.Kind==gunyumission::ESignal::WingLost) return FString(TEXT("守備が途切れた"));
                          if(Units.IsValidIndex(Mark.Actor)) return TEXT("守備成立 ／ ")+Units[Mark.Actor].Name+TEXT("隊");
                      }
                  }
                  const auto& D=Field->Presentation().Defenses;
                  return D.IsValidIndex(Index) ? D[Index].Current:FString();
              },11)]
             + SVerticalBox::Slot().AutoHeight()[Label([this,Index]
              {
                  if(Index<2)
                  {
                      const auto Mark=Field->ReadMissionSignals().Wings[Index];
                      if(Mark.Weight>.03f) return FString();
                  }
                  const auto& D=Field->Presentation().Defenses;
                  return D.IsValidIndex(Index) ? D[Index].Last:FString();
              },11,Gold)]]
          + SVerticalBox::Slot().AutoHeight()[SNew(SBox)
             .Visibility_Lambda([this,Index] { return GoalDutyStatus(Index).IsEmpty() ? EVisibility::Collapsed:EVisibility::HitTestInvisible; })
             [Label([this,Index] { return GoalDutyStatus(Index); },11,FLinearColor(.68f,.86f,.79f))]]]];
    for (int Index = 0; Index < frontline::GrandBattleArmyCount; ++Index)
    {
        auto Contents=SNew(SVerticalBox).Visibility(EVisibility::HitTestInvisible)
          + SVerticalBox::Slot().AutoHeight()
          [ SNew(SBorder).Padding(FMargin(4, 2)).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
            .BorderBackgroundColor_Lambda([this, Index]
            {
                if(Field->Presentation().Selected==Index) return FLinearColor(.22f,.12f,.02f,.98f);
                return Field->VisualUnits().IsValidIndex(Index) && Field->VisualUnits()[Index].bEnemy ? FLinearColor(.14f, .04f, .025f, .96f) : FLinearColor(.025f, .065f, .065f, .96f);
            })
            [SNew(SHorizontalBox)
              + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility(Index < 3 ? EVisibility::HitTestInvisible : EVisibility::Collapsed)[PortraitWidget([Index] { return Index; }, 28, 32)]]
              + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).WidthOverride(28).HeightOverride(28)
                .Visibility_Lambda([this,Index] { const auto& U=Field->VisualUnits();return U.IsValidIndex(Index) &&
                    HistoricalPortraitBrush(U[Index].HistoricalSpeaker) ? EVisibility::HitTestInvisible:EVisibility::Collapsed; })
                [SNew(SImage).Image_Lambda([this,Index] { const auto& U=Field->VisualUnits();return U.IsValidIndex(Index) ?
                    HistoricalPortraitBrush(U[Index].HistoricalSpeaker):nullptr; })]]
              + SHorizontalBox::Slot().FillWidth(1).Padding(3, 0)
                [SNew(SVerticalBox)
                 + SVerticalBox::Slot().AutoHeight()[SNew(SScaleBox).Stretch(EStretch::ScaleToFitX).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
                     [SNew(STextBlock).Font(gunyustyle::Font(13)).ColorAndOpacity(Gold).Text_Lambda([this,Index]
                     {
                         const auto& Units=Field->VisualUnits();
                         if(!Units.IsValidIndex(Index)) return FText::GetEmpty();
                         const FString Name=Units[Index].Name.Replace(TEXT("の"),TEXT(""));
                         return FText::FromString(Index<3 ? FString::Printf(TEXT("%d  %s"),Index+1,*Name):Name);
                     })]]
                 + SVerticalBox::Slot().AutoHeight()[Label([this, Index]
                 {
                     const auto& Units=Field->VisualUnits();
                     return Units.IsValidIndex(Index) ? FString::Printf(TEXT("%s %d"),Units[Index].bTransport ? TEXT("護衛"):TEXT("兵"),Units[Index].Troops):FString();
                 },11)] ] ] ]
          + SVerticalBox::Slot().AutoHeight()[SNew(SBox)
             .Visibility_Lambda([this,Index]
             { const auto& O=Field->Presentation().Officers;return Index<3 && O.IsValidIndex(Index) && !O[Index].DutyBadge.IsEmpty() ? EVisibility::HitTestInvisible:EVisibility::Collapsed; })
             [Label([this,Index]
             { const auto& O=Field->Presentation().Officers;return O.IsValidIndex(Index) ? O[Index].DutyBadge:FString(); },11,Gold)]]
          + SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(3)
             [SNew(SProgressBar).Style(&ProgressStyle()).Percent_Lambda([this,Index] { const auto& U=Field->VisualUnits();return U.IsValidIndex(Index) ? FMath::Clamp(U[Index].Morale/100.f,0.f,1.f):0.f; }).FillColorAndOpacity_Lambda([this,Index] { const auto& U=Field->VisualUnits();return FSlateColor(U.IsValidIndex(Index) && U[Index].bEnemy ? FLinearColor(.9f,.35f,.18f) : FLinearColor(.31f,.71f,.62f)); })]]
          + SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Regular",11))
             .Text_Lambda([this,Index] { return FText::FromString(UnitChainNumber(Index)+UnitMapStatus(Index)); })
             .ColorAndOpacity_Lambda([this,Index]
             {
                 if(Index==5)
                 {
                     const auto Cart=Field->ReadMissionSignals().Cart;
                     if(Cart.Weight>.03f) return FSlateColor(gunyumission::SignalColor(Cart.Kind));
                 }
                 if(const auto* Read=gunyutargetui::Find(Field->Presentation(),Index)) return FSlateColor(gunyutargetui::Color(*Read));
                 return FSlateColor(Field->IsPlaying() ? Field->ReadUnitActivity(Index).Color:FLinearColor(.75f,.91f,.75f));
             })]
          + SVerticalBox::Slot().AutoHeight()[SNew(SBox).HeightOverride(2)
             .Visibility_Lambda([this,Index] { return Field->IsPlaying() && Field->ReadUnitActivity(Index).bActive ? EVisibility::HitTestInvisible:EVisibility::Collapsed; })
             [SNew(SProgressBar).Style(&ProgressStyle()).Percent_Lambda([this,Index] { return Field->ReadUnitActivity(Index).Progress; })
              .FillColorAndOpacity_Lambda([this,Index] { return FSlateColor(Field->ReadUnitActivity(Index).Color); })]]
          + SVerticalBox::Slot().AutoHeight()[SNew(SBox).Visibility_Lambda([this,Index]
            { const auto& U=Field->VisualUnits();return U.IsValidIndex(Index) && U[Index].Loss>0 ? EVisibility::HitTestInvisible:EVisibility::Collapsed; })
            [Label([this, Index] { return Field->VisualUnits().IsValidIndex(Index) && Field->VisualUnits()[Index].Loss > 0 ? FString::Printf(TEXT("−%d"), Field->VisualUnits()[Index].Loss) : FString(); }, 21, FLinearColor(1.f, .35f, .15f))]];
        UnitLabelContents[Index]=Contents;
        auto Plate=SNew(SBorder).Padding(1).BorderImage_Lambda([this,Index]
            { const auto& U=Field->VisualUnits();const auto& H=Field->Presentation();return FCoreStyle::Get().GetBrush(H.Selected==Index || PointedUnit()==Index || (U.IsValidIndex(Index) && gunyutargetui::MapTargetSelected(H,U[Index])) ? "WhiteBrush":"NoBrush"); })
            .BorderBackgroundColor_Lambda([this,Index]
            {
                if(PointedUnit()==Index) return FLinearColor(.43f,1.f,.93f);
                const auto* Read=gunyutargetui::Find(Field->Presentation(),Index);
                return Read ? gunyutargetui::Color(*Read):Field->Presentation().Selected==Index ? Gold:FLinearColor(.98f,.48f,.31f);
            })
            .ColorAndOpacity_Lambda([this,Index]
            {
                const auto A=Field->ReadActionFocus();
                const bool Passive=bTacticCinema && Field->ReadTacticCinema().bVisible && A.bActive && A.bHasTarget && Index!=A.Actor && Index!=A.Target;
                return FLinearColor(1,1,1,Passive ? 1-FMath::SmoothStep(0.f,.20f,A.Weight):1.f);
            })
            .ToolTipText_Lambda([this,Index]
            {
                const auto& H=Field->Presentation();
                const auto* Read=gunyutargetui::Find(H,Index);
                FString Detail=Read ? H.SelectedTacticName+TEXT("\n")+Read->Detail:FString();
                if(!bDetailedBattle && !Field->IsPlaying() && H.OfficerReply.Target==Index && !H.BattleChoices.IsEmpty())
                {
                    const auto& Card=H.BattleChoices[0];
                    Detail=Card.Officers+TEXT("の「")+Card.Techniques+TEXT("」は右の「単独」で発動。")+
                        (Detail.IsEmpty() ? FString():TEXT("\n選択中の戦法　")+Detail);
                }
                const auto& Units=Field->VisualUnits();
                if(!Units.IsValidIndex(Index) || Units[Index].Id<0) return FText::GetEmpty();
                if(Index<3 && H.Officers.IsValidIndex(Index)) Detail+=(Detail.IsEmpty() ? TEXT(""):TEXT("\n"))+H.Officers[Index].Duty;
                if(!Field->IsPlaying())
                {
                    const FString Tip=Index<3 ? TEXT("クリックでこの隊を選択"):
                        Units[Index].bEnemy ? TEXT("左クリックで敵の情報を見る"):
                        TEXT("クリックでこの隊の位置を見る");
                    Detail=Tip+(Detail.IsEmpty() ? FString():TEXT("\n")+Detail);
                }
                return FText::FromString(Detail);
            })
            .Cursor(EMouseCursor::Hand)
            .Visibility_Lambda([this,Index]
            { const auto& U=Field->VisualUnits();return U.IsValidIndex(Index) && U[Index].Id>=0 && (U[Index].Troops>0 || Field->IsPlaying()) && !Field->Presentation().Journey.bVisible ? EVisibility::Visible : EVisibility::Collapsed; })
            .OnMouseButtonDown_Lambda([this,Index](const FGeometry&,const FPointerEvent& Event)
            {
                if(Event.IsMouseButtonDown(EKeys::MiddleMouseButton)) return FReply::Handled();
                if(Event.GetEffectingButton()==EKeys::LeftMouseButton) { SelectMapUnit(Index);return FReply::Handled(); }
                const auto& U=Field->VisualUnits();
                if(Event.GetEffectingButton()==EKeys::RightMouseButton && Field->bRealtimeCommand && U.IsValidIndex(Index) && U[Index].Id>=0 && U[Index].bEnemy && U[Index].Troops>0)
                {
                    const auto Cell=hexgrid::Pick(U[Index].Position.X/200.,U[Index].Position.Y/200.);
                    Field->CommandAt(Cell.first+Cell.second*world::Width);IgnoreMapInputThroughFrame=Frames+1;return FReply::Handled();
                }
                return FReply::Unhandled();
            })[SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.012f,.024f,.026f,.96f))[Contents]];
        MapUnitCards[Index]=Plate;
        InputPanels.Add(Plate);Canvas->AddSlot().Position_Lambda([this,Index] { return LabelPosition(Index); })
            .Size_Lambda([this,Index] { return UnitLabelSize(Index); })[Plate];
    }
}
