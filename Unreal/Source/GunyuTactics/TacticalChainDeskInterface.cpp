#include "TacticalChainDeskMap.h"
#include "TacticalWidgets.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
using namespace gunyuui;

void ATacticalController::OpenChainDesk()
{
    auto Draft=MakeShared<FChainDesk>();
    if(!Draft->Begin(*Field)) return;
    HoveredBattleChoice=-1;ChainDesk=MoveTemp(Draft);
}
void ATacticalController::BuildChainDesk(TSharedRef<SCanvas> Canvas)
{
    auto Read=[this]() -> const FChainDesk& { static const FChainDesk Empty;return ChainDesk ? *ChainDesk:Empty; };
    auto Edit=[this](int Index){if(ChainDesk) ChainDesk->Edit(*Field,Index);};
    const auto Jade=FLinearColor(.49f,.93f,.80f);
    auto Body=SNew(SCanvas);
    auto Put=[&](float X,float Y,float W,float H,TSharedRef<SWidget> Widget)
    {Body->AddSlot().Position(FVector2D(X,Y)).Size(FVector2D(W,H))[Widget];};
    Put(54,28,930,55,Label([Read]{return TEXT("連鎖を組む　／　")+Read().EnemyName;},30,Gold));
    Put(56,81,925,43,Label([Read]{
        const auto& D=Read();
        if(!D.Options.IsValidIndex(D.Hover)) return D.Hint;
        const auto& O=D.Options[D.Hover];return O.Name+TEXT("　／　")+O.Hint;
    },19));
    Put(1030,33,300,45,Label([]{return TEXT("作戦中は時間停止");},17,Jade));
    Put(1320,24,226,50,Button([]{return TEXT("閉じる　Esc");},[this]{ChainDesk.Reset();}));
    auto Map=SNew(SChainDeskMap).Read([this]{return ChainDesk.Get();}).Pick(Edit)
        .Face([this](int A){return FaceBrushes.IsValidIndex(A) ? FaceBrushes[A].Get():nullptr;})
        .Clipping(EWidgetClipping::ClipToBounds);
    Map->ForceVolatile(true);
    Put(54,136,892,542,SNew(STacticalChrome).Padding(5)[Map]);
    Put(58,692,900,35,Label([]{return TEXT("緑の武将を押すと表示中の戦法を追加　／　金の矢印は敵の移動予測");},16,Jade));
    Put(988,84,565,42,Label([Read]{
        const auto& D=Read();return D.Options.IsEmpty() ? FString(TEXT("発動する策を確認")):
            FString::Printf(TEXT("第%d手　誰に任せる？"),D.Plan.Lines.Num()+1);
    },22,Gold));
    for(int A=0;A<3;++A)
    {
        const int Y=136+170*A;
        Put(980,Y,566,158,SNew(STacticalChrome).Padding(1)[SNew(SBox)]);
        Put(1010,Y+12,60,73,PortraitWidget([A]{return A;},60,73));
        Put(1018,Y+88,90,36,Label([Read,A]{return Read().Officer[A];},18,Gold));
        Put(994,Y+122,138,32,Label([Read,A]{return Read().Status[A];},14,Jade));
        Put(1140,Y+29,390,109,SNew(SBox).Visibility_Lambda([Read,A]{
            for(const auto& O:Read().Options) if(O.Order.army==A) return EVisibility::Collapsed;
            return EVisibility::HitTestInvisible;
        })[SNew(SVerticalBox)
           + SVerticalBox::Slot().AutoHeight()[Label([Read,A]{
               const auto& D=Read();const int K=D.Plan.Number[A]-1;
               if(K>=0) return D.Plan.Lines[K];
               if(!D.Plan.Left) return FString(TEXT("次の指示に備える"));
               return D.Status[A]==TEXT("敵に届かない") ? FString(TEXT("敵を隣まで誘い込もう")):FString();
           },19,Gold)]
           + SVerticalBox::Slot().AutoHeight().Padding(0,9)[Label([Read,A]{
               const auto& D=Read();if(D.Plan.Number[A])return D.Plan.Results[A];
               if(D.Status[A]==TEXT("敵に届かない") && D.Find(0,frontline::ChainTactic::Lure)>=0)
                   return FString(TEXT("劉備の「誘導」に触れて位置を確認"));
               return FString();
           },15)]]);
        for(int Slot=0;Slot<4;++Slot)
        {
            auto At=[Read,A,Slot]
            {
                const auto& D=Read();int Count=0;
                for(int I=0;I<D.Options.Num();++I)
                    if(D.Options[I].Order.army==A && Count++==Slot) return I;
                return -1;
            };
            Put(1132+Slot%2*202,Y+10+Slot/2*72,194,66,SNew(SButton)
              .ButtonStyle(&CommandStyle()).IsFocusable(false).ContentPadding(FMargin(7,2)).HAlign(HAlign_Fill)
              .Visibility_Lambda([At]{return At()>=0 ? EVisibility::Visible:EVisibility::Collapsed;})
              .OnHovered_Lambda([this,At]{if(ChainDesk) ChainDesk->Hover=At();})
              .OnUnhovered_Lambda([this,At]{if(ChainDesk && ChainDesk->Hover==At()) ChainDesk->Hover=-1;})
              .OnClicked_Lambda([Edit,At]{const int I=At();if(I>=0) Edit(I);return FReply::Handled();})
              [SNew(SVerticalBox)
               + SVerticalBox::Slot().AutoHeight()[Label([Read,At]{
                   const auto& D=Read();const int I=At();if(I<0) return FString();
                   const auto& O=D.Options[I];const auto& Info=frontline::TacticChain::Definition(O.Order.tactic);
                   return O.Name+FString::Printf(TEXT(" −%d%s"),Info.moraleCost,Info.unique ? TEXT("★"):TEXT(""));
               },15,Gold)]
               + SVerticalBox::Slot().AutoHeight()[Label([Read,At]{
                   const auto& D=Read();const int I=At();return I<0 ? FString():D.Options[I].Effect;
               },15)]]);
        }
    }
    Put(988,651,555,35,Label([]{return TEXT("上段は消費士気　　★ 一戦に一度　　下段は敵兵の減少・効果");},14));
    Put(986,686,540,42,SNew(SBox)
        .Visibility_Lambda([Read]{return Read().Retreats.Num()>1 ? EVisibility::Visible:EVisibility::Collapsed;})
        [Button([Read]{return FString::Printf(TEXT("誘導の退き先を変える　%d / %d"),Read().Retreat+1,Read().Retreats.Num());},
          [Edit]{Edit(FChainDesk::ChangeRetreat);})]);
    for(int K=0;K<3;++K)
    {
        Put(54+300*K,746,290,54,SNew(STacticalChrome).Padding(FMargin(10,9))
          [Label([Read,K]{
              const auto& D=Read();const auto& Lines=D.Display().Lines;
              return FString::Printf(TEXT("%d　%s%s"),K+1,Lines.IsValidIndex(K) ? *Lines[K]:TEXT("―"),
                  Lines.IsValidIndex(K) && !D.Plan.Lines.IsValidIndex(K) ? TEXT("（仮）"):TEXT(""));
          },18,Gold)]);
    }
    Put(56,820,930,58,Label([Read]{
        const auto& D=Read();const auto& P=D.Display();
        return FString::Printf(TEXT("%s　敵兵 %d → %d　／　味方兵 −%d　／　消費士気 %d"),
            D.Hover>=0 ? TEXT("試算"):TEXT("予測"),D.Strength,P.Left,P.Loss,P.Cost);
    },20,Jade));
    auto HasOrder=[Read]{return !Read().Orders.empty();};
    Put(985,757,184,84,Button([]{return TEXT("一手戻す");},[Edit]{Edit(FChainDesk::Undo);},HasOrder,false,18));
    Put(1184,757,362,84,SNew(SButton).ButtonStyle(&CommandStyle()).IsFocusable(false)
        .HAlign(HAlign_Center).VAlign(VAlign_Center).IsEnabled_Lambda(HasOrder)
        .ButtonColorAndOpacity_Lambda([Read]{return FSlateColor(Read().Plan.Lines.Num()==3 ?
            FLinearColor(4.8f,1.9f,.72f):FLinearColor(2.6f,1.8f,1.45f));})
        .OnClicked_Lambda([this]{
            if(ChainDesk) {ChainDesk->Commit(*Field);ChainDesk.Reset();}
            return FReply::Handled();
        })[Label([Read]{
            const auto& D=Read();const int N=D.Plan.Lines.Num();
            return N==0 ? FString(TEXT("戦法を選ぼう")):N==1 ? FString(TEXT("単独で発動")):
                FString::Printf(TEXT("%d連鎖　発動！"),N);
        },24,Gold)]);
    Canvas->AddSlot().Position(FVector2D::ZeroVector).Size(FVector2D(1600,900))
       [SNew(SBorder).Padding(0).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
        .BorderBackgroundColor(FLinearColor(.009f,.018f,.027f,1.f))
        .Visibility_Lambda([this]{return ChainDesk ? EVisibility::Visible:EVisibility::Collapsed;})[Body]];
}
