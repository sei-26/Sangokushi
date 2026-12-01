#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneySave.hpp"
#include "JourneyArchive.hpp"
using namespace frontline;
void ATacticalField::PrepareReliefStoryPreview(int Variant)
{
    PrepareReliefPreview(Variant==3 ? 1:Variant);
    if(Variant==1 || Variant==3)
    {
        // Isolate the explicitly coordinated move from enemy collision in this QA fixture.
        State->Journey.world.armies[3].tile=State->Journey.world.armies[3].target=Campaign::At(13,12);
        State->Journey.world.armies[4].tile=State->Journey.world.armies[4].target=Campaign::At(13,2);
        State->Journey.RefreshIntelligence();Refresh();
    }
    CommitRelief();Issue(ETacticalCommand::Skip);
    if(Variant==3)
    {
        // Preserve a real v31 operation for the retry lesson. Its old occupancy
        // delay must remain reproducible, rather than changing a recorded outcome.
        std::vector<std::uint8_t> Current,Old;auto Save=std::make_unique<JourneySaveData>();
        if(!ExportSession(Current) || !DecodeJourneySave(Current,*Save)) { UE_LOG(LogTemp,Error,TEXT("GUNYU_RELIEF_LEGACY_FIXTURE: FAIL export"));return; }
        JourneyArchive Writer{false,Old};Writer.version=31;unsigned Magic=0x53594e47,Version=31,Checksum=0;
        Writer(Magic,Version,Checksum);Writer(*Save);Checksum=2166136261u;
        for(std::size_t I=12;I<Old.size();++I) { Checksum^=Old[I];Checksum*=16777619u; }
        for(int I=0;I<4;++I) Old[8+I]=std::uint8_t(Checksum>>(8*I));
        if(!ImportSession(Old)) { UE_LOG(LogTemp,Error,TEXT("GUNYU_RELIEF_LEGACY_FIXTURE: FAIL import"));return; }
    }
    if(Variant==1 || Variant==3)
    {
        Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip);
        if(Variant==3) { Issue(ETacticalCommand::RealtimeStep);Issue(ETacticalCommand::Skip); }
    }
    else { Issue(ETacticalCommand::EndTurn);Issue(ETacticalCommand::Skip); }
    if(Variant==0)
    {
        SelectOfficer(0);Issue(ETacticalCommand::Hold);Issue(ETacticalCommand::Skip);
        SelectOfficer(1);Issue(ETacticalCommand::Hold);Issue(ETacticalCommand::Skip);
        Issue(ETacticalCommand::EndTurn);Issue(ETacticalCommand::Skip);
    }
    else { Issue(ETacticalCommand::Withdraw);Issue(ETacticalCommand::Withdraw);Issue(ETacticalCommand::Skip); }
}
bool ATacticalController::ReliefStorySmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why) { if(!V) UE_LOG(LogTemp,Error,TEXT("GUNYU_RELIEF_STORY: FAIL %s"),Why);return V; };
    CloseEpisode();
    const int Mission=Field->FirstMission,Policy=Field->EnemyPolicy;
    const bool Council=Field->bStartWithCouncil,Realtime=Field->bRealtimeCommand,Legacy=Field->bLegacyJourney;
    auto Read=[this]() { auto S=std::make_unique<JourneySaveData>();std::vector<std::uint8_t> B;if(!Field->ExportSession(B) || !DecodeJourneySave(B,*S)) return std::unique_ptr<JourneySaveData>{};return S; };
    auto Contains=[this](const TCHAR* Text) { return EpisodeSnapshot.Lines.ContainsByPredicate([Text](const FDialoguePresentation& L) { return L.Text.Contains(Text); }); };
    Field->PrepareReliefStoryPreview(0);auto S=Read();
    if(!Check(S && S->journey.won && S->journey.history[2].review.relief.size()==1 && S->journey.history[2].review.relief[0].outcome==JourneyReliefOutcome::Held &&
        Field->Presentation().Journey.StoryFacts.Contains(TEXT("交代直後の更新で守備を確認")),TEXT("actual public handover and subsequent guard commands win with a checked aftermath fact"))) return false;
    OpenJourneyEntry();
    if(!Check(!bEpisodeOpen && Field->Presentation().Journey.CampaignChange.Contains(TEXT("張飛 → 劉備")),TEXT("role summary is visible without forcing another scene or blocking continuation"))) return false;
    OpenEpisode();
    if(!Check(EpisodeSnapshot.Lines.Num()==4 && EpisodeSnapshot.Lines[1].Speaker==0 && EpisodeSnapshot.Lines[2].Speaker==2 && EpisodeSnapshot.Lines[3].Speaker==3 &&
        Contains(TEXT("翼徳、守りは受け取った")) && Contains(TEXT("兄者の旗")),TEXT("actual successor and predecessor replace the generic ensemble aftermath"))) return false;
    std::vector<std::uint8_t> SceneBefore,SceneAfter;Field->ExportSession(SceneBefore);BuildInterface();StepEpisode(1);NovelHistoryText(0);Field->ExportSession(SceneAfter);
    if(!Check(SceneBefore==SceneAfter && Field->CanIssue(ETacticalCommand::Continue),TEXT("scene reading is immutable and keeps the real next chapter available"))) return false;
    CloseEpisode();Field->Issue(ETacticalCommand::TalkLiu);OpenOfficerNovel();
    if(!Check(bEpisodeOpen && bNovelPersonal && EpisodeSnapshot.Title==TEXT("帰陣の語らい ／ 劉備") && Contains(TEXT("両方に役目")),TEXT("Liu's actual relief reaction reaches the personal novel"))) return false;
    const auto Trust=S->journey.officerTrust;std::vector<std::uint8_t> Before,After;
    Field->ExportSession(Before);BuildInterface();NovelHistoryText(0);VisibleNovelText();Field->ExportSession(After);
    if(!Check(After==Before,TEXT("drawing the conversation and reading its history do not change the saved campaign"))) return false;
    for(int I=0;I<4;++I) { CloseEpisode();Field->Issue(ETacticalCommand::TalkZhang);OpenOfficerNovel(); }
    auto Repeated=Read();
    if(!Check(Repeated && Repeated->journey.officerTrust==Trust && Contains(TEXT("後ろには仲間の旗")),TEXT("Zhang remembers leaving under a comrade's cover; repeated reading grants no trust"))) return false;
    CloseEpisode();Field->Issue(ETacticalCommand::TalkGuan);OpenOfficerNovel();
    if(!Check(!Contains(TEXT("双方の責")),TEXT("an officer outside the explicit operation receives no invented participation"))) return false;
    Field->ExportSession(Before);CloseEpisode();
    if(!Check(Field->ImportSession(Before) && Field->Presentation().Journey.StoryFacts.Contains(TEXT("交代直後")),TEXT("settled evidence survives an actual field save/load"))) return false;
    Field->PrepareReliefStoryPreview(2);S=Read();Field->Issue(ETacticalCommand::TalkLiu);OpenOfficerNovel();
    if(!Check(S && S->journey.history[2].review.relief.size()==1 && S->journey.history[2].review.relief[0].outcome==JourneyReliefOutcome::Lost &&
        Field->Presentation().Journey.StoryFacts.Contains(TEXT("守備条件を満たせなかった")) && Contains(TEXT("人を入れれば守れる")) && !Contains(TEXT("両方に役目")),TEXT("actual exposed arrival gives failure facts and reflection instead of success praise"))) return false;
    CloseEpisode();OpenEpisode();
    if(!Check(EpisodeSnapshot.Lines.Num()==4 && Contains(TEXT("着けば守れると思った")) && !Contains(TEXT("二人の名")),TEXT("failed handover reaches the main scene without a success celebration"))) return false;
    CloseEpisode();Field->PrepareReliefStoryPreview(1);S=Read();Field->Issue(ETacticalCommand::TalkZhang);OpenOfficerNovel();
    if(!Check(S && S->journey.history[2].review.relief.size()==1 && S->journey.history[2].review.relief[0].outcome==JourneyReliefOutcome::Held && S->journey.history[2].review.relief[0].gapCycles==0 &&
        Field->Presentation().Journey.StoryFacts.Contains(TEXT("同じ合図で交代")) && Contains(TEXT("今日の結果まで笑って済ましちゃ")) && !Contains(TEXT("後ろには仲間の旗")),
        TEXT("real coordinated handoff is recorded, but withdrawing the overall battle retains Zhang's sober response"))) return false;
    CloseEpisode();OpenEpisode();
    if(!Check(Contains(TEXT("あの交代の直後は守れた")) && Contains(TEXT("あの交代は忘れねえ")) && !Contains(TEXT("空白のあと")),
        TEXT("the ensemble separates a real held handoff from the overall withdrawal, without inventing recovery or victory"))) return false;
    CloseEpisode();Field->FirstMission=Mission;Field->EnemyPolicy=Policy;Field->bStartWithCouncil=Council;Field->bRealtimeCommand=Realtime;Field->bLegacyJourney=Legacy;
    Field->Issue(ETacticalCommand::Restart);
    UE_LOG(LogTemp,Display,TEXT("GUNYU_RELIEF_STORY: PASS (public moves/guard/result, true held/lost facts and local success during withdrawal, named ensemble and personal novel, optional summary, immutable reading, continuation and save/load)"));return true;
}
