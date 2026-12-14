#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyEpisode.hpp"
#include "JourneyCampaignSupport.hpp"
#include "JourneyCouncil.hpp"
#include "JourneyStrategyLegacy.hpp"
#include "TacticalChainFinish.h"
void ATacticalField::BuildEpisodePresentation()
{
    const auto& J=State->Journey;
    auto& Journey=State->HUD.Journey;
    const auto Copy=[&](const frontline::JourneyEpisode& Episode,FJourneyEpisodePresentation& P)
    {
        if(Episode.lines.empty()) return;
        P.Key=FString::Printf(TEXT("%d:%d"),J.mission,int(J.stage));
        P.Title=JourneyText(Episode.title);P.Place=JourneyText(Episode.place);
        P.Setting=JourneyText(Episode.setting);P.Question=JourneyText(Episode.question);
        for(const auto& Line:Episode.lines)
        {
            FDialoguePresentation D;D.Speaker=Line.speaker;D.Name=JourneyText(frontline::EpisodeSpeakerName(Line.speaker));
            D.Text=JourneyText(Line.text);D.Direction=JourneyText(Line.direction);D.bProtagonist=Line.speaker==3;D.WarmMask=Line.warmMask;
            P.Lines.Add(MoveTemp(D));
        }
    };
    Copy(frontline::BuildJourneyEpisode(J),Journey.Episode);
    const auto Response=[&](int Speaker,const FString& Memory)
    {
        // The full scene may prepend an earned command-flag response. Keep that
        // same settled line, portrait and direction in the short aftermath.
        for(const auto& Source:Journey.Episode.Lines)
            if(Source.Speaker==Speaker && !Memory.IsEmpty() && Source.Text.Contains(Memory)) return Source;
        FDialoguePresentation D;D.Speaker=Speaker;D.Name=JourneyText(frontline::EpisodeSpeakerName(Speaker));
        D.Text=Memory;D.bProtagonist=Speaker==3;return D;
    };
    if(Journey.bDebrief && J.campaignFlow)
    {
        const auto RoleVoices=frontline::XuzhouRoleVoices(J);
        if(!RoleVoices.empty())
        {
            const auto& R=J.battleReview.xuzhou;const int Flag=R.flagBy;
            int First=-1,FirstOn=65;
            for(int I=0;I<2;++I) if(R.crossedBy[I]>=0 && R.crossedBy[I]!=Flag && R.crossedOn[I]<FirstOn)
            {First=R.crossedBy[I];FirstOn=R.crossedOn[I];}
            if(First<0) First=(Flag+1)%3;
            for(int Speaker:{First,Flag,3}) for(const auto& L:RoleVoices) if(L.speaker==Speaker)
            {
                auto D=Response(Speaker,JourneyText(L.text));
                if(D.Direction.IsEmpty()) D.Direction=JourneyText(L.direction);D.WarmMask|=L.warmMask;
                Journey.BattleResponse.Add(MoveTemp(D));break;
            }
            return;
        }
        if(J.mission==frontline::YellowTurbanMission && J.battleReview.strategyConsequences && J.battleReview.grand.approach!=frontline::GrandApproach::None)
        {
            for(int A:{0,2})
            {
                Journey.BattleResponse.Add(Response(A,JourneyText(frontline::StrategyLegacyMemory(J,A))));
            }
            auto Hero=Response(3,JourneyText(frontline::StrategyLegacyMemory(J,3)));
            Journey.BattleResponse.Add(MoveTemp(Hero));
            Journey.CampaignChange=JourneyText(frontline::StrategyLegacyOutcome(J.battleReview,J.won));return;
        }
        if(gunyufinish::OpeningVictory(J))
        {
            if(J.lastChain.completed==2)
            {
                Journey.BattleResponse.Add(Response(2,TEXT("雲長！　おまえが『今だ』の『い』って言った時にゃ、もう俺は走ってたぜ！")));
                Journey.BattleResponse.Add(Response(1,TEXT("……私が言ったのは『行くぞ』だ。よく合わせたな、翼徳。")));
                Journey.BattleResponse.Add(Response(3,TEXT("二人とも、後ろを見てくれ。さっきまで泣いてた子が、手を振ってるぞ。")));
                return;
            }
            Journey.BattleResponse.Add(Response(2,TEXT("軍師、早く旗を振ってくれよ！　馬より先に俺が飛び出すとこだったぜ。")));
            Journey.BattleResponse.Add(Response(1,TEXT("一息早ければ、森から出てきた兄者に突っ込んでいたぞ、翼徳。")));
            Journey.BattleResponse.Add(Response(3,TEXT("……俺も、早く振りたかったよ。関羽の伏兵が動くまで、旗を握る手が震えてた。")));
            return;
        }
        int Preferred=-1;
        if(J.HasCoalitionBattle() && J.won && J.battleReview.grand.coalition.rescuedOn && J.battleReview.grand.coalition.reliefReturned>0)
            Preferred=J.battleReview.grand.coalition.rescuedBy;
        if(frontline::HasBianshuiSupport(J) && J.won && frontline::TacticChain::Living(J.world,7)) Preferred=frontline::BianshuiReliefOfficer(J);
        if(J.mission==frontline::LuoyangMission && J.won)
        {
            const auto& D=J.battleReview.campaign;
            if(D.aim!=frontline::CouncilAim::None) Preferred=int(D.aim)-1;
            if(D.guidedSteps>0) Preferred=D.escortBy;
        }
        const FDialoguePresentation* Personal=nullptr;
        for(const auto& Line:Journey.Episode.Lines) if(Line.Speaker==Preferred && Preferred>=0) { Personal=&Line;break; }
        int Voices=0;FDialoguePresentation Hero;bool HasHero=false;
        for(const auto& Line:Journey.Episode.Lines)
        {
            if(Line.Speaker<0) continue;
            if(Line.bProtagonist) { if(!HasHero) Hero=Line;HasHero=true;continue; }
            if(Voices==0 || (Voices==1 && !Personal)) { Journey.BattleResponse.Add(Line);++Voices; }
        }
        if(Personal && Journey.BattleResponse.Num()==1) Journey.BattleResponse.Add(*Personal);
        if(HasHero) Journey.BattleResponse.Add(Hero);
    }
    if(Journey.bComplete) Copy(frontline::BuildCoalitionEpisode(J),Journey.CoalitionEpisode);
}
