#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneySave.hpp"
using namespace frontline;
void ATacticalField::PrepareCoordinatedReliefPreview(int Variant)
{
    if(Variant==1) PrepareReliefApproachPreview(0);else PrepareReliefPreview(1);
    auto& J=State->Journey;
    J.world.armies[3].tile=J.world.armies[3].target=Campaign::At(13,12);
    J.world.armies[4].tile=J.world.armies[4].target=Campaign::At(13,2);
    J.RefreshIntelligence();Refresh();
    if(Variant==0) { Issue(ETacticalCommand::Cancel);Refresh(); }
    if(Variant==3) { CommitRelief();Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip); }
}
bool ATacticalField::CoordinatedReliefSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why) { if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_COORDINATED_RELIEF: FAIL %s"),Why);return V; };
    const int Mission=FirstMission,Policy=EnemyPolicy;const bool Council=bStartWithCouncil,Realtime=bRealtimeCommand,Legacy=bLegacyJourney;
    auto Bytes=[this]() { std::vector<std::uint8_t> B;ExportSession(B);return B; };
    PrepareCoordinatedReliefPreview(0);
    if(!Check(Presentation().MissionMarch.bCanRelief && !Presentation().MissionMarch.bCanIssue &&
        Presentation().MissionMarch.Label.Contains(TEXT("持ち場をつなぐ")),TEXT("a real guard has a visible relief entry instead of an unusable march shortcut"))) return false;
    State->Orders={{0,-1,ChainTactic::Oath,-1}};
    if(!Check(State->ChainSignal.Arm(State->Journey,State->Orders),TEXT("a third officer's real support tactic is reserved before opening relief"))) return false;Refresh();
    if(!Check(Presentation().MissionMarch.bCanRelief,TEXT("the guard entry stays available while a different officer's reservation is preserved"))) return false;
    const auto Before=Bytes();
    if(!Check(BeginTacticPositionComparison() && Bytes()==Before,TEXT("opening the actual comparison does not depart, refund actions or alter campaign data"))) return false;
    PrepareCoordinatedReliefPreview(1);
    State->Realtime.Queue(State->Journey,2,JourneyDirective::March,Campaign::At(10,10));
    State->Realtime.AppendWaypoint(State->Journey,2,Campaign::At(11,10));
    State->Orders={{0,-1,ChainTactic::Oath,-1}};
    if(!Check(State->ChainSignal.Arm(State->Journey,State->Orders),TEXT("fixture arms Liu's actual untargeted support tactic"))) return false;Refresh();
    const int Post=State->Journey.world.armies[2].tile,From=State->Journey.world.armies[1].tile;
    const auto Pending=Bytes();auto Expected=std::make_unique<JourneySaveData>();
    if(!Check(DecodeJourneySave(Pending,*Expected) && CanQueueGuardedReliefApproach(),TEXT("a distant unreserved successor may be called while the other officer's tactic stays reserved"))) return false;
    const int Staging=Presentation().Position.Relief.Approach.Staging;
    Expected->realtime.Queue(Expected->journey,2,JourneyDirective::Hold);
    Expected->realtime.Queue(Expected->journey,1,JourneyDirective::March,Staging);
    Expected->realtime.SetArrival(Expected->journey,1,JourneyArrival::Hold);Expected->realtime.paused=true;
    std::vector<std::uint8_t> ExpectedBytes;EncodeJourneySave(*Expected,ExpectedBytes);
    if(!Check(QueueGuardedReliefApproach() && Bytes()==ExpectedBytes && State->ChainSignal.Armed() &&
        State->Journey.world.armies[2].tile==Post && State->Journey.world.armies[1].tile==From && !State->Journey.guarding[2],
        TEXT("guarded preparation atomically changes only two standing orders and pauses; no instant guard or movement"))) return false;
    const auto Saved=Bytes();
    if(!Check(ImportSession(Saved) && Bytes()==Saved && State->Realtime.orders[2].kind==JourneyDirective::Hold,
        TEXT("prepared departure protection and the successor's route survive real session load"))) return false;
    State->ChainSignal.Cancel();State->Orders.clear();const auto Route=State->Realtime.Route(State->Journey,1);
    Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip);
    if(!Check(Route.size()>1 && State->Journey.world.armies[2].tile==Post && State->Journey.world.armies[1].tile==Route[1] &&
        State->Journey.battleReview.relief.empty(),TEXT("a real pulse moves the successor normally while the original guard stays, with no invented relief history"))) return false;
    PrepareCoordinatedReliefPreview(1);State->Orders={{2,3,ChainTactic::Feint,-1}};Refresh();const auto Reserved=Bytes();
    if(!Check(!CanQueueGuardedReliefApproach() && !QueueGuardedReliefApproach() && Bytes()==Reserved && Presentation().Position.Relief.Decision.Contains(TEXT("守備隊は戦法予約")),
        TEXT("a reserved outgoing guard cannot be silently repurposed for preparation"))) return false;
    PrepareCoordinatedReliefPreview(2);State->Orders={{2,3,ChainTactic::Feint,-1}};Refresh();const auto OutReserved=Bytes();
    if(!Check(!Presentation().Position.Relief.bCanIssue && !CommitRelief() && Bytes()==OutReserved,
        TEXT("a new outgoing reservation also blocks an already-open coordinated confirmation"))) return false;
    PrepareCoordinatedReliefPreview(2);State->Orders={{0,-1,ChainTactic::Oath,-1}};
    if(!Check(State->ChainSignal.Arm(State->Journey,State->Orders),TEXT("the successor can arm its real support tactic"))) return false;
    State->Orders.clear();const auto SignalReserved=Bytes();const auto SignalRead=ReadReliefOfficer(0);
    if(!Check(State->ChainSignal.Armed() && !SignalRead.bCanIssue && SignalRead.bReserved && !CommitRelief() && Bytes()==SignalReserved,
        TEXT("fresh confirmation respects a still-armed authorization even before the edited list is reconciled"))) return false;
    Refresh();if(!Check(!State->ChainSignal.Armed(),TEXT("the ordinary refresh then cancels the outdated signal without leaving a false blocker"))) return false;
    PrepareCoordinatedReliefPreview(2);const auto Ready=Bytes();
    for(int I=0;I<3;++I) { ReadReliefOfficer(0);BuildPresentation();RenderEffects(); }
    if(!Check(Bytes()==Ready && Presentation().Position.Relief.bSecured && Presentation().Position.Relief.Decision.Contains(TEXT("同じ合図")),
        TEXT("the observed same-pulse forecast is immutable and states real guard conditions"))) return false;
    if(!Check(CommitRelief() && !State->Journey.chain.moved[0] && !State->Journey.chain.moved[2],TEXT("coordination queues without moving or refunding either officer"))) return false;
    const auto Plan=State->Realtime.MarchPlan(State->Journey,0);
    if(!Check(Plan.complete && Plan.route.size()==2 && Plan.route.back()==Post,TEXT("the paired successor has a conditional displayed route instead of a false no-path blocker"))) return false;
    const auto Ordered=Bytes();if(!Check(ImportSession(Ordered),TEXT("pending coordinated plan survives a real save/load"))) return false;
    Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip);
    const auto& J=State->Journey;const auto& R=J.battleReview.relief.back();
    if(!Check(J.world.armies[2].tile==Campaign::At(9,9) && J.world.armies[0].tile==Post && J.heldTurns==2 &&
        !J.guarding[0] && R.coordinated && R.outcome==JourneyReliefOutcome::Held && R.gapCycles==0 && R.departedTurn==R.arrivedTurn,
        TEXT("actual movement, objective check and saved record confirm an uninterrupted handoff without a free arrival brace"))) return false;
    PrepareCoordinatedReliefPreview(2);CommitRelief();State->Realtime.Cancel(0);
    Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip);
    if(!Check(State->Journey.world.armies[2].tile==Post && State->Journey.battleReview.relief.back().outcome==JourneyReliefOutcome::Unconfirmed &&
        State->Realtime.orders[2].kind==JourneyDirective::Hold,TEXT("cancelling the successor stops its still-matching partner departure in a real pulse"))) return false;
    Issue(ETacticalCommand::Cancel);FirstMission=Mission;EnemyPolicy=Policy;bStartWithCouncil=Council;bRealtimeCommand=Realtime;bLegacyJourney=Legacy;Issue(ETacticalCommand::Restart);
    UE_LOG(LogTemp,Display,TEXT("GUNYU_COORDINATED_RELIEF: PASS (visible guard entry, atomic preparation, real movement/guard, reservations, exact save/load, actual same-pulse relief and cancellation)"));return true;
}
