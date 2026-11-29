#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyCouncil.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyAutoBattle.hpp"
#include "Misc/FileHelper.h"
#include "TacticalMissionResponse.h"
#include "TacticalSoldierMotion.h"
using namespace frontline;
bool ATacticalField::PreparePacingDecisionPreview(int Phase)
{
    if(Phase<0 || Phase>6) return false;
    if(Phase==2 || Phase==3 || Phase==6)
    {
        if(!PrepareCampaignArcPreview(3) || !State->Journey.Continue()) return false;
        Refresh();
        if(Phase==2) return State->HUD.CouncilProposals.Num()==3;
        const auto Proposal=State->HUD.CouncilProposals[Phase==6 ? 1:0];
        if(!UseCampaignCouncil(Proposal)) return false;
        auto& J=State->Journey;State->BeforeBattle=std::make_unique<StrategistJourney>(J);
        if(!J.Prepare(0,0)) return false;
        if(Phase==6) {State->bNoPlayback=false;Refresh();State->TerrainSnapshot.Reset();BuildTerrain();return true;}
        for(int C=0;C<50 && J.stage==JourneyStage::Battle;++C)
        {
            auto P=PlanJourneyAutoBattle(J);if(!P.tactics.empty()) J.Execute(P.tactics);
            if(J.stage==JourneyStage::Battle) P.movement.Resolve(J);
        }
        State->bNoPlayback=false;Refresh();return J.won;
    }
    if(!PrepareCommandFocusPreview(3)) return false;
    auto& J=State->Journey;
    if(Phase==4) { State->Playtest.Start(true);MarkPlaytest(TEXT("unclear"));SamplePlaytest(30,false);Refresh();return true; }
    // Explicit tactical fixture after the real campaign: isolate the two entry rules.
    J.world.armies[0].tile=J.world.armies[0].target=J.goal;
    J.world.armies[1].tile=J.world.armies[1].target=Campaign::At(13,5);
    J.world.armies[2].tile=J.world.armies[2].target=Campaign::At(8,9);
    J.world.armies[5].tile=J.world.armies[5].target=Campaign::At(8,10);
    for(int A:{3,4}) J.world.armies[A].troops=0;
    J.chain.Reset(J.world);J.RefreshIntelligence();CheckLuoyangColumn(J);
    J.battleReview.campaign.columnMovedOn=0;J.battleReview.campaign.escortOn=0;J.battleReview.campaign.escortBy=-1;
    J.intelligence[0].visible.fill(Phase==0);State->Selected=2;State->Target=-1;
    State->Realtime.Reset();State->Orders.clear();State->Input=ETacticalInput::Select;
    if(Phase==5) J.chain.disordered[5]=true;
    Refresh();State->TerrainSnapshot.Reset();BuildTerrain();
    return Phase==5 ? ReadLuoyangColumn(J).reason==ColumnStop::Disorder:Phase==0 ? ReadLuoyangEntry(J).safe:CanGuideColumn(J,2);
}
bool ATacticalField::PacingDecisionSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why){if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_PACING_DECISION: FAIL %s"),Why);return V;};
    if(!Check(gunyumission::TacticalPayoffSmokeTest(),TEXT("tactic payoff requires observed ground gained or actual main-force movement"))) return false;
    gunyumotion::FCompany Foot,Cavalry;Cavalry.bCavalry=true;
    if(!Check(gunyumotion::FormationOffset(Cavalry,0,16).SizeSquared()>gunyumotion::FormationOffset(Foot,0,16).SizeSquared(),TEXT("cavalry uses visibly wider ranks than infantry"))) return false;
    if(!Check(PreparePacingDecisionPreview(5) && !Presentation().bColumnAidReady && Presentation().ColumnStatus.Contains(TEXT("混乱")),TEXT("a blocked army shows its cause and disables useless aid"))) return false;
    if(!Check(PreparePacingDecisionPreview(6) && State->Journey.world.armies[5].tile==Campaign::At(8,7),TEXT("Guan Yu's plan changes the real main-force route"))) return false;
    if(!Check(PreparePacingDecisionPreview(2),TEXT("actual campaign offers three council voices"))) return false;
    std::vector<std::uint8_t> Before,After;if(!ExportSession(Before)) return false;
    BuildCampaignCouncil();Refresh();
    if(!Check(ExportSession(After) && Before==After,TEXT("proposal reading is immutable"))) return false;
    const auto Proposal=State->HUD.CouncilProposals[0];
    if(!Check(UseCampaignCouncil(Proposal) && !UseCampaignCouncil(Proposal),TEXT("one choice rejects its stale repeated click"))) return false;
    if(!Check(State->Journey.battleReview.campaign.aim==CouncilAim::Rescue && ExportSession(Before) && ImportSession(Before),TEXT("the selected officer's plan survives a save"))) return false;
    if(!Check(PreparePacingDecisionPreview(0),TEXT("confirmed entry is readable"))) return false;
    auto& J=State->Journey;++J.turn;AdvanceLuoyangColumn(J);
    if(!Check(J.world.armies[5].tile==LuoyangEntry && J.battleReview.campaign.fastEntryOn==J.turn,TEXT("confirmed road finishes marching on the next command"))) return false;
    if(!Check(PreparePacingDecisionPreview(1),TEXT("uncertain road keeps paid escort available"))) return false;
    auto& Aid=State->Journey;const int Morale=Aid.world.armies[2].morale,Turn=Aid.turn,Food=Aid.world.cities[0].food,Revision=Aid.world.revision;
    if(!Check(UseColumnAid(2,Turn,Revision) && !UseColumnAid(2,Turn,Revision) && Aid.chain.spent[2] && Aid.world.armies[2].morale==Morale-8 && Aid.turn==Turn && Aid.world.cities[0].food==Food,TEXT("escort spends an ordinary action and morale, no free time or supplies"))) return false;
    AdvanceLuoyangColumn(Aid);
    if(!Check(Aid.battleReview.campaign.guidedSteps==1,TEXT("paid escort grants only the second actual step"))) return false;
    if(!Check(FPlaytestRecord::SmokeTest() && ExportSession(Before),TEXT("local recorder cap and counters"))) return false;
    State->Playtest.Start(true);MarkPlaytest(TEXT("unclear"));SamplePlaytest(15,false);FinishPlaytest();FString Json;
    if(!Check(FFileHelper::LoadFileToString(Json,*State->PlaytestPath) && Json.Contains(TEXT("\"synthetic_test\":true")) && ExportSession(After) && Before==After,TEXT("synthetic local report is separate from game saves"))) return false;
    if(!Check(PreparePacingDecisionPreview(3) && State->Journey.battleReview.campaign.aim==CouncilAim::Rescue && Presentation().Journey.BattleResponse.Num()==3,TEXT("chosen role returns through actual victory and personal aftermath"))) return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_PACING_DECISION: PASS (three plans, immutable reads, stale input, save27, confirmed entry, paid escort, actual aftermath, synthetic local record)"));return true;
}
