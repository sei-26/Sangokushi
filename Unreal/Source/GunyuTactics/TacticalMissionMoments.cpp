#include "TacticalTrial.h"
#include "TacticalState.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "JourneyDefense.hpp"
#include "JourneyStrategicResponse.hpp"
#include "JourneyCampaignSupport.hpp"
#include "JourneyLuoyangGate.hpp"
#include "TacticalCinematicStyle.h"
#include "TacticalTacticImpact.h"
#include "TacticalChainFinish.h"
FMissionProgress ATacticalField::CaptureMissionProgress() const
{
    const auto& J=State->Journey;FMissionProgress P;
    P.CommandTurn=J.turn;
    P.MomentumBroken=J.battleReview.momentum.broken;P.MomentumSource=J.battleReview.momentum.source;P.MomentumActor=J.battleReview.momentum.actor;
    for(const auto& C:J.intelligence[0].contacts) if(C.current && (J.battleReview.momentum.affected&(1<<C.id))) P.MomentumSeenAffected|=1<<C.id;
    P.GuideOfficer=J.battleReview.campaign.escortBy;P.GuidedSteps=J.battleReview.campaign.guidedSteps;
    P.bBattle=J.stage==frontline::JourneyStage::Battle;P.bRescue=J.IsRescue();
    if(frontline::HasGuangzongVeterans(J) && J.world.generals[J.world.armies[7].general].tactic==frontline::Tactic::Rally)
    { P.VeteranOfficer=frontline::GuangzongVeteranOfficer(J);P.VeteranReadyDay=J.world.armies[7].tacticReadyDay;P.VeteranOrigin=frontline::YellowTurbanMission; }
    if(frontline::HasBianshuiSupport(J) && J.world.generals[J.world.armies[7].general].tactic==frontline::Tactic::Rally)
    { P.VeteranOfficer=frontline::BianshuiReliefOfficer(J);P.VeteranReadyDay=J.world.armies[7].tacticReadyDay;P.VeteranOrigin=frontline::CoalitionMission; }
    if(J.HasGrandBattle())
    {
        const auto& G=J.battleReview.grand;auto& B=P.Grand;
        B.bActive=true;B.bBattle=P.bBattle;B.bWon=J.won;B.Mission=J.mission;B.Goal=J.goal;
        B.bRetreat=J.coalitionPlan==frontline::CoalitionPlan::Protect;
        B.Opened=G.openedOn;B.Rallied=G.ralliedOn;B.Relieved=G.relievedOn;
        B.Rescued=G.coalition.rescuedOn;B.Returned=G.coalition.returnedOn;
        B.Counter=G.yangren.counterOn;B.Repelled=G.yangren.repelledOn;
    }
    if(HasLuoyangColumn(J))
    { auto& B=P.Grand;B.bActive=true;B.bBattle=P.bBattle;B.bWon=J.won;B.Mission=J.mission;B.Goal=J.goal;B.Opened=J.world.tiles[J.goal].owner==0 ? 1:0;B.FastEntry=J.battleReview.campaign.fastEntryOn;P.ColumnState=int(ReadLuoyangColumn(J).reason); }
    if(P.bBattle && J.campaignFlow)
        for(int Id=0;Id<3;++Id)
        {
            const auto& Duty=J.assignments[Id];
            if(!Duty.completed || Duty.duty==frontline::JourneyDuty::None) continue;
            const bool Ambush=Duty.duty==frontline::JourneyDuty::Ambush;
            P.CompletedDuties|=1<<Id;
            if(Ambush) P.AmbushDuties|=1<<Id;
            if(frontline::TacticChain::Living(J.world,Id) && J.world.armies[Id].tile==Duty.tile && (!Ambush || J.chain.concealed[Id]))
                P.PresentDuties|=1<<Id;
        }
    if(J.HasConvoy()) { P.Convoy=J.convoyStep;P.Total=int(J.ConvoyPath().size())-1;P.ConvoyNext=J.ConvoyPath()[FMath::Min(P.Convoy+1,P.Total)]; }
    if(J.Definition().kind==frontline::JourneyObjective::HoldPositions)
    {
        P.Held=J.heldTurns;P.Required=J.RequiredHoldTurns();
        P.PrimaryGoal=J.goal;P.SecondaryGoal=J.Definition().secondGoal;
        for(int Goal:{J.goal,J.Definition().secondGoal})
        {
            const auto C=frontline::ReadJourneyDefenseCheck(J,Goal);FBeaconDefenseProgress D;
            D.Goal=Goal;D.Guard=C.guard;D.Turn=C.turn;D.Reason=int(C.reason);
            D.bSecured=C.secured;D.bGuarded=C.guarded;D.bAttackSpent=C.attackSpent;P.DefenseChecks.Add(D);
        }
    }
    if(bRealtimeCommand) for(int A=0;A<3;++A)
        if(State->Realtime.orders[A].kind==frontline::JourneyDirective::March || State->Realtime.orders[A].kind==frontline::JourneyDirective::Attack) P.DirectedMovers|=1<<A;
    for(int I=0;I<int(J.battleReview.relief.size());++I)
        if(J.battleReview.relief[I].outcome==frontline::JourneyReliefOutcome::Held || J.battleReview.relief[I].outcome==frontline::JourneyReliefOutcome::Recovered) P.ConfirmedReliefs.Add(I);
    return P;
}
void ATacticalField::PublishMissionResponse()
{
    if(State->bNoPlayback || State->Beats.IsEmpty()) return;
    for(const auto& B:State->Beats) if(B.Kind!=EBattleCue::Stop && gunyucinema::IsTactic(B.Kind)) {MarkPlaytest(TEXT("tactic_completed"));break;}
    auto Response=State->Beats.Num()==2 ? gunyumission::ReadSupportCombo(State->Beats):gunyumission::ReadSupport(&State->Beats.Last());
    if(Response.Line.IsEmpty())
    {
        Response=gunyumission::ReadBattleMomentum(State->Beats);
    }
    if(Response.Line.IsEmpty())
    {
        Response=gunyumission::ReadTacticalPayoff(State->Beats);
    }
    if(Response.Line.IsEmpty()) Response=gunyutacticimpact::Settled(State->Beats);
    if(Response.Line.IsEmpty())
    {
        const auto& Beat=State->Beats.Last();
        Response=gunyumission::Read(&Beat,ReadRetryDefensePayoff(Beat));
        if(Response.Line.IsEmpty()) Response=gunyumission::ReadDuty(Beat);
    }
    if(Response.Line.IsEmpty() && State->Journey.stage==frontline::JourneyStage::Battle)
        Response=gunyufinish::Exchange(State->Beats,gunyufinish::Read(State->Beats));
    if(Response.Line.IsEmpty()) return;
    State->MissionResponse=MoveTemp(Response);State->MissionResponseRemaining=4.5f;
    const auto* Path=gunyuresponse::SoundPath(State->MissionResponse.Sound);
    if(Path && EffectsVolume>0) if(auto* Sound=LoadObject<USoundBase>(nullptr,Path))
        CueAudio=UGameplayStatics::SpawnSound2D(this,Sound,FMath::Clamp(EffectsVolume,0.f,1.f));
}
gunyuresponse::FRead ATacticalField::ReadMissionResponse() const
{
    if(IsPlaying() || State->GrandMomentRemaining>0 || State->Journey.stage!=frontline::JourneyStage::Battle || State->MissionResponseRemaining<=0) return {};
    auto R=State->MissionResponse;R.Weight=FMath::SmoothStep(0.f,.35f,State->MissionResponseRemaining);return R;
}
