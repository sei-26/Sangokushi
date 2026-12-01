#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyEpisode.hpp"
#include "JourneyCampaignSupport.hpp"
#include "JourneyCouncil.hpp"
#include "JourneyStrategyLegacy.hpp"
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
                FDialoguePresentation D;D.Speaker=Speaker;D.Name=JourneyText(frontline::EpisodeSpeakerName(Speaker));
                D.Text=JourneyText(L.text);D.Direction=JourneyText(L.direction);D.bProtagonist=Speaker==3;D.WarmMask=L.warmMask;
                Journey.BattleResponse.Add(MoveTemp(D));break;
            }
            return;
        }
        if(J.mission==frontline::YellowTurbanMission && J.battleReview.strategyConsequences && J.battleReview.grand.approach!=frontline::GrandApproach::None)
        {
            for(int A:{0,2})
            {
                FDialoguePresentation D;D.Speaker=A;D.Name=JourneyText(frontline::EpisodeSpeakerName(A));D.Text=JourneyText(frontline::StrategyLegacyMemory(J,A));Journey.BattleResponse.Add(MoveTemp(D));
            }
            FDialoguePresentation Hero;Hero.Speaker=3;Hero.bProtagonist=true;Hero.Name=TEXT("主人公");
            Hero.Text=J.won ? FString(TEXT("選んだ進路は、次の戦いにも残る。"))+
                (J.battleReview.grand.leftReturned>0 ? TEXT("勝ちも、持ちこたえた仲間の働きも引き受ける。"):TEXT("勝ちも、帰れなかった北の旗も引き受ける。"))+
                TEXT("次は残す一隊まで、皆と決めよう。"):
                TEXT("選んだ進路の責任は、俺も負う。皆の話を聞こう。次に進む時は、届かなかった一手を皆と直す。");
            Journey.BattleResponse.Add(MoveTemp(Hero));
            Journey.CampaignChange=JourneyText(frontline::StrategyLegacyOutcome(J.battleReview,J.won));return;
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
