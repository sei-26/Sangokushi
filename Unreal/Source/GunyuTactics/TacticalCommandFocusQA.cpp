#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalInfantry.h"
#include "JourneyAutoBattle.hpp"
#include "JourneyLuoyangGate.hpp"
using namespace frontline;
bool ATacticalField::PrepareCommandFocusPreview(int Phase)
{
    if(Phase==0 || Phase==1)
    {
        if(!PrepareCampaignArcPreview(2)) return false;
        auto& J=State->Journey;
        if(Phase==0)
        { for(int Tile:J.world.MapNeighbors(J.world.armies[0].tile))
              if(TacticChain::Free(J.world,Tile) && J.world.tiles[Tile].terrain!=Terrain::River && J.world.tiles[Tile].terrain!=Terrain::Sea && J.world.tiles[Tile].terrain!=Terrain::Mountain)
              { J.world.armies[8].tile=J.world.armies[8].target=Tile;break; }
          J.RefreshIntelligence();Refresh();
          const auto* F=State->HUD.CommandFocus.FindByPredicate([](const auto& V){return V.Kind==0 && V.Army==8;});return F && UseCommandFocus(*F); }
        return true;
    }
    if(Phase<2 || Phase>5 || !PrepareCampaignArcPreview(3)) return false;
    auto& J=State->Journey;if(!J.Continue() || !J.ChooseLuoyangPlan(LuoyangPlan::SouthGate)) return false;
    State->BeforeBattle=std::make_unique<StrategistJourney>(J);
    if(!J.Prepare(J.CanPrepare(1) ? 1:0,0)) return false;
    State->Realtime.Reset();State->Orders.clear();State->Selected=0;State->Target=3;State->bAutoBattle=false;Refresh();
    if(Phase>=3)
    {
        State->bNoPlayback=true;
        for(int C=0;C<40 && J.stage==JourneyStage::Battle;++C)
        {
            if(Phase==4 && J.world.tiles[J.goal].owner==0 && ReadLuoyangEntry(J).safe) break;
            auto P=PlanJourneyAutoBattle(J);if(!P.tactics.empty()) J.Execute(P.tactics);
            if(J.stage==JourneyStage::Battle) P.movement.Resolve(J);
            if(Phase==3 && J.world.tiles[J.goal].owner==0) break;
            if(Phase==4 && J.world.MapDistance(J.world.armies[5].tile,LuoyangEntry)<=2) break;
        }
    }
    State->bNoPlayback=false;Refresh();State->TerrainSnapshot.Reset();BuildTerrain();return HasLuoyangColumn(J);
}
bool ATacticalField::CommandFocusSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why) { if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_COMMAND_FOCUS: FAIL %s"),Why);return V; };
    if(!Check(PrepareCommandFocusPreview(0),TEXT("an observed real counterattack can be selected through the new command entry"))) return false;
    auto& J=State->Journey;
    if(!Check(State->Target==8 && RealtimePaused() && State->Orders.empty(),TEXT("selection pauses without queuing or firing a tactic"))) return false;
    std::vector<std::uint8_t> Before,After;if(!ExportSession(Before)) return false;
    BuildCommandFocus();Refresh();if(!Check(ExportSession(After) && Before==After,TEXT("reading roles never changes the saved session"))) return false;
    const int Day=J.world.day,Turn=J.turn,Revision=J.world.revision,Food=J.world.cities[0].food;
    const auto Support=*State->HUD.CommandFocus.FindByPredicate([](const auto& F){return F.Kind==1;});
    if(!Check(UseCommandFocus(Support) && State->Target==-1 && J.world.day==Day && J.turn==Turn && J.world.revision==Revision &&
        J.world.cities[0].food==Food && State->Orders.empty(),TEXT("support clears a stale enemy but grants no movement, tactics or supplies"))) return false;
    auto Stale=Support;++J.world.revision;Refresh();if(!Check(!UseCommandFocus(Stale),TEXT("changed conditions reject an old click"))) return false;
    J.world.armies[8].tile=J.world.armies[8].target=Campaign::At(14,2);J.RefreshIntelligence();Refresh();
    if(!Check(!State->HUD.CommandFocus.ContainsByPredicate([](const auto& F){return F.Kind==0 && F.Army==8;}),TEXT("an unseen cavalry location is never selected or revealed"))) return false;
    State->Orders={{0,3,ChainTactic::Feint,-1}};Refresh();
    if(!Check(!State->HUD.CommandFocus.ContainsByPredicate([](const auto& F){return F.bCanUse;}),TEXT("pending tactics retain their target and reservation"))) return false;
    if(!Check(PrepareCommandFocusPreview(2) && State->HUD.BattlePhases.Num()==3 && !State->HUD.ArrivalMemory.IsEmpty(),TEXT("new Luoyang deployment explains the carried main force and three phases"))) return false;
    gunyuinfantry::FBatches Ranks;BuildFollowingRanks(Ranks);
    if(!Check(Ranks.Cloth.Num()>72 && Ranks.Poles.Num()>2,TEXT("the public main force has representative following ranks and an actual gate"))) return false;
    if(!Check(PrepareCommandFocusPreview(3) && State->Journey.stage==JourneyStage::Battle && State->Journey.world.tiles[State->Journey.goal].owner==0,TEXT("opening the real gate still leaves a live escort battle"))) return false;
    if(!ExportSession(Before) || !ImportSession(Before) || !HasLuoyangColumn(State->Journey)) return false;
    if(!Check(PrepareCommandFocusPreview(5) && State->Journey.won && State->Journey.world.armies[5].tile==LuoyangEntry,
        TEXT("the real fifth battle finishes only after the main force enters"))) return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_COMMAND_FOCUS: PASS (observed counter, deliberate support, stale input, no free actions, privacy, reservations, saved gate, real entry and following ranks)"));return true;
}
