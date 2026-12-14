#include "TacticalTrial.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
bool ATacticalController::PrepareFirstExperiencePreview(int Phase,int Road)
{
    if(Phase<0 || Phase>5 || Road<0 || Road>1) return false;
    CloseEpisode();Field->Issue(ETacticalCommand::Skip);
    Field->bLegacyJourney=false;Field->bGrandHistoricalBattles=true;Field->bStartWithCouncil=true;
    Field->bRealtimeCommand=true;Field->FirstMission=0;Field->EnemyPolicy=0;
    Field->Issue(ETacticalCommand::Restart);bDetailedBattle=false;
    if(!Field->CanChooseFirstRoad()) return false;
    if(Phase==0)
    {
        int Page=0;FParse::Value(FCommandLine::Get(),TEXT("EncounterPage="),Page);
        if(Page<0 || Page>2)return false;
        for(int I=0;I<Page;++I)Field->Issue(ETacticalCommand::Dialogue);
    }
    if(Phase>0)
    {
        ChooseEncounterRoad(Road);
        if(!Field->Presentation().Journey.bPreparation) return false;
        CouncilElapsed=1000;
    }
    if(Phase>=2)
    {
        DeployNovelPlan();ResetBattleCamera();
        if(!Field->Presentation().bBattle) return false;
    }
    int FinishView=0;
    if(Phase==2 && Road==0 && FParse::Value(FCommandLine::Get(),TEXT("ChainFinish="),FinishView))
    {
        if(FinishView<0 || FinishView>3) return false;
        if(FinishView==3)
        {
            const auto First=Field->Presentation().OpeningOrder;
            if(!Field->UseFirstStrike(First.SoloVersion,First.SoloTarget)) return false;
            Field->Issue(ETacticalCommand::Skip);
        }
        if(!Field->UseBattleChoice(1,Field->Presentation().BattleChoiceVersion)) return false;
        Field->AdvancePresentation(FinishView==0 ? 5.1f:FinishView==1 ? 8.08f:15.f);
        NovelElapsed=1000;
        return FinishView<2 ? Field->IsPlaying():!Field->IsPlaying();
    }
    if(Phase>=3 && Road==0)
    {
        const auto First=Field->Presentation().OpeningOrder;
        if(!Field->UseFirstStrike(First.SoloVersion,First.SoloTarget)) return false;
        Field->AdvancePresentation(60);
        if(Phase==3 && FParse::Param(FCommandLine::Get(),TEXT("AmbushCall")))
            return Field->PrepareAmbushCallPreview(!FParse::Param(FCommandLine::Get(),TEXT("AmbushBlocked")));
        if(Phase==3 && FParse::Param(FCommandLine::Get(),TEXT("AcceptReply")))
        {
            if(Field->Presentation().OfficerReply.Speaker!=1 ||
               !Field->UseBattleChoice(0,Field->Presentation().BattleChoiceVersion)) return false;
            Field->AdvancePresentation(60);
            if(Field->Presentation().OfficerReply.Speaker!=2) return false;
        }
    }
    if(Phase>=4)
    {
        if(Field->Presentation().bAlertPause) Field->Issue(ETacticalCommand::RealtimeAlertPause);
        Field->Issue(ETacticalCommand::AutoBattle);
        for(int Cycle=0;Cycle<24 && Field->Presentation().bBattle;++Cycle)
        { Field->AdvanceRealtime(12.1f);Field->AdvancePresentation(60);Field->AdvanceRealtime(.1f);Field->AdvancePresentation(60); }
        if(Field->IsAutoBattle()) Field->StopAutoBattle();
        if(!Field->Presentation().Journey.bDebrief || !Field->Presentation().bWon) return false;
    }
    if(Phase==5) Field->RevealFirstReply();
    NovelElapsed=1000;return true;
}
