#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyAutoBattle.hpp"
#include "JourneySave.hpp"
#include "JourneyXuzhouRead.hpp"
using namespace frontline;

namespace
{
    bool ResolveXu(StrategistJourney& J,bool UntilPass=false)
    {
        for(int C=0;C<70 && J.stage==JourneyStage::Battle;++C)
        {
            auto P=PlanJourneyAutoBattle(J);if(!P.tactics.empty()) J.Execute(P.tactics);
            if(J.stage==JourneyStage::Battle) P.movement.Resolve(J);
            if(UntilPass && J.battleReview.grand.openedOn) return true;
        }
        return J.won;
    }
}
bool ATacticalField::PrepareXuzhouPreview(int View)
{
    if(View==12 || View==13)
    {
        if(!PrepareXuzhouPreview(11)) return false;
        auto& J=State->Journey;
        J.world.armies[0].tile=J.world.armies[0].target=J.goal;
        J.world.armies[1].tile=J.world.armies[1].target=Campaign::At(6,5);J.chain.concealed[1]=true;
        J.world.armies[2].tile=J.world.armies[2].target=Campaign::At(5,9);
        J.RefreshIntelligence();Refresh();
        if(View==13) return UseDecisionBrief(State->HUD.Decision,true,0);
        return State->HUD.Decision.Candidates.Num()==3 && State->HUD.Decision.Officer==2;
    }
    if(View==11)
    {
        if(!PrepareXuzhouPreview(10)) return false;
        State->bAutoBattle=true;bPauseOnBattleAlert=true;State->Realtime.paused=false;
        RunRealtimeCycle(false);AdvancePresentation(60);DismissGrandMoment();
        return State->DecisionPaused.Kind==gunyudecision::EKind::XuzhouNorthOpening;
    }
    if(View==9)
    {
        if(!PrepareXuzhouPreview(8) || !UseBattleChoice(0,State->BattleChoiceVersion)) return false;
        AdvancePresentation(60);DismissGrandMoment();return State->Journey.battleReview.xuzhou.crossedBy[0]==2;
    }
    if(View<0 || View>10 || !PrepareCampaignArcPreview(3)) return false;
    State->bNoPlayback=true;auto& J=State->Journey;
    Issue(ETacticalCommand::Continue);Issue(ETacticalCommand::LuoyangGate);
    State->PreparationChoice=J.CanPrepare(1) ? 1:0;Issue(ETacticalCommand::Deploy);
    if(!ResolveXu(J)) return false;
    Refresh();Issue(ETacticalCommand::Continue);
    if(!J.CanBeginXuzhou() || !CanIssue(ETacticalCommand::Continue)) return false;
    Issue(ETacticalCommand::Continue);
    if(!J.HasXuzhou() || J.stage!=JourneyStage::Preparation) return false;
    if(View>0)
    {
        State->PreparationChoice=J.CanPrepare(1) ? 1:0;Issue(ETacticalCommand::Deploy);
        if(View>=2 && View<8 && !ResolveXu(J,View==2 || View>=5)) return false;
    }
    if(View>=5 && View<=7)
    {
        // Explicit boundary fixtures after the real opening and pass breach.
        // They never modify the user's saves or invent a settled story result.
        for(auto& A:J.world.armies) if(A.faction!=0) A.troops=0;
        const int Starts[]={XuzhouPass,Campaign::At(9,6),Campaign::At(13,9)};
        for(int A=0;A<3;++A) J.world.armies[A].tile=J.world.armies[A].target=Starts[A];
        J.world.armies[5].tile=J.world.armies[5].target=Campaign::At(11,7);
        if(View==5) J.world.armies[0].tile=J.world.armies[0].target=Campaign::At(9,7);
        if(View==6)
        {
            J.world.armies[4].tile=J.world.armies[4].target=Campaign::At(12,8);J.world.armies[4].troops=900;J.world.armies[4].morale=90;
            J.world.armies[2].tile=J.world.armies[2].target=Campaign::At(13,8);
        }
        if(View==7) J.world.armies[2].tile=J.world.armies[2].target=XuzhouArrival;
        J.chain.Reset(J.world);J.RefreshIntelligence();
    }
    if(View==8)
    {
        // Fresh paid sortie: a legal crossing through an ordinary breakthrough.
        for(auto& A:J.world.armies) if(A.faction!=0) A.troops=0;
        J.world.armies[2].tile=J.world.armies[2].target=Campaign::At(8,5);
        J.world.armies[3].tile=J.world.armies[3].target=Campaign::At(9,5);
        J.world.armies[3].troops=600;J.world.armies[3].morale=50;
        J.chain.Reset(J.world);J.RefreshIntelligence();
    }
    if(View==10)
    {
        // A paid sortie with a publicly observed northern screen following a wing.
        // The next ordinary update, rather than this setup, creates the opening.
        for(auto& A:J.world.armies) if(A.faction!=0) A.troops=0;
        J.world.armies[0].tile=J.world.armies[0].target=Campaign::At(9,6);
        J.world.armies[1].tile=J.world.armies[1].target=Campaign::At(7,8);
        J.world.armies[6].tile=J.world.armies[6].target=Campaign::At(10,1);
        J.world.armies[8].tile=J.world.armies[8].target=Campaign::At(9,3);J.world.armies[8].troops=1100;
        J.chain.Reset(J.world);J.chain.disordered[6]=true;J.RefreshIntelligence();
    }
    State->Orders.clear();State->Input=ETacticalInput::Select;State->Realtime.Reset();State->Selected=0;State->Target=3;
    if(View==6) {State->Selected=2;State->Target=4;}
    if(View==7) State->Selected=2;
    if(View==8) State->Selected=2;
    State->bAutoBattle=State->bAutoCyclePending=false;State->bNoPlayback=false;
    State->TerrainSnapshot.Reset();BuildTerrain();Refresh();return true;
}
bool ATacticalField::XuzhouSmokeTest()
{
    auto Check=[](bool B,const TCHAR* Why){if(!B) UE_LOG(LogTemp,Error,TEXT("GUNYU_XUZHOU: FAIL %s"),Why);return B;};
    if(!FParse::Param(FCommandLine::Get(),TEXT("GunyuChibiOnly")))
    {
    if(!Check(PrepareXuzhouPreview(10) && State->HUD.Crossings[0].Caption.Contains(TEXT("捕捉敵1")),TEXT("the current bridge screen is visible before its ordinary move"))) return false;
    State->bAutoBattle=true;bPauseOnBattleAlert=true;State->Realtime.paused=false;
    RunRealtimeCycle(false);
    if(!Check(IsPlaying() && State->DecisionPending.Kind==gunyudecision::EKind::XuzhouNorthOpening &&
        State->DecisionPaused.Kind==gunyudecision::EKind::None && State->HUD.Crossings[0].Caption.Contains(TEXT("捕捉敵1")),
        TEXT("a real screen departure waits for playback before publishing its opportunity"))) return false;
    AdvancePresentation(60);DismissGrandMoment();
    if(!Check(RealtimePaused() && IsAutoBattle() && State->HUD.Decision.bVisible && State->HUD.Decision.Focus==Campaign::At(8,5) &&
        State->HUD.Crossings[0].Caption.Contains(TEXT("捕捉敵なし")),TEXT("the observed opening offers the existing optional takeover at the bridge"))) return false;
    std::vector<std::uint8_t> OpportunityBefore,OpportunityAfter;
    if(!Check(ExportSession(OpportunityBefore),TEXT("save the opening without granting a crossing"))) return false;
    Refresh();BuildDecisionBrief();
    if(!Check(ExportSession(OpportunityAfter) && OpportunityBefore==OpportunityAfter && State->Journey.battleReview.xuzhou.crossedBy[0]==-1,
        TEXT("reading the opportunity never moves an officer or grants merit"))) return false;
    auto OpportunityBrief=State->HUD.Decision;const int OpportunityTurn=State->Journey.turn;
    if(!Check(UseDecisionBrief(OpportunityBrief,true) && !IsAutoBattle() && RealtimePaused() && State->Journey.turn==OpportunityTurn,
        TEXT("taking over keeps the paid turn and waits for the player's own order"))) return false;
    if(!Check(PrepareXuzhouPreview(10),TEXT("reopen the actual enemy movement with pauses disabled"))) return false;
    State->bAutoBattle=true;bPauseOnBattleAlert=false;State->Realtime.paused=false;
    RunRealtimeCycle(false);AdvancePresentation(60);DismissGrandMoment();
    if(!Check(IsAutoBattle() && !RealtimePaused() && !State->HUD.Decision.bVisible && State->Report.Contains(TEXT("封鎖隊が離れた")),
        TEXT("disabled alert pauses report the observed opportunity without forcing a stop"))) return false;
    if(!Check(PrepareXuzhouPreview(10),TEXT("reopen the same screen with manual command"))) return false;
    State->Realtime.paused=false;RunRealtimeCycle(false);
    if(!Check(IsPlaying() && !State->Report.Contains(TEXT("封鎖隊が離れた")),TEXT("manual opportunity reports also wait until the actual move is shown"))) return false;
    AdvancePresentation(60);DismissGrandMoment();
    if(!Check(!IsAutoBattle() && !State->HUD.Decision.bVisible && State->Report.Contains(TEXT("封鎖隊が離れた")),
        TEXT("manual command receives the same observed report without a new decision dialog"))) return false;
    if(!Check(PrepareXuzhouPreview(8) && State->Journey.battleReview.xuzhou.crossedBy[0]==-1 &&
        !State->HUD.Crossings[0].Caption.Contains(TEXT("張飛")),TEXT("the bridge has route guidance before an actual crossing"))) return false;
    if(!Check(UseBattleChoice(0,State->BattleChoiceVersion),TEXT("a legal crossing proposal starts through the normal button"))) return false;
    if(IsPlaying() && !Check(!State->HUD.Crossings[0].Caption.Contains(TEXT("張飛")),TEXT("replay does not reveal the completed crossing early"))) return false;
    AdvancePresentation(60);DismissGrandMoment();
    if(!Check(State->Journey.battleReview.xuzhou.crossedBy[0]==2 && State->HUD.Crossings[0].Caption.Contains(TEXT("張飛")),
        TEXT("an actual breakthrough crossing names its first officer on the map"))) return false;
    std::vector<std::uint8_t> RolesSave;
    if(!Check(ExportSession(RolesSave) && ImportSession(RolesSave) && State->Journey.battleReview.xuzhou.crossedBy[0]==2,
        TEXT("an actual crossing round-trips through save31"))) return false;
    if(!Check(PrepareXuzhouPreview(5) && State->HUD.MissionAdvice.Contains(TEXT("旗が空いた")) &&
        State->HUD.MissionStep.Contains(TEXT("旗が不在")) && State->HUD.MissionFocusTile==XuzhouPass,
        TEXT("a previously breached pass shows its current missing flag and the correct recovery site"))) return false;
    for(const auto& P:State->Journey.PlanGrandAllies()) if(P.army==5 && !Check(P.next==P.from,TEXT("the missing flag really stops the main column"))) return false;
    if(!Check(PrepareXuzhouPreview(7) && State->HUD.MissionAdvice.Contains(TEXT("張飛")) &&
        ReadXuzhouRelief(State->Journey).reason==XuzhouStop::Ally && State->HUD.MissionMarch.Label.Contains(TEXT("脇へ移そう")),
        TEXT("a controllable blocker is named and told to move aside instead of choosing an irrelevant tactic"))) return false;
    std::vector<std::uint8_t> ReadBefore,ReadAfter;
    if(!Check(ExportSession(ReadBefore),TEXT("save a blocked column"))) return false;
    BuildMissionPresentation();BuildBattlePhases();BuildMissionMarch();
    if(!Check(ExportSession(ReadAfter) && ReadBefore==ReadAfter,TEXT("reading status and focus grants no movement, time or reward"))) return false;
    if(!Check(PrepareXuzhouPreview(6) && State->HUD.MissionAdvice.Contains(TEXT("接敵")) &&
        State->HUD.CommandFocus.ContainsByPredicate([](const auto& F){return F.Kind==0 && F.Army==4;}) &&
        State->HUD.BattleChoices.ContainsByPredicate([](const auto& C){return C.Outcome.Contains(TEXT("援軍の前路"));}),
        TEXT("an observed blocker becomes the mission focus and a linked ordinary tactic proposal"))) return false;
    if(!Check(UseBattleChoice(0,State->BattleChoiceVersion),TEXT("the displayed relief tactic executes through the usual button"))) return false;
    AdvancePresentation(60);DismissGrandMoment();
    if(!Check(State->Journey.lastChain.completed>0,TEXT("the proposal is a real legal tactic, not a decorative suggestion"))) return false;
    }
    if(!Check(PrepareXuzhouPreview(0) && State->HUD.Journey.Context.Contains(TEXT("194年")) &&
        State->HUD.CampaignChapters.Num()==12 && State->HUD.Journey.Episode.Title.Contains(TEXT("第三章")),TEXT("real earlier chapters unlock the new council and twelve-part chronicle"))) return false;
    std::vector<std::uint8_t> Before,After;
    if(!Check(ExportSession(Before),TEXT("council export")) ||
        !Check(Before[4]==JourneySaveVersion,TEXT("council version")) ||
        !Check(ImportSession(Before),TEXT("council import")) ||
        !Check(CanIssue(ETacticalCommand::Deploy),TEXT("council deploy"))) return false;
    State->bNoPlayback=true;Issue(ETacticalCommand::Deploy);State->bNoPlayback=false;
    if(!Check(State->Journey.HasXuzhou() && State->HUD.BattlePhases.Num()==3 && State->HUD.SecondGoalTile==XuzhouArrival &&
        State->HUD.GoalLabel.Contains(TEXT("徐州")) && VisualUnits().Num()==11,TEXT("real deployment shows the authored battlefield, mission sites and eleven armies"))) return false;
    if(!Check(ExportSession(Before),TEXT("save deployed battle"))) return false;
    Refresh();if(!Check(ExportSession(After) && Before==After && ImportSession(Before),TEXT("reading new battle guidance does not change the save"))) return false;
    bPauseOnBattleAlert=false;Issue(ETacticalCommand::AutoBattle);
    for(int C=0;C<70 && State->Journey.stage==JourneyStage::Battle;++C)
    {AdvanceRealtime(12.1f);AdvancePresentation(60);DismissGrandMoment();}
    if(IsAutoBattle()) StopAutoBattle();
    if(!Check(State->Journey.won && State->Journey.world.armies[5].tile==XuzhouArrival &&
        State->Journey.world.armies[10].troops>0 && State->HUD.Journey.PrimaryLabel.Contains(TEXT("終幕")),TEXT("ordinary realtime auto clears the relief mission without chasing Cao Cao's HQ and leads to its actual ending"))) return false;
    const auto& Roles=State->Journey.battleReview.xuzhou;
    const auto& Voices=State->HUD.Journey.BattleResponse;
    int CrossingVoice=-1,CrossingOn=65;
    for(int I=0;I<2;++I) if(Roles.crossedBy[I]>=0 && Roles.crossedBy[I]!=Roles.flagBy && Roles.crossedOn[I]<CrossingOn)
    {CrossingVoice=Roles.crossedBy[I];CrossingOn=Roles.crossedOn[I];}
    if(!Check(Roles.tracked && Roles.flagBy>=0 && Roles.flagBy<3 && Voices.Num()==3 &&
        Voices[0].Speaker!=Voices[1].Speaker && Voices[1].Speaker==Roles.flagBy && Voices[2].bProtagonist &&
        (CrossingVoice<0 || Voices[0].Speaker==CrossingVoice) &&
        State->HUD.Journey.CampaignChange.Contains(JourneyText(XuzhouRoleSummary(Roles))),
        TEXT("the actual arrival flag holder speaks once and the role summary reaches the aftermath"))) return false;
    if(!Check(ExportSession(Before) && ImportSession(Before) && State->HUD.Journey.Episode.Title.Contains(TEXT("第三章")),TEXT("actual aftermath round-trips through save31"))) return false;
    Issue(ETacticalCommand::Continue);
    if(!Check(State->Journey.stage==JourneyStage::Complete && CanIssue(ETacticalCommand::Continue) &&
        State->HUD.Journey.Heading.Contains(TEXT("第三章")),TEXT("Xuzhou leads to Xiapi"))) return false;
    for(int M=XiapiMission;M<=ChibiMission;++M)
    {
        Issue(ETacticalCommand::Continue);
        if(Invitation(M)!=Patron::Liu)
        {
            if(!Check(!PatronLabel(true).IsEmpty(),TEXT("patron offer"))) return false;
            PickPatron(true);
            if(!Check(ExportSession(Before) && ImportSession(Before) && State->Journey.PatronNow()==Invitation(M) &&
                State->Journey.goal==State->Journey.Definition().goal,TEXT("save selected patron at council"))) return false;
        }
        UE_LOG(LogTemp,Display,TEXT("GUNYU_SOUTH: council %d"),State->Journey.mission);
        if(!Check(State->Journey.mission==M && CanIssue(ETacticalCommand::Deploy),TEXT("southern council"))) return false;
        State->bNoPlayback=true;Issue(ETacticalCommand::Deploy);State->bNoPlayback=false;
        if(!Check(VisualUnits().Num()==11 && ExportSession(Before) && ImportSession(Before),TEXT("southern deployment reload"))) return false;
        Issue(ETacticalCommand::AutoBattle);
        for(int C=0;C<80 && State->Journey.stage==JourneyStage::Battle;++C)
        {AdvanceRealtime(12.1f);AdvancePresentation(60);DismissGrandMoment();}
        if(IsAutoBattle()) StopAutoBattle();
        if(!Check(State->Journey.won && CanIssue(ETacticalCommand::Continue),TEXT("southern victory"))) return false;
        Issue(ETacticalCommand::Continue);
    }
    if(!Check(State->Journey.stage==JourneyStage::Complete && !CanIssue(ETacticalCommand::Continue) &&
        ExportSession(Before) && ImportSession(Before),TEXT("Chibi ending"))) return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_XUZHOU: PASS (campaign to Chibi, realtime auto, chapter transitions and save35)"));return true;
}
