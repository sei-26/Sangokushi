#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalOfficerReply.h"
#include "TacticalTeamProposal.h"
#include "TacticalChainFinish.h"
#include "JourneySave.hpp"
#include "JourneyPreludeOpening.hpp"
using namespace frontline;

bool ATacticalField::FirstExperienceSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why) { if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_FIRST_EXPERIENCE: FAIL %s"),Why);return V; };
    const bool Mode=bRealtimeCommand,Grand=bGrandHistoricalBattles,Council=bStartWithCouncil,Legacy=bLegacyJourney;
    const bool Playback=State->bNoPlayback,Alerts=bPauseOnBattleAlert,Standard=bStartOnStandardDifficulty;const int Mission=FirstMission,Policy=EnemyPolicy;
    bRealtimeCommand=true;bGrandHistoricalBattles=bStartWithCouncil=true;bLegacyJourney=false;
    FirstMission=0;EnemyPolicy=0;bStartOnStandardDifficulty=false;State->bNoPlayback=true;bPauseOnBattleAlert=false;
    std::vector<std::uint8_t> Before,After;
    for(int Choice:{0,1})
    {
        Issue(ETacticalCommand::Restart);
        if(!Check(CanChooseFirstRoad() && ExportSession(Before),TEXT("normal new campaign offers the road decision before deployment"))) return false;
        Refresh();
        for(int Road=0;Road<2;++Road)
        {
            const auto& Read=Presentation().Journey.FirstRoads[Road];const auto& Plan=PreludeOpening(Road);
            if(!Check(Read.bAffordable && Read.Title==JourneyText(Plan.name) && Read.Description==JourneyText(Plan.roles) &&
                Read.Tradeoff==JourneyText(Plan.caution),TEXT("first choices explain the real duties and their limits before adoption")))return false;
        }
        if(!Check(!ChooseFirstRoad(2) && ExportSession(After) && Before==After,TEXT("reading and invalid choices do not advance or pay"))) return false;
        const auto Camp=State->Journey.world.cities[0];
        if(!Check(ChooseFirstRoad(Choice) && State->Journey.stage==JourneyStage::Preparation && MatchesPreludeOpening(State->Journey,Choice) &&
            State->PreparationChoice==Choice && State->Journey.world.armies.empty() && State->Journey.world.cities[0].food==Camp.food &&
            State->Journey.world.cities[0].troops==Camp.troops && State->Journey.trust==0,TEXT("the chosen observation becomes actual duties and supplies without free troops, spending or trust"))) return false;
        if(!ExportSession(Before)) return false;
        if(!Check(!ChooseFirstRoad(1-Choice) && ExportSession(After) && Before==After && ImportSession(Before) &&
            MatchesPreludeOpening(State->Journey,Choice),TEXT("double choice is refused and the real adopted plan survives reload"))) return false;
        Issue(ETacticalCommand::Deploy);
        if(!Check(State->Journey.world.cities[0].food==Camp.food-State->Journey.PreparationCosts(Choice).TotalFood(),TEXT("deployment pays its original normal cost once"))) return false;
        if(Choice==1)
        {
            if(!Check(Presentation().OpeningOrder.Action!=EOpeningOrderAction::Solo && State->Realtime.orders[0].kind==JourneyDirective::March,
                TEXT("the exit road keeps its actual Liu Bei march instead of forcing an attack lesson"))) return false;
            continue;
        }
        const auto First=Presentation().OpeningOrder;
        if(!Check(First.Action==EOpeningOrderAction::Solo && State->BattleChoices[0].orders.size()==1,TEXT("forest plan offers a genuinely usable solo tactic"))) return false;
        if(!Check(First.Place.Contains(TEXT("露見")) && Presentation().CommandGuide.Contains(TEXT("連鎖")) &&
            Presentation().Officers[1].DutyBadge==TEXT("伏兵＋25％") && Presentation().BattleChoices.Num()==2 &&
            Presentation().BattleChoices[1].Techniques.Contains(TEXT("伏兵＋25％")),
            TEXT("the player sees the risk of stopping after lure and the prepared alternative before acting"))) return false;
        auto Together=std::make_unique<StrategistJourney>(State->Journey);
        const auto Combo=Together->Execute(State->BattleChoices[1].orders);
        const auto& Voices=Presentation().TeamProposal;
        if(!Check(Combo.completed==3 && Voices.Num()==3 && gunyuteam::Show(Presentation(),-1,-1) &&
            !gunyuteam::Show(Presentation(),0,First.SoloVersion) && !gunyuteam::Show(Presentation(),1,First.SoloVersion-1) &&
            Voices[0].Line.Contains(TEXT("誘おう")) && Voices[1].Role.Contains(TEXT("伏兵＋25％")) &&
            Voices[1].Line.Contains(TEXT("兄者")) && Voices[2].Line.Contains(TEXT("俺")),
            TEXT("the opening offers three voices, only for the current chain"))) return false;
        for(int Step=0;Step<Voices.Num();++Step)
            if(!Check(Voices[Step].Actor==Combo.events[Step].army &&
                Voices[Step].Role.Contains(JourneyText(TacticChain::Name(Combo.events[Step].tactic))),
                TEXT("the order and roles match the actual attack"))) return false;
        if(!Check(Combo.completed>=2 && Combo.events[1].tactic==ChainTactic::Ambush &&
            Combo.events[1].setupPercent==125 && Combo.events[1].comboPercent==125 &&
            Together->chain.disordered[3],TEXT("the opening chain actually gets both setup and combo bonuses"))) return false;
        if(!ExportSession(Before)) return false;Refresh();
        if(!Check(ExportSession(After) && Before==After,TEXT("the first-strike explanation is read-only"))) return false;
        State->Orders={{1,3,ChainTactic::Ambush,-1}};Refresh();if(!ExportSession(Before)) return false;
        if(!Check(Presentation().TeamProposal.IsEmpty() && !UseFirstStrike(First.SoloVersion,First.SoloTarget) && ExportSession(After) && Before==After,
            TEXT("a stale first-strike click never clears the player's reserved tactic"))) return false;
        State->Orders.clear();Refresh();const auto Ready=Presentation().OpeningOrder;
        ChainOrder Opening;
        for(const auto& Plan:State->BattleChoices) if(!Plan.orders.empty() && Plan.orders.front().tactic==ChainTactic::Lure) Opening=Plan.orders.front();
        if(!Check(Opening.army>=0,TEXT("the normal first battlefield has a real lure that can lead into the ambush"))) return false;
        const auto Forecast=State->Journey.Preview({Opening});
        const int Troops=State->Journey.world.armies[3].troops,Turn=State->Journey.turn,Origin=State->Journey.world.armies[Opening.army].tile;
        State->bNoPlayback=false;
        if(!Check(UseFirstStrike(Ready.SoloVersion,Ready.SoloTarget) && IsPlaying() && State->Journey.lastChain.completed==1 &&
            Forecast.completed==1 && Troops-State->Journey.world.armies[3].troops==Forecast.events[0].damage &&
            State->Journey.world.armies[3].tile==Origin && State->Journey.chain.spent[Opening.army],
            TEXT("one decision fires the exact real single tactic and pays its action"))) return false;
        for(int A=0;A<3;++A) if(A!=Opening.army)
            if(!Check(!State->Journey.chain.spent[A],TEXT("other officers retain their attacks for the player's next decision"))) return false;
        if(!Check(!UseFirstStrike(Ready.SoloVersion,Ready.SoloTarget),TEXT("a double click cannot fire during playback"))) return false;
        AdvancePresentation(60);
        if(!Check(!IsPlaying() && RealtimePaused() && State->Journey.turn==Turn,TEXT("the first strike ends paused without an extra enemy cycle"))) return false;
        const auto Reply=Presentation().OfficerReply;
        const auto& Pair=Presentation().TeamProposal;
        if(!Check(Pair.Num()==2 && Pair[0].Actor==1 && Pair[1].Actor==2 &&
            Pair[0].Role.Contains(TEXT("通常")) && Pair[0].Line.Contains(TEXT("隙")) && Pair[1].Line.Contains(TEXT("その隙")) &&
            !gunyuteam::Show(Presentation(),-1,-1) && gunyuteam::Show(Presentation(),1,Presentation().BattleChoiceVersion),
            TEXT("hover reveals only Guan and Zhang while the solo reply stays available at rest"))) return false;
        if(!Check(State->Journey.assignments[1].completed && !State->Journey.chain.concealed[1] &&
            Presentation().Officers[1].DutyBadge==TEXT("伏兵・敵隣接") &&
            !Presentation().BattleChoices.IsEmpty() && Presentation().BattleChoices[0].Effect.Contains(TEXT("潜伏なし")) &&
            !Presentation().BattleChoices[0].Techniques.Contains(TEXT("＋25％")),
            TEXT("a paid duty remains recorded but exposed Guan only offers an unprepared attack"))) return false;
        if(!Check(Reply.Speaker==1 && Reply.Target==3 && Reply.Line.Contains(TEXT("兄者")) &&
            !Presentation().BattleChoices.IsEmpty() && Presentation().BattleChoices[0].Actor==Reply.Speaker &&
            Presentation().BattleChoices[0].Techniques==JourneyText(TacticChain::Name(ChainTactic::Ambush)) &&
            Presentation().Selected==Opening.army,TEXT("Guan Yu offers the actual solo ambush without taking over selection"))) return false;
        if(!ExportSession(Before)) return false;
        Refresh();Refresh();
        if(!Check(ExportSession(After) && Before==After && Presentation().OfficerReply.Speaker==1,
            TEXT("reading a reply changes neither orders nor saved state"))) return false;
        State->SoloReplyTurn=Turn-1;Refresh();
        if(!Check(Presentation().OfficerReply.Speaker<0,TEXT("the last chain never revives the reply in a later cycle"))) return false;
        State->SoloReplyTurn=Turn;Refresh();
        bool CheckedLostContact=false;
        for(auto& C:State->Journey.intelligence[0].contacts) if(C.id==Reply.Target)
        {
            C.current=false;
            const bool Hidden=gunyureply::Read(*State).Speaker<0;
            C.current=true;
            CheckedLostContact=true;
            if(!Check(Hidden,TEXT("even a retained card cannot suggest a lost contact"))) return false;
        }
        if(!Check(CheckedLostContact,TEXT("the lost-contact test used the actual target"))) return false;
        State->Orders=State->BattleChoices.front().orders;Refresh();
        if(!Check(Presentation().OfficerReply.Speaker<0,TEXT("a manual reservation takes precedence over the invitation"))) return false;
        State->Orders.clear();Refresh();
        if(!Check(Presentation().CommandGuide.Contains(TEXT("未行動")),TEXT("after the real solo tactic the guide points to the remaining officers"))) return false;
        const auto Spent=State->Journey.chain.spent;
        for(int Officer=0;Officer<3;++Officer) State->Journey.chain.spent[Officer]=true;
        Refresh();if(!ExportSession(Before)) return false;Refresh();
        if(!Check(Presentation().OfficerReply.Speaker<0 && Presentation().CommandGuide.Contains(TEXT("1周期")) && ExportSession(After) && Before==After,
            TEXT("with all actions spent the guide explains the real cycle control without advancing or paying"))) return false;
        State->Journey.chain.spent=Spent;Refresh();
        const auto GuardOrders=State->Realtime;
        State->Realtime.Queue(State->Journey,State->Selected,JourneyDirective::Hold);Refresh();
        if(!Check(Presentation().bGuardOrder && Presentation().CommandGuide.Contains(TEXT("固守解除")),TEXT("a continuing guard is explained before cycle recovery"))) return false;
        State->Realtime=GuardOrders;Refresh();
        if(!ExportSession(Before) || State->BattleChoices.empty()) return false;
        const auto Follow=State->BattleChoices.front();
        const int Initial=State->Journey.world.armies[3].troops;
        if(!Check(UseBattleChoice(0,Presentation().BattleChoiceVersion) && IsPlaying() &&
            State->Journey.lastChain.completed==1 && State->Journey.lastChain.events.front().comboPercent==100 &&
            State->Journey.lastChain.events.front().setupPercent==100 &&
            State->Journey.chain.spent[1] && !State->Journey.chain.spent[2] &&
            Initial-State->Journey.world.armies[3].troops==Follow.damage,
            TEXT("accepting the reply pays a separate single attack and leaves Zhang Fei free"))) return false;
        Issue(ETacticalCommand::Skip);
        if(!Check(Presentation().Officers[1].DutyBadge==TEXT("伏兵役・行動済") &&
            Presentation().DutyProgress.InspectLabel==TEXT("敵が離れたら潜伏") && CanIssue(ETacticalCommand::ResumeDuty),
            TEXT("the spent ambusher can plan concealment for later without a march"))) return false;
        if(!Check(RealtimePaused() && Presentation().OfficerReply.Speaker==2 &&
            Presentation().OfficerReply.Line.Contains(TEXT("俺")) && State->Journey.turn==Turn,
            TEXT("skipping the ambush shows Zhang Fei's real reply on the same cycle"))) return false;
        const auto Paid=State->Journey.chain.spent;
        Issue(ETacticalCommand::ResumeDuty);
        if(!Check(State->Realtime.orders[1].kind==JourneyDirective::Ambush && RealtimePaused() &&
            State->Journey.turn==Turn && State->Journey.chain.spent==Paid && !State->Journey.chain.concealed[1] &&
            !CanIssue(ETacticalCommand::ResumeDuty),TEXT("in-place preparation is an order, not immediate concealment or a free action"))) return false;
        if(!AmbushCallSmokeTest()) return false;
        if(!Check(ImportSession(Before) && Presentation().OfficerReply.Speaker<0 && !Presentation().BattleChoices.IsEmpty() &&
            Presentation().Officers[1].DutyBadge==TEXT("伏兵・敵隣接"),
            TEXT("reloading keeps legal options without replaying the spoken reaction"))) return false;
        UE_LOG(LogTemp,Display,TEXT("GUNYU_AMBUSH_READ: PASS (opening warning, real 125 setup versus 100, contact, waiting order and reload)"));
        UE_LOG(LogTemp,Display,TEXT("GUNYU_OFFICER_REPLY: PASS (real lure, ambush, next actor, timing, costs, skip and reload)"));
        UE_LOG(LogTemp,Display,TEXT("GUNYU_TEAM_PROPOSAL: PASS (actual opening order, exposed pair, hover version, solo priority, reservations and save equality)"));
        State->bNoPlayback=true;Issue(ETacticalCommand::AutoBattle);
        for(int Cycle=0;Cycle<24 && State->Journey.stage==JourneyStage::Battle;++Cycle)
        { AdvanceRealtime(12.1f);AdvancePresentation(60);AdvanceRealtime(.1f);AdvancePresentation(60); }
        if(IsAutoBattle()) StopAutoBattle();
        if(!Check(State->Journey.won && Presentation().Journey.bFirstReplyHidden && CanIssue(ETacticalCommand::Continue),
            TEXT("the actual first victory starts with character responses and an optional next conversation"))) return false;
        if(!ExportSession(Before)) return false;Action(EKeys::One);
        if(!Check(ExportSession(After) && Before==After,TEXT("an unseen numbered vow cannot be committed by a stray key"))) return false;
        RevealFirstReply();
        if(!Check(!Presentation().Journey.bFirstReplyHidden && Presentation().Journey.bNeedsReply && ExportSession(After) && Before==After,
            TEXT("opening the conversation reveals conditions without changing the save, resources or relationships"))) return false;
        Action(EKeys::One);
        if(!Check(!State->Journey.NeedsStoryReply() && State->Journey.history[0].story.reply==JourneyPledge::Preserve,
            TEXT("the visible reply commits the normal once-only promise"))) return false;
        if(!ExportSession(Before)) return false;Action(EKeys::One);
        if(!Check(ExportSession(After) && Before==After && ImportSession(Before) && !Presentation().Journey.bNeedsReply,
            TEXT("a committed vow persists and is never awarded twice"))) return false;
        Issue(ETacticalCommand::Continue);
        if(!Check(State->Journey.mission==YellowTurbanMission && State->Journey.CurrentPledge()==JourneyPledge::Preserve,
            TEXT("the same vow reaches the actual next historical battle"))) return false;
    }
    for(bool Skip:{false,true})
    {
        Issue(ETacticalCommand::Restart);
        if(!ChooseFirstRoad(0)) return false;
        Issue(ETacticalCommand::Deploy);State->bNoPlayback=false;
        const int Initial=State->Journey.world.armies[3].troops;
        if(!Check(UseBattleChoice(1,Presentation().BattleChoiceVersion) && IsPlaying() &&
            gunyufinish::SmokeTest(State->Beats),TEXT("chain result, split, regroup and invalid histories"))) return false;
        if(Skip) Issue(ETacticalCommand::Skip);
        else
        {
            AdvancePresentation(5.1f);
            const auto Relay=ReadTacticCinema();
            const auto Call=gunyuresponse::Read(CurrentBeat(),VisualUnits(),BeatProgress(),Relay.NextActor);
            if(!Check(Relay.NextActor==2 && Relay.Relay==0 && Call.Line.Contains(TEXT("翼徳")) &&
                Call.Reply.IsEmpty() && !gunyuresponse::Read(CurrentBeat(),VisualUnits(),BeatProgress()).Line.Contains(TEXT("翼徳")),
                TEXT("Guan Yu calls only a queued Zhang Fei without prematurely showing the reply"))) return false;
            AdvancePresentation(1.8f);
            if(!Check(!ReadTacticCinema().Secondary.Contains(TEXT("連鎖合計")),TEXT("no victory before contact"))) return false;
            AdvancePresentation(1.18f);
            const auto Hit=ReadTacticCinema();
            if(!Check(Hit.Secondary.Contains(TEXT("撃破")) && Hit.Secondary.Contains(FString::FromInt(Initial)),
                TEXT("the third hit counts actual losses only"))) return false;
            AdvancePresentation(12);
        }
        if(!Check(gunyufinish::OpeningVictory(State->Journey) && Presentation().Journey.BattleResponse.Num()==3 &&
            Presentation().Journey.BattleResponse[1].Text.Contains(TEXT("翼徳")),TEXT("earned opening conversation"))) return false;
        if(!Check(ExportSession(After) && ImportSession(After) && gunyufinish::OpeningVictory(State->Journey) &&
            Presentation().Journey.BattleResponse.Num()==3 && Presentation().Journey.BattleResponse[2].Text.Contains(TEXT("伏兵")),
            TEXT("earned conversation survives reload"))) return false;
        if(!Skip) Before=After;
        else if(!Check(Before==After,TEXT("skipping does not alter the victory"))) return false;
    }
    Issue(ETacticalCommand::Restart);
    if(!ChooseFirstRoad(0)) return false;
    Issue(ETacticalCommand::Deploy);
    const auto Solo=Presentation().OpeningOrder;
    if(!UseFirstStrike(Solo.SoloVersion,Solo.SoloTarget)) return false;
    Issue(ETacticalCommand::Skip);
    if(!UseBattleChoice(1,Presentation().BattleChoiceVersion)) return false;
    AdvancePresentation(15);
    if(!Check(gunyufinish::OpeningVictory(State->Journey) && Presentation().Journey.BattleResponse.Num()==3 &&
        Presentation().Journey.BattleResponse[1].Text.Contains(TEXT("行くぞ")),TEXT("the two-man finish gets its own exchange"))) return false;
    Issue(ETacticalCommand::Restart);
    if(!ChooseFirstRoad(0)) return false;
    Issue(ETacticalCommand::Deploy);
    if(State->BattleChoices.size()<2 || State->BattleChoices[1].orders.size()!=3) return false;
    State->Orders=State->BattleChoices[1].orders;State->Orders.pop_back();Refresh();
    Issue(ETacticalCommand::Execute);
    if(RealtimePaused()) Issue(ETacticalCommand::RealtimePause);
    AdvanceRealtime(.1f);
    if(!Check(IsPlaying() && State->Beats.Num()==2 && gunyufinish::Read(State->Beats).Kind==gunyufinish::EResult::Disorder,
        TEXT("the first two hands actually cause disorder"))) return false;
    AdvancePresentation(15);
    if(!Check(State->Journey.stage==JourneyStage::Battle && !ReadMissionResponse().Line.IsEmpty() &&
        !gunyufinish::OpeningVictory(State->Journey) && !State->Journey.chain.spent[2],
        TEXT("a surviving target leaves Zhang Fei available after the two-hand recap"))) return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_CHAIN_FINISH: PASS (actual damage, timing, split, regroup, two victories, ongoing battle, skip, reload)"));
    bRealtimeCommand=Mode;bGrandHistoricalBattles=Grand;bStartWithCouncil=Council;bLegacyJourney=Legacy;
    State->bNoPlayback=Playback;bPauseOnBattleAlert=Alerts;bStartOnStandardDifficulty=Standard;FirstMission=Mission;EnemyPolicy=Policy;Issue(ETacticalCommand::Restart);
    UE_LOG(LogTemp,Display,TEXT("GUNYU_FIRST_EXPERIENCE: PASS (real road choices, paid deployment, exact solo tactic, reservations, normal playback, actual victory, optional conversation, keyboard safety, saved once-only vow and next chapter)"));
    return true;
}
