#include "TacticalChainFinish.h"
#include "TacticalRankBreak.h"

bool gunyufinish::SmokeTest(const TArray<FBattleBeat>& Beats)
{
    const auto End=Read(Beats);
    if(Beats.Num()!=3 || End.Kind!=EResult::Defeated || End.Loss!=Beats[0].Before[3].Troops) return false;
    const auto& B=Beats[2];
    auto Enemy=B.After[3];Enemy.Loss=B.Before[3].Troops;
    const auto Break=gunyubreak::Read(&B,Enemy,.75f);
    if(!Break.Active() || !Break.bRouted || gunyubreak::Read(&B,Enemy,.47f).Active() ||
        gunyubreak::Read(&B,Enemy,1.f).Active() || gunyubreak::Read(&B,B.After[0],.75f).Active()) return false;
    const auto Left=Break.Offset(FVector::ZeroVector,0,1);
    const auto Right=Break.Offset(FVector::ZeroVector,1,1);
    const FVector Side(-Break.Away.Y,Break.Away.X,0);
    if(Left.Dot(Side)>=0 || Right.Dot(Side)<=0 || Left.Dot(Break.Away)<=0) return false;
    auto Pair=Beats;Pair.Pop();
    const auto& Mid=Pair.Last();
    Enemy=Mid.After[3];Enemy.Loss=Mid.Before[3].Troops-Enemy.Troops;
    const auto Rally=gunyubreak::Read(&Mid,Enemy,.75f);
    if(!Rally.Active() || Rally.bRouted || Rally.Offset(FVector::ZeroVector,1,.5f).IsNearlyZero() ||
        !Rally.Offset(FVector::ZeroVector,1,1).IsNearlyZero()) return false;
    const auto Lines=Exchange(Pair,Read(Pair));
    if(Lines.Actor!=1 || Lines.ReplyActor!=0 || Lines.Reply.IsEmpty()) return false;
    for(int Case=0;Case<7;++Case)
    {
        auto Trial=Pair;
        switch(Case)
        {
        case 0:Trial.Pop();break;
        case 1:Trial.Last().Kind=EBattleCue::Stop;break;
        case 2:Trial.Last().Target=4;break;
        case 3:Trial.Last().After[3].Id=-1;break;
        case 4:Trial.Last().SupportGoal=0;break;
        case 5:Trial.Last().Actor=Trial[0].Actor;break;
        case 6:++Trial.Last().Before[3].Troops;break;
        }
        if(Read(Trial).Kind!=EResult::None) return false;
    }
    return true;
}
