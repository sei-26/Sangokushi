#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyAutoBattle.hpp"
#include "JourneySave.hpp"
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
    if(View<0 || View>4 || !PrepareCampaignArcPreview(3)) return false;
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
        if(View>=2 && !ResolveXu(J,View==2)) return false;
    }
    State->Orders.clear();State->Input=ETacticalInput::Select;State->Realtime.Reset();State->Selected=0;State->Target=3;
    State->bAutoBattle=State->bAutoCyclePending=false;State->bNoPlayback=false;
    State->TerrainSnapshot.Reset();BuildTerrain();Refresh();return true;
}
bool ATacticalField::XuzhouSmokeTest()
{
    auto Check=[](bool B,const TCHAR* Why){if(!B) UE_LOG(LogTemp,Error,TEXT("GUNYU_XUZHOU: FAIL %s"),Why);return B;};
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
