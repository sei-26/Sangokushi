#include "TacticalTrial.h"
#include "TacticalChrome.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
namespace
{
    using FReadSegments=TFunction<TArray<gunyumaplabel::FLeader>()>;
    class SMapLabelLeaders : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SMapLabelLeaders) {} SLATE_ARGUMENT(FReadSegments,Segments) SLATE_END_ARGS()
        void Construct(const FArguments& Args) { Segments=Args._Segments;SetCanTick(false); }
        FVector2D ComputeDesiredSize(float) const override { return gunyulayout::LabelSize; }
        int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle&,bool) const override
        {
            for(const auto& Line:Segments())
            {
                const FVector2f From(Line.From-gunyulayout::LabelOrigin),To(Line.To-gunyulayout::LabelOrigin);
                const TArray<FVector2f> Points{From,To};
                FSlateDrawElement::MakeLines(E,Layer,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,FLinearColor(.005f,.012f,.015f,.85f),true,Line.Width+2.f);
                FSlateDrawElement::MakeLines(E,Layer+1,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,Line.Color,true,Line.Width);
                if(Line.Army>=0 && Line.Width>=2.5f)
                {
                    // Open corners keep the formation visible while tracing it back to its card.
                    for(float X:{-1.f,1.f}) for(float Y:{-1.f,1.f})
                    {
                        const TArray<FVector2f> Corner{From+FVector2f(10*X,17*Y),From+FVector2f(22*X,17*Y),From+FVector2f(22*X,7*Y)};
                        FSlateDrawElement::MakeLines(E,Layer+2,G.ToPaintGeometry(),Corner,ESlateDrawEffect::None,FLinearColor(.008f,.01f,.01f,.95f),true,5.f);
                        FSlateDrawElement::MakeLines(E,Layer+3,G.ToPaintGeometry(),Corner,ESlateDrawEffect::None,Line.Color,true,2.5f);
                    }
                }
                const TArray<FVector2f> Marker{From+FVector2f(0,-3),From+FVector2f(3,0),From+FVector2f(0,3),From+FVector2f(-3,0),From+FVector2f(0,-3)};
                FSlateDrawElement::MakeLines(E,Layer+2,G.ToPaintGeometry(),Marker,ESlateDrawEffect::None,Line.Color,true,1.2f);
            }
            return Layer+3;
        }
    private: FReadSegments Segments;
    };
}
TSharedRef<SWidget> ATacticalController::MapLabelLeaderOverlay()
{
    auto View=SNew(SMapLabelLeaders).Visibility(EVisibility::HitTestInvisible).Clipping(EWidgetClipping::ClipToBounds)
        .Segments([this]
        {
            if(LabelLayoutFrame!=GFrameCounter) LayoutMapLabels();
            if(bSaveMenuOpen || bBattleLogOpen || bMarchPlanOpen) return TArray<gunyumaplabel::FLeader>{};
            auto Lines=MapLabelLeaders;
            if(Field->IsPlaying()) return Lines;
            const int Hover=PointedUnit();
            const auto& H=Field->Presentation();
            const int Emphasis=Hover>=0 ? Hover:H.Selected;
            const auto* Preview=Hover<0 && !bEpisodeOpen && !bTacticPickerOpen && !bCampaignChronicleOpen &&
                H.BattleChoiceVersion==HoveredBattleChoiceVersion && H.BattleChoices.IsValidIndex(HoveredBattleChoice) &&
                !H.BattleChoices[HoveredBattleChoice].Attackers.IsEmpty() ? &H.BattleChoices[HoveredBattleChoice]:nullptr;
            for(auto& Line:Lines)
            {
                if(Line.Army<0) continue;
                if(Preview)
                {
                    if(Preview->Attackers.Contains(Line.Army) || Preview->Target==Line.Army)
                    {
                        Line.Width=2.7f;
                        Line.Color=Line.Army==Preview->Target ? FLinearColor(1.f,.65f,.29f):FLinearColor(.43f,1.f,.93f);
                    }
                    else Line.Color.A=.35f;
                }
                else if(Line.Army==Emphasis)
                {
                    Line.Width=2.7f;
                    Line.Color=Hover>=0 ? FLinearColor(.43f,1.f,.93f):FLinearColor(1.f,.81f,.35f);
                }
                else if(Hover>=0) Line.Color.A=.35f;
            }
            return Lines;
        });
    View->ForceVolatile(true);return View;
}
