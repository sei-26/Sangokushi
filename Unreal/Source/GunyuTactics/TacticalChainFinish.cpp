#include "TacticalChainFinish.h"
#include "TacticalCinematicStyle.h"
#include "StrategistJourney.hpp"

namespace gunyufinish
{
    FString FResult::Caption() const
    {
        switch(Kind)
        {
        case EResult::Defeated:return TEXT("撃破");
        case EResult::Displaced:return TEXT("押し返し");
        case EResult::Disorder:return TEXT("混乱");
        case EResult::Opening:return TEXT("隙を作った");
        case EResult::Hit:return TEXT("連携成功");
        default:return {};
        }
    }
    FResult Read(const TArray<FBattleBeat>& Beats)
    {
        if(Beats.Num()<2 || Beats.Num()>4) return {};
        const int Target=Beats[0].Target;
        if(Target<3) return {};
        int Actors=0,Loss=0;
        bool Pushed=false;
        for(int I=0;I<Beats.Num();++I)
        {
            const auto& B=Beats[I];
            if(B.Target!=Target || B.Actor<0 || B.Actor>2 || (I<3 && (Actors&(1<<B.Actor))) ||
                (I==3 && (B.Kind!=EBattleCue::Feint || B.Actor==Beats[2].Actor || Beats[2].Kind!=EBattleCue::Breakthrough)) ||
                B.Kind==EBattleCue::Stop || !gunyucinema::IsTactic(B.Kind) ||
                B.ChainStep!=I+1 || B.Combo!=I+1 || B.SupportGoal>=0) return {};
            Actors|=1<<B.Actor;
            for(const auto* U:{&B.Before,&B.After})
                if(!U->IsValidIndex(Target) || (*U)[Target].Id!=Target || !(*U)[Target].bEnemy ||
                    (*U)[B.Actor].Id!=B.Actor || (*U)[B.Actor].bEnemy || (*U)[B.Actor].Troops<=0) return {};
            const auto& A=B.Before[Target];const auto& Z=B.After[Target];
            if(A.Troops<=0 || Z.Troops<0 || Z.Troops>A.Troops ||
                (I>0 && Beats[I-1].After[Target].Troops!=A.Troops)) return {};
            Loss+=A.Troops-Z.Troops;
            Pushed|=B.Kind==EBattleCue::Breakthrough && !A.Position.Equals(Z.Position,1);
        }
        const auto& A=Beats[0].Before[Target];const auto& Z=Beats.Last().After[Target];
        if(Loss<=0) return {};
        return {Z.Troops==0 ? EResult::Defeated:Pushed ? EResult::Displaced:
            !A.bDisordered && Z.bDisordered ? EResult::Disorder:
            !A.bPressured && Z.bPressured ? EResult::Opening:EResult::Hit,Loss};
    }

    bool OpeningVictory(const frontline::StrategistJourney& J)
    {
        using namespace frontline;
        const auto& Chain=J.lastChain;
        if(!J.campaignFlow || !J.shortPrelude || J.mission!=0 || J.stage!=JourneyStage::Debrief ||
            !J.won || Chain.prediction || (Chain.completed!=2 && Chain.completed!=3) ||
            Chain.events.size()!=size_t(Chain.completed)) return false;
        const int Start=3-Chain.completed;
        const ChainTactic Order[]={ChainTactic::Lure,ChainTactic::Ambush,ChainTactic::Breakthrough};
        for(int I=Start;I<3;++I)
        {
            const auto& E=Chain.events[I-Start];
            if(!E.success || E.army!=I || E.enemy!=3 || E.combo!=I-Start+1 || E.tactic!=Order[I]) return false;
        }
        if(Start==0 && (J.battleReview.openingAmbushes<=0 || Chain.events[1].setupPercent!=125)) return false;
        // Winning the road only requires breaking the vanguard. Survivors
        // can retreat, so only the combat caption requires zero troops.
        for(const auto& Change:Chain.events.back().changes)
            if(Change.army==3) return Chain.events.back().damage>0;
        return false;
    }

    gunyuresponse::FRead Exchange(const TArray<FBattleBeat>& Beats,const FResult& Result)
    {
        gunyuresponse::FRead R;
        if(Result.Kind==EResult::None || Beats.Num()<2) return R;
        const auto& End=Beats.Last();
        const int First=Beats.Num()==4 ? Beats[2].Actor:Beats[0].Actor,Last=End.Actor;
        if(!End.After.IsValidIndex(First) || End.After[First].Id!=First || End.After[First].Troops<=0) return R;
        R.Actor=Last;R.ReplyActor=First;R.Speaker=End.After[Last].Name;
        R.Caption=FString::Printf(TEXT("%d連鎖　%s　／　敵兵 −%d"),Beats.Num(),*Result.Caption(),Result.Loss);
        const TCHAR* Lines[]={TEXT("届いたぞ！　皆、軍師の合図が見えたか？"),
            TEXT("軍師殿、見事な読みだ。皆の息が合った。"),
            TEXT("はっはあ！　軍師、今のは痛快だぜ！")};
        R.Line=Lines[Last];
        const TCHAR* Replies[]={TEXT("ああ。皆が同じところを見ていた。"),
            TEXT("見事だ。次も軍師殿の合図を待とう。"),
            TEXT("おう！　今度は俺が仕留める番だな！")};
        if(First==1 && Last==2 && Beats[0].Kind==EBattleCue::Ambush)
        {
            R.Line=TEXT("兄貴の開けた隙、見逃さなかったぜ！");
            R.Reply=TEXT("関羽「珍しく合図を待ったな、翼徳。」");
        }
        else R.Reply=End.After[First].Name+TEXT("「")+Replies[First]+TEXT("」");
        R.Weight=1;
        // The finishing hit has already sounded. Let the exchange breathe.
        return R;
    }
}
