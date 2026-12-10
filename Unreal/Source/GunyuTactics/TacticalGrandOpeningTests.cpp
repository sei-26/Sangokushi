#include "TacticalTrial.h"
#include "TacticalOpeningSequence.h"
#include <limits>
bool ATacticalController::OpeningSmokeTest()
{
    auto Check=[](bool V,const TCHAR* Why){if(!V)UE_LOG(LogTemp,Error,TEXT("GUNYU_OPENING: FAIL %s"),Why);return V;};
    using namespace gunyuopening;
    if(!Check(ShouldStart(true,false,false,false,false) && !ShouldStart(true,true,false,false,false) &&
        !ShouldStart(true,false,true,false,false) && ShouldStart(false,false,true,true,false) && !ShouldStart(true,false,false,true,true),
        TEXT("startup and preview precedence")))return false;
    FTimeline T;T.Start();
    for(int I=0;I<ActCount;++I)
    { T.Seek(ActStarts[I]+1.3f);if(!Check(T.Read().Act==I && !T.Read().Narration.IsEmpty() && T.Read().Fade>0,TEXT("era, uprising, loss, failure, encounter, resolve")))return false; }
    T.Seek(2);if(!Check(T.Read().Narration.Contains(TEXT("一八四年")),TEXT("the film opens with the year")))return false;
    T.Seek(8);if(!Check(T.Read().Narration.Contains(TEXT("民")),TEXT("written captions retain the kanji")))return false;
    T.Seek(26);if(!Check(T.Read().Narration.Contains(TEXT("自らの策")),TEXT("the film ends on the protagonist's ambition")))return false;
    T.Seek(TitleReveal);if(!Check(T.Read().Narration.IsEmpty() && !T.Read().bTitle && Duration-TitleReveal>=3.f,TEXT("music and moving picture carry the title before menu controls appear")))return false;
    T.Seek(0);T.Advance(-1);T.Advance(std::numeric_limits<float>::quiet_NaN());
    if(!Check(T.Time()==0,TEXT("invalid time cannot advance")))return false;
    T.Advance(1000);if(!Check(T.Read().bTitle && T.IsActive(),TEXT("title waits for the player")))return false;
    T.Finish();T.Advance(3);if(!Check(!T.IsActive() && T.Time()==Duration,TEXT("closed timeline is stable")))return false;
    std::vector<std::uint8_t> Before,After;
    if(!Field->ExportSession(Before))return false;
    for(float Moment:ActStarts)
    {
        StartOpening();
        if(!Check(OpeningSequence.IsValid() && OpeningSequence->AssetsReady(),TEXT("local movie, poster and decoder resources exist")))return false;
        OpeningSequence->Seek(Moment);OpeningSequence->ToggleAudio();OpeningSequence->ToggleAudio();
        OpeningSequence->Finish();
        if(!Check(TickOpening(0) && !TickOpening(0),TEXT("skip consumes its input frame")))return false;
        if(!Check(Field->ExportSession(After) && Before==After,TEXT("replay and skip leave the campaign identical")))return false;
    }
    Field->PrepareOpeningPreview(false);Field->Issue(ETacticalCommand::Deploy);Field->Issue(ETacticalCommand::RealtimeMode);Field->Issue(ETacticalCommand::Sample);
    if(!Check(Field->Presentation().bBattle && !Field->Presentation().Orders.IsEmpty() && Field->ExportSession(Before),TEXT("real battle with pending tactics")))return false;
    StartOpening();OpeningSequence->Finish();TickOpening(0);
    if(!Check(Field->ExportSession(After) && Before==After,TEXT("movie entry preserves pending tactics and tactical clock")))return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING: PASS (narrative timeline, startup, movie resources, replay, six skips, saved campaign and live battle invariance)"));return true;
}
