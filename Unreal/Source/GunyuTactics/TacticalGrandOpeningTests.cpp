#include "TacticalTrial.h"
#include "TacticalOpeningSequence.h"
#include "TacticalOpeningRescue.h"
#include <limits>
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
bool ATacticalController::OpeningSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why){if(!V)UE_LOG(LogTemp,Error,TEXT("GUNYU_OPENING: FAIL %s"),Why);return V;};
    using namespace gunyuopening;
    if(!Check(ShouldStart(true,false,false,false,false) && !ShouldStart(true,true,false,false,false) &&
        !ShouldStart(true,false,true,false,false) && ShouldStart(false,false,true,true,false) && !ShouldStart(true,false,false,true,true),
        TEXT("interactive startup, isolated QA, explicit preview and disable precedence")))return false;
    if(!Check(RescueEnd==Duration && !ReadRescue(0).bActive && !ReadRescue(Duration).bActive &&
        !ReadRescue(std::numeric_limits<float>::quiet_NaN()).bActive,TEXT("rescue presentation is bounded and rejects nonfinite time")))return false;
    const float BeatTimes[]={1.f,4.f,6.2f,9.f,12.5f,16.f,20.f};
    for(int I=0;I<7;++I)
    {
        const auto R=ReadRescue(RescueStart+BeatTimes[I]);
        if(!Check(R.bActive && int(R.Beat)==I && !R.Heading.IsEmpty() && !R.Line.IsEmpty() && !R.Speaker.IsEmpty(),
            TEXT("threat, reading, signal, flank, enemy turn, withdrawal and gratitude have distinct readable beats")))return false;
    }
    const auto Waiting=ReadRescue(RescueStart+5.5f),Moving=ReadRescue(RescueStart+10.f),Arrived=ReadRescue(RescueStart+11.9f);
    if(!Check(Waiting.ReadPath==1 && Waiting.Signal==0 && Waiting.Flank==0 && Waiting.Withdrawal==0 &&
        Moving.Flank>0 && Moving.EnemyTurn==0 && Moving.Withdrawal==0 && Arrived.Flank==1 && Arrived.EnemyTurn==0,
        TEXT("the command precedes motion; enemy reaction cannot precede flank arrival")))return false;
    const auto Turning=ReadRescue(RescueStart+12.5f),Escaping=ReadRescue(RescueStart+16.f),Home=ReadRescue(RescueStart+20.f);
    if(!Check(Turning.EnemyTurn>0 && !Turning.bRoadOpen && Turning.Withdrawal==0 &&
        Escaping.EnemyTurn==1 && Escaping.bRoadOpen && Escaping.Withdrawal>0 && !Escaping.bReunited &&
        Home.bReunited && Home.Withdrawal==1 && Home.Speaker==TEXT("劉備"),
        TEXT("the enemy clears the road before withdrawal; gratitude follows actual pictured reunion")))return false;
    if(!Check((FlankPosition(0)-FlankPosition(1)).Size()>150 &&
        (WithdrawalPosition(0)-WithdrawalPosition(1)).Size()>500 &&
        WithdrawalPosition(0)==WithdrawalPosition(-1) && WithdrawalPosition(1)==WithdrawalPosition(2),
        TEXT("the maneuver and returning column travel separate bounded terrain routes")))return false;
    FTimeline T;T.Start();
    for(int I=0;I<5;++I)
    { T.Seek(I*ActDuration+3);const auto R=T.Read();if(!Check(R.Act==I && !R.Narration.IsEmpty() && R.Fade>0 && !R.bTitle,TEXT("five distinct bounded cinematic acts")))return false; }
    T.Seek(DecisionEnd-.01f);const float BeforeFade=T.Read().Fade;
    T.Seek(DecisionEnd+.01f);
    if(!Check(BeforeFade>.99f && T.Read().Fade>.99f,TEXT("reading the pass and executing the rescue share one unbroken painted shot")))return false;
    T.Seek(RescueStart+20);const FString Outcome=T.Read().Narration;
    T.Seek(RescueStart+4);
    if(!Check(T.Read().Narration!=Outcome && ReadRescue(T.Time()).Withdrawal==0,TEXT("seeking back removes future success and recomputes the picture deterministically")))return false;
    T.Seek(0);T.Advance(-1);T.Advance(std::numeric_limits<float>::quiet_NaN());
    if(!Check(T.Time()==0,TEXT("negative or nonfinite deltas cannot move the film")))return false;
    T.Advance(1000);if(!Check(T.Read().bTitle && T.IsActive(),TEXT("natural ending waits on the title instead of starting the story")))return false;
    T.Finish();T.Advance(3);if(!Check(!T.IsActive() && T.Time()==Duration,TEXT("a dismissed film cannot advance")))return false;
    T.Start();if(!Check(T.Time()==0 && !T.Read().bTitle,TEXT("replay resets only the presentation")))return false;
    std::vector<std::uint8_t> Before,After;
    if(!Check(Field->ExportSession(Before),TEXT("real initial session is exportable")))return false;
    StartOpening();
    if(!Check(OpeningSequence.IsValid() && OpeningSequence->AssetsReady(),TEXT("cooked panorama, mountain pass, portraits, score and three cue sounds are available")))return false;
    const bool Sound=FParse::Param(FCommandLine::Get(),TEXT("GunyuOpeningAudio"));
    if(Sound)
    {
        OpeningSequence->Advance(1.5f);
        if(!Check(OpeningSequence->AudioPlaying(),TEXT("original score is actually playing after the silent fade-in")))return false;
        OpeningSequence->ToggleAudio();
        if(!Check(!OpeningSequence->AudioPlaying(),TEXT("audio off releases the opening voice")))return false;
        OpeningSequence->ToggleAudio();
        if(!Check(OpeningSequence->AudioPlaying(),TEXT("audio on resumes the original score")))return false;
    }
    for(int I=0;I<FMath::CeilToInt(Duration/.25f)+4;++I)TickOpening(.25f);
    if(!Check(OpeningSequence->IsTitle() && Field->ExportSession(After) && Before==After,
        TEXT("the whole opening and title advance no story, tactical clock, resource, order or save value")))return false;
    if(Sound && !Check(OpeningSequence->RescueCueCount()==3,TEXT("signal, march and reunion sounds each spawn exactly once on their own beat")))return false;
    OpeningSequence->ToggleAudio();OpeningSequence->ToggleAudio();
    OpeningSequence->Finish();
    if(!Check(TickOpening(0) && !TickOpening(0),TEXT("the dismissal frame is consumed before ordinary input can resume")))return false;
    StartOpening();OpeningSequence->Advance(2);OpeningSequence->Finish();TickOpening(0);
    if(!Check(Field->ExportSession(After) && Before==After,TEXT("replay and early skip preserve the identical game session")))return false;
    for(float Moment:BeatTimes)
    {
        StartOpening();OpeningSequence->Seek(RescueStart+Moment);OpeningSequence->Finish();TickOpening(0);
        if(!Check(Field->ExportSession(After) && Before==After,TEXT("skip during every rescue beat leaves no order, reward or story mutation")))return false;
    }
    if(Sound)
    {
        StartOpening();OpeningSequence->ToggleAudio();
        for(int I=0;I<FMath::CeilToInt(Duration/.25f)+4;++I)OpeningSequence->Advance(.25f);
        if(!Check(OpeningSequence->RescueCueCount()==0,TEXT("muted playback consumes cue times without creating late sounds")))return false;
        OpeningSequence->ToggleAudio();OpeningSequence->Advance(.1f);
        if(!Check(!OpeningSequence->AudioPlaying() && OpeningSequence->RescueCueCount()==0,TEXT("enabling audio on the final title cannot replay expired music or cues")))return false;
        OpeningSequence->Finish();TickOpening(0);
        StartOpening();OpeningSequence->Advance(Duration+1);
        if(!Check(OpeningSequence->RescueCueCount()==0,TEXT("a large stall skips old cues instead of dumping them on the title")))return false;
        OpeningSequence->Finish();TickOpening(0);
        UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING_AUDIO: PASS (real device, off/resume, three bounded cues, mute, title and large-stall guards)"));
    }
    Field->PrepareOpeningPreview(false);Field->Issue(ETacticalCommand::Deploy);Field->Issue(ETacticalCommand::RealtimeMode);Field->Issue(ETacticalCommand::Sample);
    if(!Check(Field->Presentation().bBattle && !Field->Presentation().Orders.IsEmpty() && Field->ExportSession(Before),TEXT("real ongoing battle with standing control and pending tactics")))return false;
    StartOpening();for(int I=0;I<FMath::CeilToInt(Duration/.25f)+4;++I)TickOpening(.25f);OpeningSequence->Finish();TickOpening(0);
    if(!Check(Field->ExportSession(After) && Before==After,TEXT("watching again during a real battle preserves reservations and tactical timing")))return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING: PASS (causal rescue, terrain routes, continuous shot, startup, title, assets, actual session invariance, replay, seven skips and input-release guard)"));return true;
}
