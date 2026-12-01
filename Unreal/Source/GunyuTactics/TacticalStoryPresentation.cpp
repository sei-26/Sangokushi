#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyAftermathRole.hpp"
#include "JourneyEpisode.hpp"
#include "JourneyPreludeOpening.hpp"
using namespace frontline;
void ATacticalField::BuildStoryPresentation()
{
    const auto& J=State->Journey;auto& P=State->HUD.Journey;
    if(!P.bPreparation && !P.bDebrief && !P.bComplete) return;
    P.PersonalTrust=FString::Printf(TEXT("主人公への信頼  劉備 %d / 関羽 %d / 張飛 %d"),J.officerTrust[0],J.officerTrust[1],J.officerTrust[2]);
    if(J.mission==LuoyangMission)
        P.PersonalTrust+=FString::Printf(TEXT("　｜　孫堅の信頼 %d"),J.SunJianTrust());
    if(P.bPreparation)
    {
        const int Base=!J.campaignFlow && State->PreparationChoice==1 ? 100:90;
        const int L=FMath::Clamp(Base+J.StoryMoraleBonus(0),0,100)-Base;
        const int G=FMath::Clamp(Base+J.StoryMoraleBonus(1),0,100)-Base;
        const int Z=FMath::Clamp(Base+J.StoryMoraleBonus(2),0,100)-Base;
        P.PersonalTrust+=FString::Printf(TEXT("  / 出陣士気 %+d・%+d・%+d（上限100）"),L,G,Z);
        if(J.CurrentPledge()!=JourneyPledge::None) P.PledgeText=TEXT("主人公が交わした約束：")+JourneyText(PledgeName(J.CurrentPledge()));
    }
    const auto& Story=J.history[J.mission].story;
    const auto Duty=ReadDutyAftermath(J);
    if(P.bCampaignFlow && P.bDebrief)
    {
        if(J.mission==0)
        {
            const auto Opening=PreludeOpeningAftermath(J);
            if(!Opening.lines.empty())
                P.CampaignChange=JourneyText(EpisodeSpeakerName(Opening.lines[0].speaker))+TEXT("「")+
                    JourneyText(Opening.lines[0].text)+TEXT("」\n")+P.CampaignChange;
        }
        const auto Aftermath=ReadRoleAftermath(J);
        if(!Aftermath.lines.empty()) P.CampaignChange+=TEXT("\n")+JourneyText(Aftermath.summary);
        if(!Duty.summary.empty()) P.CampaignChange+=TEXT("\n")+JourneyText(Duty.summary);
    }
    if(P.bDebrief || P.bComplete)
    {
        P.StoryTitle=JourneyText(BattleStoryName(Story,J.won,J.withdrawn));
        if(Story.recorded)
        {
            P.StoryFacts=FString::Printf(TEXT("この戦いでの主人公への信頼：劉備 %+d / 関羽 %+d / 張飛 %+d"),Story.trustDelta[0],Story.trustDelta[1],Story.trustDelta[2]);
            if(Story.pledge!=JourneyPledge::None) P.StoryFacts+=TEXT("\n出陣前の約束：")+JourneyText(PledgeName(Story.pledge))+(Story.pledgeKept ? TEXT(" → 果たした"):TEXT(" → 果たせなかった"));
            if(Story.reply!=JourneyPledge::None) P.PledgeText=TEXT("次の戦いで交わした約束：")+JourneyText(PledgeName(Story.reply));
        }
        const auto& R=J.history[J.mission].review;
        if(J.HasXuzhou() && R.xuzhou.tracked) P.CampaignChange+=TEXT("\n")+JourneyText(XuzhouRoleSummary(R.xuzhou));
        if(R.grand.coalition.active)
        {
            const auto& C=R.grand.coalition;
            P.CampaignChange+=FString::Printf(TEXT("\n曹操軍の生還：%d兵 ／ 張邈の援軍：%d兵"),C.caoReturned,C.reliefReturned);
            if(C.rescuedBy>=0) P.CampaignChange+=TEXT("\n")+JourneyText(EpisodeSpeakerName(C.rescuedBy))+TEXT("が包囲を開き、援軍へ救援を届けた。");
            if(C.returnedOn) P.CampaignChange+=TEXT("\n曹操と援軍は南橋を渡り、西岸へ実際に帰還した。");
        }
        if(R.grand.yangren.active)
            P.CampaignChange+=FString::Printf(TEXT("\n孫堅本隊の生還：%d兵 ／ 呂布の親衛騎兵の反撃%s"),R.grand.yangren.mainReturned,
                R.grand.yangren.repelledOn ? TEXT("を撃退"):TEXT("は未達"));
        if(R.yangren.tracked)
        {
            const auto& Y=R.yangren;
            const int Gain=J.SunJianTrust();
            if(Gain>0)
                P.PersonalTrust+=FString::Printf(TEXT("　｜　孫堅の信頼 +%d"),Gain);
            if(Y.roadOfficer>=0)
                P.CampaignChange+=TEXT("\n")+JourneyText(EpisodeSpeakerName(Y.roadOfficer))+TEXT("が南道を開き、孫堅隊が進軍を再開した。");
            if(Y.cavalryOfficer>=0)
            {
                const auto* Deed=Y.counter==YangrenCounter::ForestLure ? TEXT("が呂布を森林へ誘導した。"):
                    Y.counter==YangrenCounter::Disrupted ? TEXT("が平地で呂布隊を混乱させた。"):TEXT("が呂布の騎兵隊を撃破した。");
                P.CampaignChange+=TEXT("\n")+JourneyText(EpisodeSpeakerName(Y.cavalryOfficer))+Deed;
            }
        }
        if(J.mission==LuoyangMission && J.won && J.luoyangPlan==LuoyangPlan::WesternDepot)
            P.StoryFacts+=FString::Printf(TEXT("\n%sから回収：兵糧 +%d"),J.depotInterception ? TEXT("荷駄隊"):TEXT("荷駄陣"),WesternDepotFood);
        if(R.preparationTracked)
        {
            P.StoryFacts+=TEXT("\n采配の振り返り：");
            if(J.preparation==0) P.StoryFacts+=R.openingAmbushes>0 ? TEXT("初手の森林伏兵が成功。仕込みの威力・混乱を戦法に乗せた。"):
                TEXT("初手の森林伏兵は未成立。先遣位置・敵との距離・斥候への対処を次の配置で見直そう。");
            else if(R.resupplyTurn==0) P.StoryFacts+=TEXT("予備糧1,800を使わず持ち帰った。必要な局面がなければ、温存も次戦の備えになる。");
            else P.StoryFacts+=FString::Printf(TEXT("第%d指揮で補給。主力の士気を合計%d回復し、その後に戦法%d手が成功。"),R.resupplyTurn,R.resupplyMorale,R.postSupplySteps);
        }
        const auto Relief=ReliefReviewText(J);if(!Relief.empty()) P.StoryFacts+=TEXT("\n")+JourneyText(Relief);
        if(!P.bCampaignFlow && !Duty.summary.empty()) P.StoryFacts+=TEXT("\n")+JourneyText(Duty.summary);
        P.bNeedsReply=J.NeedsStoryReply();
        if(P.bNeedsReply)
        {
            P.ReplyPrompt=TEXT("主人公として、次の戦いをどう約束する？ 返答だけで信頼は増えず、次戦の行動で評価される。");
            P.PrimaryLabel=TEXT("主人公の返答を選んで次へ");
        }
    }
    const TCHAR* Names[]={TEXT("劉備"),TEXT("関羽"),TEXT("張飛"),TEXT("主人公")};
    const auto Lines=JourneyConversation(J,State->Interlocutor);P.Dialogue.Reset();
    for(const auto& Line:Lines)
    {
        FDialoguePresentation D;D.Speaker=Line.speaker;D.Name=Names[FMath::Clamp(Line.speaker,0,3)];D.Text=JourneyText(Line.text);D.bProtagonist=Line.speaker==3;
        P.Dialogue+=D.Name+TEXT("「")+D.Text+TEXT("」\n");P.Conversation.Add(MoveTemp(D));
    }
}
