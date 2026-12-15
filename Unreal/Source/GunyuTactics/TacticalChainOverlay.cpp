#include "TacticalTrial.h"
#include "TacticalChainVisual.h"
#include "TacticalChrome.h"
#include "Widgets/SLeafWidget.h"
#include "Rendering/DrawElements.h"
namespace
{
    struct FPlanLink { FVector2f From,To;FLinearColor Color;bool bSelected=false,bRipple=false; };
    using FReadPlanLinks=TFunction<TArray<FPlanLink>()>;
    class SChainPlanOverlay : public SLeafWidget
    {
    public:
        SLATE_BEGIN_ARGS(SChainPlanOverlay) {} SLATE_ARGUMENT(FReadPlanLinks,Links) SLATE_END_ARGS()
        void Construct(const FArguments& Args) { Links=Args._Links;SetCanTick(false); }
        FVector2D ComputeDesiredSize(float) const override { return gunyulayout::MapSize; }
        int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle&,bool) const override
        {
            for(const auto& L:Links())
            {
                const auto Delta=L.To-L.From;const float Length=Delta.Size();if(Length<(L.bRipple ? 12:40)) continue;
                const auto D=Delta/Length,Side=FVector2f(-D.Y,D.X);
                // Lift the relationship curve off the ground route, with a
                // static dash rhythm: this is a reservation, not an execution.
                auto At=[&](float T) { return FMath::Lerp(L.From+D*(L.bRipple ? 6:24),L.To-D*(L.bRipple ? 8:20),T)+Side*FMath::Sin(T*PI)*(L.bRipple ? 86:24); };
                for(int I=0;I<16;++I)
                {
                    TArray<FVector2f> Points{At(I/16.f),At((I+.55f)/16.f)};
                    FSlateDrawElement::MakeLines(E,Layer,G.ToPaintGeometry(),Points,ESlateDrawEffect::None,FLinearColor(.002f,.009f,.011f,.8f),true,L.bRipple ? 6.f:L.bSelected ? 4.f:3.f);
                    FSlateDrawElement::MakeLines(E,Layer+1,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,L.Color,true,L.bRipple ? 3.f:L.bSelected ? 2.f:1.f);
                }
                const auto Tip=At(1),Direction=(Tip-At(.96f)).GetSafeNormal(),Across=FVector2f(-Direction.Y,Direction.X);
                TArray<FVector2f> Arrow{Tip-Direction*9+Across*5,Tip,Tip-Direction*9-Across*5};
                FSlateDrawElement::MakeLines(E,Layer+2,G.ToPaintGeometry(),MoveTemp(Arrow),ESlateDrawEffect::None,L.Color,true,2.f);
            }
            return Layer+2;
        }
    private:FReadPlanLinks Links;
    };
}
TSharedRef<SWidget> ATacticalController::ChainPlanOverlay()
{
    auto View=SNew(SChainPlanOverlay).Visibility(EVisibility::HitTestInvisible).Clipping(EWidgetClipping::ClipToBounds)
        .Links([this]
        {
            TArray<FPlanLink> Result;const auto& H=Field->Presentation();const auto& U=Field->VisualUnits();
            if(bCapture && Frames==120) UE_LOG(LogTemp,Display,TEXT("GUNYU_MOMENTUM_OVERLAY: hover=%d version=%d/%d cards=%d units=%d blocked=%d/%d/%d"),HoveredBattleChoice,HoveredBattleChoiceVersion,H.BattleChoiceVersion,H.BattleChoices.Num(),U.Num(),!H.bBattle,H.Journey.bVisible,bEpisodeOpen);
            if(!H.bBattle || H.Journey.bVisible || Field->IsPlaying() || bSaveMenuOpen || bBattleLogOpen || bMarchPlanOpen || bTacticPickerOpen || bCampaignChronicleOpen || bEpisodeOpen) return Result;
            auto Landing=[&](int Tile)
            {return MapLabelPosition(Field->SurfaceLocation(Tile)+FVector(0,0,55),FVector2D::ZeroVector);};
            auto Movement=[&](int Start,int End)
            {
                if(Start<0 || End<0 || Start==End) return;
                const auto A=Landing(Start),B=Landing(End);
                if(A.X>-1000 && B.X>-1000) Result.Add({FVector2f(A-gunyulayout::MapOrigin),FVector2f(B-gunyulayout::MapOrigin),FLinearColor(1,.68f,.15f),true});
            };
            for(const auto& O:H.Orders)
            {
                if(!O.bEvaluated) continue;
                if(!U.IsValidIndex(O.Actor) || !U.IsValidIndex(O.Target)) continue;
                const auto& A=U[O.Actor];const auto& T=U[O.Target];
                if(A.Id<0 || T.Id<0 || A.Troops<=0 || T.Troops<=0) continue;
                const auto From=MapLabelPosition(A.Position+FVector(0,0,55),FVector2D::ZeroVector);
                const auto To=O.EnemyFrom>=0 ? Landing(O.EnemyFrom):MapLabelPosition(T.Position+FVector(0,0,55),FVector2D::ZeroVector);
                Movement(O.EnemyFrom,O.EnemyTo);
                if(From.X<-1000 || To.X<-1000) continue;
                const bool Selected=O.Actor==H.Selected;auto Color=gunyuchainui::Color(O);Color.A=Selected ? .95f:.4f;
                Result.Add({FVector2f(From-gunyulayout::MapOrigin),FVector2f(To-gunyulayout::MapOrigin),Color,Selected});
            }
            if(H.BattleChoiceVersion==HoveredBattleChoiceVersion && H.BattleChoices.IsValidIndex(HoveredBattleChoice))
            {
                const auto& Choice=H.BattleChoices[HoveredBattleChoice];
                if(U.IsValidIndex(Choice.Target) && U[Choice.Target].Id==Choice.Target && U[Choice.Target].bEnemy && U[Choice.Target].Troops>0)
                {
                    for(int Step=0;Step<Choice.Attackers.Num();++Step)
                    {
                        const int Actor=Choice.Attackers[Step];
                        if(!Choice.EnemySteps.IsValidIndex(Step)) continue;
                        const auto Path=Choice.EnemySteps[Step];
                        const auto To=Landing(Path.X);
                        Movement(Path.X,Path.Y);
                        if(!U.IsValidIndex(Actor) || U[Actor].Id!=Actor || U[Actor].bEnemy || U[Actor].Troops<=0) continue;
                        const auto From=MapLabelPosition(U[Actor].Position+FVector(0,0,55),FVector2D::ZeroVector);
                        if(From.X>-1000 && To.X>-1000)
                            Result.Add({FVector2f(From-gunyulayout::MapOrigin),FVector2f(To-gunyulayout::MapOrigin),FLinearColor(.32f,1.f,.90f,.98f),true});
                    }
                }
                if(U.IsValidIndex(Choice.Target) && U[Choice.Target].Id==Choice.Target && U[Choice.Target].bEnemy)
                    for(int A=3;A<U.Num() && A<11;++A) if((Choice.MomentumTargets&(1<<A)) && U[A].Id==A && U[A].bEnemy && U[A].Troops>0)
                    {
                        const auto From=MapLabelPosition(U[Choice.Target].Position+FVector(0,0,55),FVector2D::ZeroVector);
                        const auto To=MapLabelPosition(U[A].Position+FVector(0,0,55),FVector2D::ZeroVector);
                        if(bCapture && Frames==120) UE_LOG(LogTemp,Display,TEXT("GUNYU_MOMENTUM_LINK: %d->%d (%.0f,%.0f)-(%.0f,%.0f)"),Choice.Target,A,From.X,From.Y,To.X,To.Y);
                        if(From.X>-1000 && To.X>-1000) Result.Add({FVector2f(From-gunyulayout::MapOrigin),FVector2f(To-gunyulayout::MapOrigin),FLinearColor(1,.71f,.25f,.9f),true,true});
                    }
            }
            return Result;
        });
    View->ForceVolatile(true);return View;
}
