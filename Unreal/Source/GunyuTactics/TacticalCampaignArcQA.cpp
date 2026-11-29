#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyCampaignSupport.hpp"
#include "JourneyAutoBattle.hpp"
#include "Components/InstancedStaticMeshComponent.h"
using namespace frontline;
namespace
{
    bool ResolveArcBattle(StrategistJourney& J,bool StopAtCounter=false)
    {
        for(int C=0;C<60 && J.stage==JourneyStage::Battle;++C)
        {
            auto P=PlanJourneyAutoBattle(J);if(!P.tactics.empty()) J.Execute(P.tactics);
            if(J.stage==JourneyStage::Battle) P.movement.Resolve(J);
            if(StopAtCounter && J.battleReview.grand.yangren.counterOn && !J.battleReview.grand.yangren.repelledOn) return true;
        }
        return J.won;
    }
}
bool ATacticalField::PrepareCampaignArcPreview(int Phase)
{
    if(Phase<0 || Phase>5) return false;
    if(Phase==4)
    {
        if(!PrepareStrategicDepthPreview(0)) return false;
        auto& J=State->Journey;for(int A=0;A<3;++A) J.world.armies[A].troops=A==0 ? 600:610;
        J.RefreshIntelligence();Refresh();State->bNoPlayback=false;State->bAutoBattle=true;State->Realtime.paused=false;bPauseOnBattleAlert=true;
        RunRealtimeCycle(false);AdvancePresentation(60);return J.stage==JourneyStage::Battle && Presentation().Decision.bVisible;
    }
    Issue(ETacticalCommand::Skip);bLegacyJourney=false;bGrandHistoricalBattles=true;bStartWithCouncil=false;bRealtimeCommand=true;
    State->bNoPlayback=true;Issue(ETacticalCommand::Restart);auto& J=State->Journey;
    J.ResetCampaign();J.Meet();J.shortPrelude=J.grandCampaign=J.grandStrategyCampaign=J.coalitionBattleCampaign=J.yangrenStrategyCampaign=true;
    J.SelectDifficulty(JourneyDifficulty::Story);
    auto Deploy=[&] { State->BeforeBattle=std::make_unique<StrategistJourney>(J);return J.Prepare(J.CanPrepare(1) ? 1:0,0); };
    if(!Deploy() || !ResolveArcBattle(J) || !J.Continue() || !Deploy() || !J.ChooseGrandApproach(GrandApproach::RelieveLeft) ||
        !ResolveArcBattle(J) || !J.Continue() || !J.ChooseCoalitionPlan(CoalitionPlan::Protect) || !Deploy() ||
        !ResolveArcBattle(J)) return false;
    if(Phase==5)
    {State->Realtime.Reset();State->Orders.clear();State->bAutoBattle=State->bAutoCyclePending=false;State->bNoPlayback=false;Refresh();return J.won;}
    if(!J.Continue() || !J.Continue() || !Deploy() || !J.ChooseYangrenApproach(YangrenApproach::Forest)) return false;
    if(!HasBianshuiSupport(J)) return false;
    State->Realtime.Reset();State->bAutoBattle=State->bAutoCyclePending=false;State->bRealtimeInBattle=false;
    State->Orders.clear();State->Selected=0;State->Target=3;Refresh();
    if(Phase==1)
    {
        const int Officer=BianshuiReliefOfficer(J);
        J.world.armies[Officer].tile=J.world.armies[Officer].target=Campaign::At(3,8);J.world.armies[Officer].morale=60;
        J.world.armies[7].tile=J.world.armies[7].target=Campaign::At(4,8);J.RefreshIntelligence();Refresh();
        State->bNoPlayback=false;RunRealtimeCycle(true);AdvancePresentation(60);
    }
    if(Phase==2 || Phase==3)
    {
        if(!ResolveArcBattle(J,Phase==2)) return false;Refresh();
        if(Phase==2) if(const auto* Seen=J.intelligence[0].Find(8);Seen && Seen->current) SelectAt(Seen->observed.tile);
    }
    State->bNoPlayback=false;Refresh();return true;
}
bool ATacticalField::CampaignArcSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why) { if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_CAMPAIGN_ARC: FAIL %s"),Why);return V; };
    if(!Check(PrepareCampaignArcPreview(0) && HasBianshuiSupport(State->Journey) && Presentation().BattlePhases.Num()==3,
        TEXT("actual opening, Guangzong, Bianshui and saved rescue reach the new Yangren support company and phase rail"))) return false;
    std::vector<std::uint8_t> Before,After;if(!ExportSession(Before)) return false;
    BuildBattlePhases();Refresh();
    if(!Check(ExportSession(After) && Before==After && ImportSession(Before) && HasBianshuiSupport(State->Journey),
        TEXT("phase reading is immutable and the actual company identity survives version 26"))) return false;
    State->TerrainSnapshot.Reset();BuildTerrain();
    if(!Check(Tents->GetInstanceCount()>=6 && Tents->GetCollisionEnabled()==ECollisionEnabled::NoCollision,
        TEXT("Yangren's two staging areas add no movement blockers"))) return false;
    if(!Check(PrepareCampaignArcPreview(1) && ReadMissionResponse().Caption.Contains(TEXT("汴水")),
        TEXT("the actual paid support rally produces the earlier rescuer's response after playback"))) return false;
    if(!Check(PrepareCampaignArcPreview(2) && State->Journey.battleReview.grand.yangren.counterOn && Presentation().BattlePhase==2,
        TEXT("the real counterattack advances the same phase rail"))) return false;
    if(!Check(PrepareCampaignArcPreview(3) && State->Journey.won && Presentation().Journey.BattleResponse.Num()==3 &&
        Presentation().Journey.BattleResponse[1].Speaker==BianshuiReliefOfficer(State->Journey),
        TEXT("the complete journey returns the actual rescuer and protagonist to Yangren's aftermath"))) return false;
    Issue(ETacticalCommand::Continue);State->Journey.world.cities[0].food=State->Journey.world.cities[0].troops=0;State->PreparationChoice=1;
    Issue(ETacticalCommand::LuoyangGate);
    if(!Check(State->Journey.mission==LuoyangMission && State->PreparationChoice==0 && CanIssue(ETacticalCommand::Deploy),
        TEXT("the next historical battle supplies only basic needs and selects the affordable preparation"))) return false;
    if(!Check(PrepareCampaignArcPreview(4) && State->DecisionPaused.Kind==gunyudecision::EKind::MainForceWorn && RealtimePaused() &&
        State->Journey.stage==JourneyStage::Battle && CanIssue(ETacticalCommand::Withdraw),
        TEXT("real observed losses below 1800 stop for a decision instead of forcing a living army to lose"))) return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_CAMPAIGN_ARC: PASS (actual four-battle journey, rescued company, paid support, phase rail, counterattack, personal aftermath, saved identity, scenery and worn-force agency)"));return true;
}
