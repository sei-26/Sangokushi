#include "TacticalChainDeskMap.h"
#include "TacticalStyle.h"
#include "HexGrid.hpp"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace
{
    constexpr float Pitch=98;
    FVector2f DeskPoint(int Tile,int Start,FVector2D Size)
    {
        const auto A=hexgrid::Center(Tile%frontline::Width,Tile/frontline::Width);
        const auto B=hexgrid::Center(Start%frontline::Width,Start/frontline::Width);
        return FVector2f(Size*.5)+FVector2f(A.first-B.first,A.second-B.second)*Pitch;
    }
}
FReply SChainDeskMap::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    const auto* D=Read();
    if(!D || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Handled();
    const auto Mouse=FVector2f(G.AbsoluteToLocal(E.GetScreenSpacePosition()));
    for(int A=0;A<3;++A) if(D->Plan.Tile[A]>=0 &&
        (DeskPoint(D->Plan.Tile[A],D->Start,G.GetLocalSize())-Mouse).Size()<44)
    {
        const int Index=D->Options.IndexOfByPredicate([A](const FChainDesk::FOption& O)
            {return O.Order.army==A && !frontline::TacticChain::Definition(O.Order.tactic).unique;});
        if(Index>=0) Pick(Index);
        break;
    }
    return FReply::Handled();
}
int32 SChainDeskMap::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 Layer,const FWidgetStyle&,bool) const
{
    const auto* D=Read();if(!D) return Layer;
    using frontline::Terrain;
    const auto& P=D->Display();
    const double Now=FPlatformTime::Seconds();
    const float Pulse=.5f+.5f*FMath::Sin(float(FMath::Fmod(Now,2.)*PI));
    const float Burst=FMath::Clamp(float((Now-D->LastAdded)*1.75),0.f,1.f);
    const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    const auto Gold=FLinearColor(1.f,.71f,.28f),Jade=FLinearColor(.31f,1.f,.86f),Vermilion=FLinearColor(1.f,.52f,.32f);
    const auto Black=FLinearColor(.012f,.022f,.032f);
    auto Point=[&](int Tile){return DeskPoint(Tile,D->Start,G.GetLocalSize());};
    auto Line=[&](TArray<FVector2f> Points,FLinearColor C,float W,int Z)
    { FSlateDrawElement::MakeLines(E,Layer+Z,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::None,C,true,W); };
    auto Box=[&](FVector2f Pos,FVector2f Size,FLinearColor C,int Z)
    { FSlateDrawElement::MakeBox(E,Layer+Z,G.ToPaintGeometry(Size,FSlateLayoutTransform(Pos-Size*.5f)),White,ESlateDrawEffect::None,C); };
    auto Text=[&](FString S,FVector2f Pos,FLinearColor C,int Font,int Z)
    {
        const float W=S.Len()*Font*.65f;
        FSlateDrawElement::MakeText(E,Layer+Z,G.ToPaintGeometry(FVector2f(160,40),FSlateLayoutTransform(Pos-FVector2f(W,Font*.87f))),
            S,gunyustyle::Font(Font,true),ESlateDrawEffect::None,C);
    };
    Box(FVector2f(G.GetLocalSize()*.5),FVector2f(G.GetLocalSize()),Black,0);
    TArray<FSlateVertex> V;TArray<SlateIndex> I;
    const auto Matrix=G.GetAccumulatedRenderTransform();
    auto Add=[&](FVector2f Q,FLinearColor Color)
    {V.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Matrix,Q,FVector2f(.5f),Color.ToFColor(true)));};
    auto Tri=[&](FVector2f A,FVector2f B,FVector2f C,FLinearColor Color)
    {
        const SlateIndex First=V.Num();
        Add(A,Color);Add(B,Color);Add(C,Color);
        I.Add(First);I.Add(First+1);I.Add(First+2);
    };
    for(const auto& Cell:D->Cells)
    {
        const auto C=Point(Cell.Tile);const auto T=Cell.Ground;
        const bool Enemy=Cell.Tile==P.Enemy;
        const bool Ready=D->Options.ContainsByPredicate([&](const FChainDesk::FOption& O)
            {return P.Tile[O.Order.army]==Cell.Tile && (!(P.Used&(1<<O.Order.army)) || (D->Orders.size()==3 && D->Hover<0)) && !frontline::TacticChain::Definition(O.Order.tactic).unique;});
        FRandomStream Rand(1400+Cell.Tile);
        FLinearColor Base(.077f,.112f,.086f);
        if(T==Terrain::Forest) Base=FLinearColor(.022f,.088f,.072f);
        if(T==Terrain::River) Base=FLinearColor(.024f,.087f,.17f);
        if(T==Terrain::Mountain) Base=FLinearColor(.095f,.094f,.11f);
        if(T==Terrain::Bridge) Base=FLinearColor(.23f,.135f,.052f);
        const float Shade=Rand.FRandRange(.78f,1.1f);
        Base=Base*FLinearColor(Shade,Shade,Shade);
        if(Enemy) Base=FLinearColor(.43f,.058f,.027f);
        else if(Ready) Base=FLinearColor(.017f,.19f+Pulse*.055f,.174f);
        const SlateIndex First=V.Num();
        Add(C,Base*FLinearColor(1.24f,1.24f,1.22f));TArray<FVector2f> Edge;
        for(int K=0;K<6;++K)
        {
            const float A=FMath::DegreesToRadians(30.f+K*60.f);
            const auto Q=C+FVector2f(FMath::Cos(A),FMath::Sin(A))*(Pitch*.55f);
            const float Light=.79f-.32f*FMath::Sin(A);
            Add(Q,Base*FLinearColor(Light,Light,Light));Edge.Add(Q);
            I.Add(First);I.Add(First+1+K);I.Add(First+1+(K+1)%6);
        }
        const auto FirstPoint=Edge[0];Edge.Add(FirstPoint);
        if(Enemy || Ready)
            Line(Edge,Enemy ? FLinearColor(1,.18f,.06f,.26f):FLinearColor(.08f,1,.72f,.18f),9+Pulse*5,2);
        Line(MoveTemp(Edge),Enemy ? Vermilion:Ready ? Jade:FLinearColor(.25f,.31f,.28f,.42f),Enemy || Ready ? 2.8f:1.f,3);
        bool Occupied=Enemy || Cell.Tile==D->Start;
        for(int A=0;A<3;++A) Occupied|=Cell.Tile==P.Tile[A];
        if(Occupied) continue;
        if(T==Terrain::Forest || T==Terrain::Mountain)
        {
            const bool Mountain=T==Terrain::Mountain;
            for(int K=0;K<(Mountain ? 2:7);++K)
            {
                const float X=Mountain ? K*26.f-14:((K%3)-1)*21.f+Rand.FRandRange(-5.f,5.f);
                const auto B=C+FVector2f(K==6 ? 3.f:X,Mountain ? 7.f+K*12.f:-10.f+(K/3)*18.f+Rand.FRandRange(-4.f,4.f));
                const float H=Mountain ? (K ? 41.f:49.f):Rand.FRandRange(19.f,32.f);
                const float W=Mountain ? 25.f:10.f;
                Tri(B+FVector2f(-W,0),B+FVector2f(W,-2),B+FVector2f(W+5,8),Black);
                for(int Tier=0;Tier<(Mountain ? 1:3);++Tier)
                {
                    const auto Q=B-FVector2f(0,H*.23f*Tier);
                    const auto Peak=Q-FVector2f(2,Mountain ? H:H*.55f);
                    const float R=W-Tier*1.9f;
                    Tri(Peak,Q-FVector2f(R,1),Q+FVector2f(1,1),Mountain ? FLinearColor(.34f,.32f,.26f):FLinearColor(.089f,.245f+Tier*.041f,.133f));
                    Tri(Peak,Q,Q+FVector2f(R,-1),Mountain ? FLinearColor(.12f,.125f,.14f):FLinearColor(.012f,.071f,.051f));
                }
            }
        }
        else if(T==Terrain::River || T==Terrain::Bridge)
        {
            for(int K=-2;K<=2;++K)
            {
                const auto Q=C+FVector2f(0,K*11);
                Line({Q-FVector2f(25,0),Q-FVector2f(9,4),Q+FVector2f(7,3),Q+FVector2f(25,0)},FLinearColor(.27f,.62f,.78f,.6f),2,3);
            }
            if(T==Terrain::Bridge) Text(TEXT("橋"),C,Gold,18,4);
        }
        else for(int K=0;K<8;++K)
        {
            const auto Q=C+FVector2f(Rand.FRandRange(-32,32),Rand.FRandRange(-29,29));
            Tri(Q+FVector2f(-4,0),Q+FVector2f(4,0),Q+FVector2f(7,-2),FLinearColor(.155f,.182f,.096f));
        }
    }
    if(V.Num()) FSlateDrawElement::MakeCustomVerts(E,Layer+1,FSlateApplication::Get().GetRenderer()->GetResourceHandle(*White),V,I,nullptr,0,0);
    auto Arrow=[&](int From,int To,FLinearColor Tint)
    {
        const auto A=Point(From),B=Point(To),Dir=(B-A).GetSafeNormal(),Side=FVector2f(-Dir.Y,Dir.X);
        const auto Tip=B-Dir*32+Side*9;
        const auto Tail=A+Dir*30+Side*9;
        Line({Tail,Tip},Black,10,4);Line({Tail,Tip},Tint,5,5);
        Line({Tip-Dir*12+Side*7,Tip,Tip-Dir*12-Side*7},Tint,5,6);
    };
    for(int K=1;K<P.Route.Num();++K) Arrow(P.Route[K-1],P.Route[K],Gold);
    if(P.PinActor>=0)
    {
        const auto Dir=(Point(P.Enemy)-Point(P.Tile[P.PinActor])).GetSafeNormal();
        const FVector2f Side(-Dir.Y,Dir.X);
        const auto Wall=Point(P.Enemy)+Dir*49;
        Line({Wall-Side*28,Wall+Side*28},Black,11,5);
        Line({Wall-Side*28,Wall+Side*28},Gold,5,6);
        Line({Wall-Side*24+Dir*10,Wall+Side*24+Dir*10},Gold,3,6);
    }
    if(P.Route.Num()>1 && P.Enemy!=D->Start) Text(TEXT("起点"),Point(D->Start),Gold,13,7);
    for(const auto& O:D->Others) Text(O.Name.Left(4),Point(O.Tile),Vermilion,14,8);
    for(int A=0;A<3;++A) if(P.Tile[A]>=0)
    {
        const auto C=Point(P.Tile[A]);
        const bool Used=(P.Used&(1<<A))!=0;
        const auto Color=Used ? Gold:Jade;
        const auto Frame=C+FVector2f(0,-2);
        Box(Frame,FVector2f(46,48),Color,7);
        if(const auto* Brush=Face(A))
            FSlateDrawElement::MakeBox(E,Layer+8,G.ToPaintGeometry(FVector2f(42,44),FSlateLayoutTransform(Frame-FVector2f(21,22))),
                Brush,ESlateDrawEffect::None,FLinearColor::White);
        Box(C+FVector2f(0,24),FVector2f(54,21),Black,9);
        Text(D->Officer[A],C+FVector2f(0,24),Color,13,10);
        const auto* Option=D->Options.FindByPredicate([&](const FChainDesk::FOption& O)
            {return O.Order.army==A && !frontline::TacticChain::Definition(O.Order.tactic).unique;});
        if(Used || (Option && D->Hover<0))
        {
            const auto StepPos=C-FVector2f(0,32);
            Box(StepPos,FVector2f(54,20),Black,9);
            Text(Option && D->Hover<0 ? Option->Name:FString::Printf(TEXT("第%d手"),P.Number[A]),StepPos,Color,12,10);
        }
    }
    const auto Target=Point(P.Enemy);
    if(Burst<1.f && !D->Orders.empty())
    {
        for(int K=0;K<18;++K)
        {
            const float A=K*PI/9.f;
            const FVector2f Dir(FMath::Cos(A),FMath::Sin(A));
            const float R=28+Burst*(K%2 ? 64:100);
            Line({Target+Dir*R,Target+Dir*(R+21*(1-Burst))},FLinearColor(1,.76f,.29f,1-Burst),3,6);
        }
    }
    Box(Target,FVector2f(57,52),Black,10);
    Text(!P.Left ? TEXT("撃破"):P.PinActor>=0 ? TEXT("拘束"):P.Disorder ? TEXT("混乱"):P.Gap ? TEXT("隙"):TEXT("敵"),Target-FVector2f(0,11),Vermilion,15,11);
    Text(FString::FromInt(P.Left),Target+FVector2f(7,12),FLinearColor::White,14,11);
    // The preview never announces a hit. Only the selected combo multiplier
    // and predicted losses appear on the planning board.
    const int Count=P.Lines.Num();
    if(Count>0)
    {
        const auto Accent=Count>=3 ? Gold:Count==2 ? Jade:FLinearColor(.77f,.89f,1.f);
        const FVector2f Corner(G.GetLocalSize().X-127,62);
        const float Pop=1-FMath::SmoothStep(.05f,.56f,Burst);
        const auto Under=FLinearColor(.012f,.024f,.043f,.97f);
        for(int K=0;K<6;++K)
        {
            auto Q=Corner+FVector2f(K*4.f-12,K*15.f-38);
            Line({Q-FVector2f(101+(K%3)*9,0),Q+FVector2f(116,-3)},Under,19,12);
        }
        Line({Corner+FVector2f(-94,48),Corner+FVector2f(123,43)},Accent,3,13);
        for(int K=0;K<4;++K)
        {
            const auto Q=Corner+FVector2f(-91+K*21,-28);
            Line({Q+FVector2f(-3,7),Q+FVector2f(5,-8)},K<Count ? Accent:FLinearColor(.14f,.19f,.21f),14,13);
        }
        Text((D->Hover>=0 ? FString::Printf(TEXT("予測 %d手"),Count):FString::Printf(TEXT("第%d手"),Count)),Corner+FVector2f(40,-27),Accent,15,14);
        Text(FString::Printf(TEXT("火力 %d％"),frontline::TacticChain::ComboPercent(Count)),
            Corner+FVector2f(19,11),Accent,27+int(4*Pop),14);
    }
    return Layer+14;
}
