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
    if(View<0 || View>7 || !PrepareCampaignArcPreview(3)) return false;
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
        if(View>=2 && !ResolveXu(J,View==2 || View>=5)) return false;
    }
    if(View>=5)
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
    State->Orders.clear();State->Input=ETacticalInput::Select;State->Realtime.Reset();State->Selected=0;State->Target=3;
    if(View==6) {State->Selected=2;State->Target=4;}
    if(View==7) State->Selected=2;
    State->bAutoBattle=State->bAutoCyclePending=false;State->bNoPlayback=false;
    State->TerrainSnapshot.Reset();BuildTerrain();Refresh();return true;
}
bool ATacticalField::XuzhouSmokeTest()
{
    auto Check=[](bool B,const TCHAR* Why){if(!B) UE_LOG(LogTemp,Error,TEXT("GUNYU_XUZHOU: FAIL %s"),Why);return B;};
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
    if(!Check(PrepareXuzhouPreview(0) && State->HUD.Journey.Context.Contains(TEXT("194年")) &&
        State->HUD.CampaignChapters.Num()==6 && State->HUD.Journey.Episode.Title.Contains(TEXT("第三章")),TEXT("real earlier chapters unlock the new council and six-part chronicle"))) return false;
    std::vector<std::uint8_t> Before,After;
    if(!Check(ExportSession(Before) && Before[4]==JourneySaveVersion && ImportSession(Before) &&
        CanIssue(ETacticalCommand::Deploy),TEXT("new council saves, reloads and deploys through the ordinary action"))) return false;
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
    if(!Check(ExportSession(Before) && ImportSession(Before) && State->HUD.Journey.Episode.Title.Contains(TEXT("第三章")),TEXT("actual aftermath round-trips through save30"))) return false;
    Issue(ETacticalCommand::Continue);
    if(!Check(State->Journey.stage==JourneyStage::Complete && !CanIssue(ETacticalCommand::Continue) &&
        State->HUD.Journey.Heading.Contains(TEXT("第三章")),TEXT("chapter ends honestly at the implemented story boundary"))) return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_XUZHOU: PASS (actual campaign, council, native deployment, authored map, realtime auto, relief arrival, save30 and chapter ending)"));return true;
}
