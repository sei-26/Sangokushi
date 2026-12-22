#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyBattleMomentum.hpp"
#include "JourneySave.hpp"
#include "TacticalMissionResponse.h"
#include "TacticalCampaignFlow.h"
using namespace frontline;
bool ATacticalField::PrepareWarCampaignPreview(int Phase)
{
    if(Phase<0 || Phase>4) return false;
    if(Phase==2) return PrepareCampaignArcPreview(3);
    if(Phase==3) return PrepareCommandFocusPreview(5);
    if(Phase==4) return PrepareCampaignArcPreview(5);
    if(!PrepareCampaignArcPreview(0)) return false;
    auto& J=State->Journey;
    // Boundary fixture after the real Prelude, Guangzong and Bianshui journey.
    const int positions[]={Campaign::At(8,6),Campaign::At(10,7),Campaign::At(8,8),Campaign::At(9,6),Campaign::At(10,6)};
    for(int A=0;A<5;++A) J.world.armies[A].tile=J.world.armies[A].target=positions[A];
    J.world.armies[3].troops=50;J.world.armies[3].morale=70;J.world.armies[4].morale=50;
    J.chain.Reset(J.world);J.RefreshIntelligence();State->Orders.clear();State->Input=ETacticalInput::Select;
    State->Selected=0;State->Target=3;State->bAutoBattle=false;State->Realtime.Reset();State->bNoPlayback=false;Refresh();
    State->TerrainSnapshot.Reset();BuildTerrain();
    if(Phase==0) return !State->HUD.BattleChoices.IsEmpty();
    if(!UseBattleChoice(0,State->BattleChoiceVersion)) return false;
    AdvancePresentation(60);DismissGrandMoment();return J.battleReview.momentum.broken!=0;
}
bool ATacticalField::WarCampaignSmokeTest()
{
    auto Check=[](bool B,const TCHAR* Why){if(!B) UE_LOG(LogTemp,Error,TEXT("GUNYU_WAR_CAMPAIGN: FAIL %s"),Why);return B;};
    if(!Check(PrepareWarCampaignPreview(0),TEXT("actual campaign reaches an eligible flag and legal proposal"))) return false;
    if(!Check(State->HUD.bMomentumEnabled && State->HUD.BattleChoices[0].Outcome.Contains(TEXT("動揺")),TEXT("a visible prospective ripple appears in the ordinary tactic comparison"))) return false;
    const auto Neighbour=JourneyText(State->Journey.world.generals[State->Journey.world.armies[4].general].name);
    if(!Check((State->HUD.BattleChoices[0].MomentumTargets&(1<<4)) && State->HUD.BattleChoices[0].Detail.Contains(Neighbour) &&
        State->HUD.EnemyCounter.Contains(TEXT("士気−12")),TEXT("the ordinary card and selected enemy explain the observed ripple and its actual rule"))) return false;
    for(auto& C:State->Journey.intelligence[0].contacts) if(C.id==4) C.current=false;
    Refresh();
    if(!Check(!(State->HUD.BattleChoices[0].MomentumTargets&(1<<4)),TEXT("a stale neighbour disappears from card hover targets"))) return false;
    State->Journey.RefreshIntelligence();Refresh();
    std::vector<std::uint8_t> Before,After;if(!ExportSession(Before)) return false;Refresh();
    if(!Check(ExportSession(After) && Before==After,TEXT("chronicle and forecasts never change the session"))) return false;
    if(!Check(UseBattleChoice(0,State->BattleChoiceVersion),TEXT("the actual legal paid tactic executes through its ordinary button"))) return false;
    AdvancePresentation(60);DismissGrandMoment();auto& J=State->Journey;
    bool Shaken=false;for(const auto& E:J.lastChain.events) for(const auto& C:E.changes) if(C.army==4 && C.morale==50-MomentumMoraleLoss) Shaken=true;
    if(!Check(J.battleReview.momentum.broken && J.battleReview.momentum.actor==0 && Shaken,TEXT("real tactics shake a nearby enemy without extra player actions"))) return false;
    if(!Check(ReadMissionResponse().Caption.Contains(TEXT("指揮の旗")),TEXT("actual playback returns the flag's effect through its officer"))) return false;
    if(!Check(ReadMissionResponse().Reply.Contains(Neighbour),TEXT("the response names the actual observed shaken enemy instead of an anonymous effect"))) return false;
    if(!Check(ExportSession(Before) && ImportSession(Before) && State->Journey.battleReview.momentum.broken,TEXT("the earned effect survives save30"))) return false;
    if(!Check(PrepareWarCampaignPreview(2) && State->HUD.CampaignChapters.Num()==12 && State->HUD.CampaignChapters[3].bCompleted &&
        !State->HUD.CampaignChapters[4].bCompleted && State->HUD.CampaignChapters[4].Memory.IsEmpty(),TEXT("chronicle uses actual four-battle history and leaves future outcomes unknown"))) return false;
    if(!Check(PrepareWarCampaignPreview(4),TEXT("actual third battle reaches its paid victory"))) return false;
    const int Day=State->Journey.world.day;
    if(!Check(gunyuflow::AdvanceBianshui(this) && State->Journey.mission==YangrenMission && State->Journey.stage==JourneyStage::Preparation && State->Journey.world.day==Day+365 && CanIssue(ETacticalCommand::Deploy),
        TEXT("one input reaches the next council through the normal historical transition"))) return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_WAR_CAMPAIGN: PASS (actual campaign, observed forecasts, paid wave, visible response, save30, immutable history, future privacy and one-input next council)"));return true;
}
bool ATacticalController::CampaignChronicleSmokeTest()
{
    if(!Field->WarCampaignSmokeTest()) return false;
    std::vector<std::uint8_t> Before,After;if(!Field->ExportSession(Before)) return false;
    const bool WasEpisode=bEpisodeOpen;const int Page=EpisodePage;ToggleCampaignChronicle();
    const bool Valid=bCampaignChronicleOpen && Field->RealtimePaused() && Field->ExportSession(After) && Before==After && bEpisodeOpen==WasEpisode && EpisodePage==Page;
    ToggleCampaignChronicle();
    UE_LOG(LogTemp,Display,TEXT("GUNYU_CAMPAIGN_CHRONICLE: %s (paused read-only overview, preserved dialogue and no progress mutation)"),Valid ? TEXT("PASS"):TEXT("FAIL"));return Valid;
}
