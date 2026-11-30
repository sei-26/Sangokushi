#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyStrategyLegacy.hpp"
#include "JourneyMissionImpact.hpp"
#include "JourneySave.hpp"
#include "Misc/FileHelper.h"
using namespace frontline;
bool ATacticalField::PrepareStrategyExperiencePreview(int View)
{
    if(View<0 || View>5) return false;
    if(View==0 || View==4)
    {
        if(!PrepareStrategicDepthPreview(0)) return false;
        if(View==4) {State->Playtest.Start(true);State->Playtest.Answer(0,1);State->Playtest.Answer(1,0);}
        return true;
    }
    if(View==5) return PrepareGrandBattlePreview(YellowTurbanMission,4,0);
    if(View==1)
    {
        if(!PrepareGrandBattlePreview(YellowTurbanMission,0,1)) return false;
        auto& J=State->Journey;J.world.armies[0].tile=J.world.armies[0].target=Campaign::At(7,3);
        J.world.armies[8].tile=J.world.armies[8].target=GrandNorthPass;J.world.armies[8].troops=50;J.world.armies[8].morale=80;
        J.RefreshIntelligence();State->Target=8;State->Selected=0;State->Realtime.paused=true;Refresh();
        return !State->HUD.BattleChoices.IsEmpty();
    }
    if(!PrepareGrandBattlePreview(YellowTurbanMission,2,2)) return false;
    if(View==2) return State->Journey.won && State->Journey.battleReview.strategyConsequences;
    Issue(ETacticalCommand::Continue);
    if(!State->Journey.ChooseCoalitionPlan(CoalitionPlan::Advance)) return false;
    State->BeforeBattle.reset();State->PreparationChoice=State->Journey.CanPrepare(1) ? 1:0;Issue(ETacticalCommand::Deploy);Refresh();
    return State->Journey.HasCoalitionBattle() && HasGuangzongDispatch(State->Journey);
}
bool ATacticalField::StrategyExperienceSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why){if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_STRATEGY_EXPERIENCE: FAIL %s"),Why);return V;};
    if(!Check(PrepareStrategyExperiencePreview(0) && State->HUD.BattleChoices[0].Outcome.Contains(TEXT("前陣")),TEXT("ordinary cards connect real tactics to the mission role"))) return false;
    State->Playtest.Start(true);std::vector<std::uint8_t> Before,After;
    if(!Check(ExportSession(Before) && CanRatePlaytest() && RatePlaytest(0,1) && RatePlaytest(1,0) && !RatePlaytest(3,1) &&
        ExportSession(After) && Before==After,TEXT("optional feedback changes no game save, resources or time"))) return false;
    if(!Check(!ImportSession({}) && State->Playtest.bActive,TEXT("a rejected load keeps the opt-in recording alive"))) return false;
    if(!Check(ImportSession(Before) && !State->Playtest.bActive && CanRatePlaytest() && ExportSession(After) && Before==After,
        TEXT("valid load saves the current recording, preserves answers and keeps the loaded game unchanged"))) return false;
    if(!Check(RatePlaytest(2,1),TEXT("feedback can update its own completed local record"))) return false;
    FString Json;
    if(!Check(FFileHelper::LoadFileToString(Json,*State->PlaytestPath) && Json.Contains(TEXT("\"synthetic_test\":true")) &&
        Json.Contains(TEXT("\"goal_understood\":1")) && Json.Contains(TEXT("\"choice_owned\":0")) && Json.Contains(TEXT("\"result_understood\":1")),TEXT("actual QA record retains synthetic identity and explicit answers"))) return false;
    State->Playtest.Start(true);Issue(ETacticalCommand::Restart);
    if(!Check(!State->Playtest.bActive && CanRatePlaytest() && !State->PlaytestPath.IsEmpty(),TEXT("restart finishes and preserves the previous attempt's feedback record"))) return false;
    if(!Check(PrepareStrategyExperiencePreview(1) && State->HUD.BattleChoices[0].Outcome.Contains(TEXT("救援")) &&
        State->HUD.BattlePhases[0].Contains(TEXT("北")),TEXT("northern relief has its own mission prediction and phase"))) return false;
    if(!Check(PrepareStrategyExperiencePreview(2) && State->HUD.Journey.BattleResponse.Num()==3 &&
        State->HUD.Journey.BattleResponse[0].Speaker==0 && State->HUD.Journey.BattleResponse[1].Speaker==2,
        TEXT("actual victory returns differing personal responses before optional full conversation"))) return false;
    if(!Check(ExportSession(Before) && Before[4]==JourneySaveVersion && ImportSession(Before),TEXT("the earned result round-trips through save30"))) return false;
    if(!Check(PrepareStrategyExperiencePreview(3) && State->Journey.world.armies[7].troops==3200 &&
        State->HUD.ArrivalMemory.Contains(TEXT("曹操")),TEXT("earned central victory deploys the existing rear as Cao Cao's normal support"))) return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_STRATEGY_EXPERIENCE: PASS (mission roles, distinct strategy, actual personal consequences, save30, earned next-war support and optional synthetic feedback)"));return true;
}
