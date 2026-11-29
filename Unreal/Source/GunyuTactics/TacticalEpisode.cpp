#include "TacticalTrial.h"
#include "JourneyMission.hpp"
FDialoguePresentation ATacticalController::CurrentEpisodeLine() const
{ return EpisodeSnapshot.Lines.IsValidIndex(EpisodePage) ? EpisodeSnapshot.Lines[EpisodePage]:FDialoguePresentation{}; }
void ATacticalController::OpenEpisode(bool bCoalition)
{
    if(!Field || Field->IsPlaying() || bSaveMenuOpen) return;
    const auto& Journey=Field->Presentation().Journey;
    const auto& Episode=bCoalition ? Journey.CoalitionEpisode:Journey.Episode;
    if(Episode.Lines.IsEmpty()) return;
    EpisodeSnapshot=Episode;EpisodeSeenKey=Episode.Key;bCoalitionEpisode=bCoalition;
    EpisodePage=0;NovelElapsed=NovelStageTime=NovelLineTime=0;NovelPreviousSpeaker=-1;bNovelPlan=bNovelMap=bNovelPersonal=false;bNovelHistory=false;bEpisodeOpen=true;bInterfaceVisible=true;
    bBattleLogOpen=bMarchPlanOpen=bTacticPickerOpen=false;CloseChainReview();
    IgnoreMapInputThroughFrame=Frames+1;
}
bool ATacticalController::CanOpenCoalitionFromEpilogue() const
{
    return !bCoalitionEpisode && !bNovelPersonal && !Field->Presentation().Journey.CoalitionEpisode.Lines.IsEmpty();
}
void ATacticalController::OpenJourneyEntry()
{
    const auto& P=Field->Presentation().Journey;
    if(!P.bCampaignFlow) { OpenEpisode();return; }
    if(P.bPreparation)
    {
        OpenEpisode();
        const int Mission=Field->Presentation().Mission;
        if(Mission!=frontline::YellowTurbanMission && Mission!=frontline::YangrenMission && Mission!=frontline::LuoyangMission) OpenNovelPlan();
    }
    else if(P.bDebrief) { CloseEpisode();EpisodeSeenKey=P.Episode.Key; }
    else OpenEpisode();
}
void ATacticalController::CloseEpisode()
{ bEpisodeOpen=false;bNovelPlan=bNovelMap=bNovelHistory=bNovelAdvice=false;IgnoreMapInputThroughFrame=Frames+1; }
void ATacticalController::ResolveCampaignSetback()
{
    if(!Field->CanIssue(ETacticalCommand::AcceptSetback)) return;
    Field->Issue(ETacticalCommand::AcceptSetback);
    OpenEpisode();
}
void ATacticalController::StepEpisode(int Direction)
{
    if(!bEpisodeOpen || bNovelHistory || bNovelPlan) return;
    NovelPreviousSpeaker=CurrentEpisodeLine().Speaker;NovelLineTime=0;NovelElapsed=0;
    if(Direction<0) EpisodePage=FMath::Max(0,EpisodePage-1);
    else if(EpisodePage+1<EpisodeSnapshot.Lines.Num()) ++EpisodePage;
    else CloseEpisode(); // Reading never deploys, changes a promise, advances history or grants trust.
}
void ATacticalController::HandleEpisodeKey(FKey Key)
{
    if(!bEpisodeOpen) return;
    if(bNovelPlan)
    {
        if(CouncilSceneVisible())
        {
            if(Key==EKeys::Left) { if(CouncilPage>0) { --CouncilPage;CouncilElapsed=1000;CouncilLineTime=0; }return; }
            if(Key==EKeys::Enter || Key==EKeys::SpaceBar || Key==EKeys::Right) { NextCouncilLine();return; }
            if(Key==EKeys::One || Key==EKeys::Two) { CouncilChoice(Key==EKeys::One ? 0:1);return; }
            if(Key==EKeys::M && !Field->Presentation().Journey.Map.CouncilRoles.IsEmpty()) { OpenCouncilMap();return; }
        }
        if(Key==EKeys::Escape) { if(bNovelMap) bNovelMap=false;else if(bCouncilLedger || bNovelAdvice) { bCouncilLedger=bNovelAdvice=false; }else bNovelPlan=false; }
        else if(Key==EKeys::A) { bNovelMap=false;bNovelAdvice=!bNovelAdvice; }
        else if(Key==EKeys::M) TogglePlanningMap();
        else if(Key==EKeys::R) TogglePlanningRoute();
        else if(Key==EKeys::One) SelectNovelPlan(0);
        else if(Key==EKeys::Two) SelectNovelPlan(1);
        else if(Key==EKeys::D) DeployNovelPlan();
        return;
    }
    if(Key==EKeys::Three && CanChooseLuoyangFromNovel() && Field->Presentation().CouncilProposals.Num()==3)
    { if(Field->UseCampaignCouncil(Field->Presentation().CouncilProposals[2])) OpenJourneyEntry();return; }
    if(Key==EKeys::One || Key==EKeys::Two) { ChooseNovelReply(Key==EKeys::One);return; }
    if(Key==EKeys::L) { bNovelHistory=!bNovelHistory;return; }
    if(Key==EKeys::Escape) { if(bNovelHistory) bNovelHistory=false;else CloseEpisode();return; }
    if(bNovelHistory) return;
    if(Key==EKeys::Left) { if(EpisodePage>0) { StepEpisode(-1);NovelElapsed=1000; } }
    else if(Key==EKeys::Enter || Key==EKeys::SpaceBar || Key==EKeys::Right) ReadNextNovel();
}
bool ATacticalController::UpdateEpisodeInput()
{
    const auto& E=Field->Presentation().Journey.Episode;
    const bool WasOpen=bEpisodeOpen;
    if(E.Key.IsEmpty()) { if(bEpisodeOpen) CloseEpisode();EpisodeSeenKey.Reset();return WasOpen; }
    if(bEpisodeOpen && EpisodeSnapshot.Key!=E.Key) CloseEpisode();
    // Show each newly entered council/aftermath once. QA captures opt in explicitly.
    if(!bCapture && !bSmoke && !bSaveMenuOpen && E.Key!=EpisodeSeenKey) OpenJourneyEntry();
    const bool Toggle=WasInputKeyJustPressed(EKeys::H) && !bSaveMenuOpen;
    if(Toggle) { if(bEpisodeOpen && bNovelPlan) bNovelPlan=false;else if(bEpisodeOpen) CloseEpisode();else OpenEpisode(); }
    if(!bEpisodeOpen && !bSaveMenuOpen && Field->Presentation().Journey.bPreparation && WasInputKeyJustPressed(EKeys::Enter))
    { OpenEpisode();OpenNovelPlan();return true; }
    if(!bEpisodeOpen && !bSaveMenuOpen && Field->CanIssue(ETacticalCommand::LuoyangGate) && WasInputKeyJustPressed(EKeys::Enter))
    { OpenEpisode();return true; }
    if(!bEpisodeOpen) return WasOpen || Toggle;
    for(const FKey& Key:{EKeys::Escape,EKeys::L,EKeys::Left,EKeys::Enter,EKeys::SpaceBar,EKeys::Right,EKeys::One,EKeys::Two,EKeys::Three,EKeys::D,EKeys::A,EKeys::M,EKeys::R})
        if(WasInputKeyJustPressed(Key)) { HandleEpisodeKey(Key);break; }
    return true;
}
