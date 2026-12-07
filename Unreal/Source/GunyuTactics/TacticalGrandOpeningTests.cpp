#include "TacticalTrial.h"
#include "TacticalOpeningSequence.h"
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
    FTimeline T;T.Start();
    for(int I=0;I<5;++I)
    { T.Seek(I*ActDuration+3);const auto R=T.Read();if(!Check(R.Act==I && !R.Narration.IsEmpty() && R.Fade>0 && !R.bTitle,TEXT("five distinct bounded cinematic acts")))return false; }
    T.Seek(0);T.Advance(-1);T.Advance(std::numeric_limits<float>::quiet_NaN());
    if(!Check(T.Time()==0,TEXT("negative or nonfinite deltas cannot move the film")))return false;
    T.Advance(1000);if(!Check(T.Read().bTitle && T.IsActive(),TEXT("natural ending waits on the title instead of starting the story")))return false;
    T.Finish();T.Advance(3);if(!Check(!T.IsActive() && T.Time()==Duration,TEXT("a dismissed film cannot advance")))return false;
    T.Start();if(!Check(T.Time()==0 && !T.Read().bTitle,TEXT("replay resets only the presentation")))return false;
    std::vector<std::uint8_t> Before,After;
    if(!Check(Field->ExportSession(Before),TEXT("real initial session is exportable")))return false;
    StartOpening();
    if(!Check(OpeningSequence.IsValid() && OpeningSequence->AssetsReady(),TEXT("cooked original panorama, four portraits and original score are available")))return false;
    if(FParse::Param(FCommandLine::Get(),TEXT("GunyuOpeningAudio")))
    {
        OpeningSequence->Advance(1.5f);
        if(!Check(OpeningSequence->AudioPlaying(),TEXT("original score is actually playing after the silent fade-in")))return false;
        OpeningSequence->ToggleAudio();
        if(!Check(!OpeningSequence->AudioPlaying(),TEXT("audio off releases the opening voice")))return false;
        OpeningSequence->ToggleAudio();
        if(!Check(OpeningSequence->AudioPlaying(),TEXT("audio on resumes the original score")))return false;
        UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING_AUDIO: PASS (real audio device, fade-in, off and resume)"));
    }
    for(int I=0;I<160;++I)TickOpening(.25f);
    if(!Check(OpeningSequence->IsTitle() && Field->ExportSession(After) && Before==After,
        TEXT("the whole opening and title advance no story, tactical clock, resource, order or save value")))return false;
    OpeningSequence->ToggleAudio();OpeningSequence->ToggleAudio();
    OpeningSequence->Finish();
    if(!Check(TickOpening(0) && !TickOpening(0),TEXT("the dismissal frame is consumed before ordinary input can resume")))return false;
    StartOpening();OpeningSequence->Advance(2);OpeningSequence->Finish();TickOpening(0);
    if(!Check(Field->ExportSession(After) && Before==After,TEXT("replay and early skip preserve the identical game session")))return false;
    Field->PrepareOpeningPreview(false);Field->Issue(ETacticalCommand::Deploy);Field->Issue(ETacticalCommand::RealtimeMode);Field->Issue(ETacticalCommand::Sample);
    if(!Check(Field->Presentation().bBattle && !Field->Presentation().Orders.IsEmpty() && Field->ExportSession(Before),TEXT("real ongoing battle with standing control and pending tactics")))return false;
    StartOpening();for(int I=0;I<40;++I)TickOpening(.25f);OpeningSequence->Finish();TickOpening(0);
    if(!Check(Field->ExportSession(After) && Before==After,TEXT("watching again during a real battle preserves reservations and tactical timing")))return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING: PASS (startup policy, five acts, title wait, original assets, actual session invariance, replay, skip and input-release guard)"));return true;
}
