#include "TacticalTrial.h"
#include "TacticalAmbushRead.h"
using namespace frontline;

namespace
{
    // Controlled retreat for QA only. Concealment must still be earned by
    // the standing order through the normal command clock.
    void MoveScoutAway(StrategistJourney& J)
    {
        auto& Scout=J.world.armies[3];
        Scout.tile=Scout.target=Campaign::At(13,8);Scout.path.clear();
        ++J.world.revision;J.RefreshIntelligence();
    }
}

bool ATacticalField::PrepareAmbushCallPreview(bool bReady)
{
    SelectOfficer(1);
    if(!CanResumeDuty()) return false;
    Issue(ETacticalCommand::ResumeDuty);
    Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip);
    if(Presentation().AmbushCall!=EAmbushCall::Waiting) return false;
    if(!bReady) return true;
    MoveScoutAway(State->Journey);Refresh();
    Issue(ETacticalCommand::RealtimeStep);AdvancePresentation(60);
    return Presentation().AmbushCall==EAmbushCall::Ready;
}

bool ATacticalField::AmbushCallSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why) { if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_AMBUSH_CALL: FAIL %s"),Why);return V; };
    std::vector<std::uint8_t> Waiting,Ready,Again;
    Issue(ETacticalCommand::RealtimeStep);
    if(!Check(IsPlaying() && Presentation().AmbushCall==EAmbushCall::None,TEXT("wait for the actual movement"))) return false;
    Issue(ETacticalCommand::Skip);
    if(!Check(Presentation().AmbushCall==EAmbushCall::Waiting && !State->Journey.chain.concealed[1] &&
        Presentation().CommandGuide.Contains(TEXT("敵が離れたら")) && ExportSession(Waiting),TEXT("first observed wait after skip"))) return false;
    for(auto& Contact:State->Journey.intelligence[0].contacts) if(Contact.id==3 && Contact.current)
    {
        Contact.current=false;
        const bool Silent=gunyuambush::Current(*State)==EAmbushCall::None;
        Contact.current=true;
        if(!Check(Silent,TEXT("a remembered enemy cannot trigger a proximity report"))) return false;
    }
    Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip);
    if(!Check(Presentation().AmbushCall==EAmbushCall::None && !State->Journey.chain.concealed[1],
        TEXT("a continuous wait does not nag each turn"))) return false;
    for(bool Stop:{true,false})
    {
        if(!ImportSession(Waiting)) return false;
        MoveScoutAway(State->Journey);
        bPauseOnBattleAlert=true;State->Realtime.speed=5.;Refresh();
        Issue(ETacticalCommand::RealtimePause);AdvanceRealtime(2.41f);
        if(!Check(IsPlaying() && Presentation().AmbushCall==EAmbushCall::None && !RealtimePaused(),
            TEXT("no future readiness or pause during 5x playback"))) return false;
        if(!Stop) Issue(ETacticalCommand::RealtimeAlertPause);
        if(Stop) AdvancePresentation(60);else Issue(ETacticalCommand::Skip);
        if(!Check(RealtimePaused()==Stop && Presentation().AmbushCall==EAmbushCall::Ready &&
            Presentation().OfficerReply.Speaker<0 && Presentation().Officers[1].DutyBadge==TEXT("伏兵＋25％") &&
            State->Journey.chain.concealed[1] && !State->Journey.chain.spent[1] && State->Selected==1 &&
            State->Realtime.orders[1].kind==JourneyDirective::Ambush && ExportSession(Ready),
            TEXT("settled concealment follows the current alert setting with the same order"))) return false;
        Refresh();
        if(!Check(ExportSession(Again) && Ready==Again,TEXT("reading the call is free"))) return false;
        if(!Check(Presentation().BattleChoiceReason.Contains(TEXT("関羽は森に残そう")) &&
            Presentation().BattleChoiceReason.Contains(TEXT("劉備")),TEXT("no visible enemy suggests a free scout, not a missing card"))) return false;
        State->Realtime.Queue(State->Journey,0,JourneyDirective::Hold);Refresh();
        if(!Check(Presentation().BattleChoiceReason.Contains(TEXT("張飛")),TEXT("respect Liu Bei's standing order"))) return false;
        State->Realtime.Queue(State->Journey,2,JourneyDirective::Hold);Refresh();
        if(!Check(Presentation().BattleChoiceReason.Contains(TEXT("目標を見る")),TEXT("no idle scouts leaves the objective available"))) return false;
        State->Realtime.Cancel(0);State->Realtime.Cancel(2);Refresh();
        if(Stop)
        {
            Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip);
            if(!Check(Presentation().AmbushCall==EAmbushCall::None && State->Journey.chain.concealed[1],
                TEXT("holding concealment never repeats the ready message"))) return false;
        }
        if(!Check(ImportSession(Ready) && Presentation().AmbushCall==EAmbushCall::None &&
            State->Journey.chain.concealed[1],TEXT("loading keeps concealment without replaying the call"))) return false;
    }
    for(bool Delegate:{false,true})
    {
        if(!ImportSession(Waiting)) return false;
        MoveScoutAway(State->Journey);
        bPauseOnBattleAlert=true;State->Realtime.paused=false;
        if(Delegate) Issue(ETacticalCommand::AutoBattle);
        else State->Orders={{1,3,ChainTactic::Ambush,-1}};
        RunRealtimeCycle(false);
        Issue(ETacticalCommand::Skip);
        if(!Check(State->Journey.chain.concealed[1] && !RealtimePaused() &&
            Presentation().AmbushCall==EAmbushCall::None && (Delegate ? IsAutoBattle():State->Orders.size()==1),
            TEXT("delegation or a reserved tactic takes priority over an ambush pause"))) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("GUNYU_AMBUSH_CALL: PASS (wait once, actual rearm, 5x, optional pause, auto, queued tactics, skip and save/load)"));
    return true;
}
