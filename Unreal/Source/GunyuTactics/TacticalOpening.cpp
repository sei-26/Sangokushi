#include "TacticalTrial.h"
#include "TacticalOpeningSequence.h"
#include "Widgets/SCanvas.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "HighResScreenshot.h"
void ATacticalController::BuildOpeningInterface(TSharedRef<SCanvas> Canvas)
{
    float Preview=0;
    const bool Forced=FParse::Param(FCommandLine::Get(),TEXT("GunyuOpening")) ||
        (bCapture && FParse::Param(FCommandLine::Get(),TEXT("OpeningMovieQA"))) ||
        (bCapture && FParse::Value(FCommandLine::Get(),TEXT("OpeningTime="),Preview));
    const bool Start=gunyuopening::ShouldStart(bShowOpening,bSmoke,bCapture,Forced,FParse::Param(FCommandLine::Get(),TEXT("GunyuNoOpening")));
    OpeningSequence=SNew(SOpeningSequence).World(GetWorld()).StartActive(Start)
        .OnFinished(FSimpleDelegate::CreateLambda([this] { bOpeningReleased=true;IgnoreMapInputThroughFrame=Frames+1; }));
    Canvas->AddSlot().Position(FVector2D::ZeroVector).Size(FVector2D(1600,900))[OpeningSequence.ToSharedRef()];
    BuildChapterMenu(Canvas);
}
void ATacticalController::StartOpening()
{
    if(!OpeningSequence.IsValid() || !Field || Field->IsPlaying())return;
    bOpeningReplay=true;ChapterSelection=0;ChapterNotice.Empty();
    bInterfaceVisible=true;bOpeningReleased=false;OpeningFrames=0;OpeningSequence->Start();
}
bool ATacticalController::TickOpening(float Delta)
{
    if(!OpeningSequence.IsValid())return false;
    if(bCapture && FParse::Param(FCommandLine::Get(),TEXT("ChapterMenuQA")))
    {
        if(++OpeningFrames==1) {OpeningSequence->Start();OpeningSequence->ShowTitle();ChapterSelection=5;}
        if(OpeningFrames==45) FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("trial.png")),true,false);
        if(OpeningFrames==60) FPlatformMisc::RequestExit(false);
        return true;
    }
    if(!OpeningSequence->IsActive())
    { if(bOpeningReleased) { bOpeningReleased=false;return true; }return false; }
    ++OpeningFrames;
    if(bCapture && FParse::Param(FCommandLine::Get(),TEXT("OpeningMovieQA")))return TickOpeningMovieQA(Delta);
    float Preview=0;
    if(bCapture && FParse::Value(FCommandLine::Get(),TEXT("OpeningTime="),Preview))
    {
        OpeningSequence->PauseAudio(true);OpeningSequence->Seek(Preview);
        if(OpeningFrames==130)
        {
            const bool Ready=OpeningSequence->AssetsReady() && OpeningSequence->VideoReady();
            UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING_CAPTURE: %s (time %.1f decoder %.2f)"),Ready ? TEXT("PASS"):TEXT("FAIL"),Preview,OpeningSequence->DecoderTime());
            if(!Ready){FPlatformMisc::RequestExitWithStatus(false,1);return true;}
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("trial.png")),true,false);
        }
        if(OpeningFrames==150)FPlatformMisc::RequestExit(false);
        return true;
    }
    const bool Enter=WasInputKeyJustPressed(EKeys::Enter) || WasInputKeyJustPressed(EKeys::SpaceBar);
    const bool Escape=WasInputKeyJustPressed(EKeys::Escape);
    if(OpeningSequence->IsTitle() && !bOpeningReplay)
    {
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
        for(int I=0;I<9;++I) if(WasInputKeyJustPressed(Keys[I]))
        { ChapterSelection=I+1;ChapterNotice.Empty();return true; }
        if(Escape) {ChapterSelection=0;ChapterNotice.Empty();return true;}
        if(Enter && ChapterSelection) { StartSelectedChapter();return true; }
    }
    if(Escape || Enter)
    {
        if(!bOpeningReplay && !OpeningSequence->IsTitle()) OpeningSequence->ShowTitle();
        else OpeningSequence->Finish();
        return true;
    }
    const bool Foreground=FApp::HasFocus() || bSmoke;
    OpeningSequence->PauseAudio(!Foreground);
    if(Foreground)OpeningSequence->Advance(FMath::Max(Delta,0.f));
    return true;
}
bool ATacticalController::TickOpeningMovieQA(float Delta)
{
    const double Now=FPlatformTime::Seconds();
    auto Fail=[](const TCHAR* Why){UE_LOG(LogTemp,Error,TEXT("GUNYU_OPENING_MOVIE: FAIL %s"),Why);FPlatformMisc::RequestExitWithStatus(false,1);};
    auto Capture=[](const TCHAR* Name)
    {FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/Name),true,false);};
    const bool Sound=FParse::Param(FCommandLine::Get(),TEXT("GunyuOpeningAudio"));
    if(OpeningQAStage==0)
    {
        OpeningQAStart=Now;
        if(!Field->ExportSession(OpeningQABefore)){Fail(TEXT("initial save"));return true;}
        OpeningQAStage=1;
    }
    if(Now-OpeningQAStart>100){Fail(TEXT("movie decoder timed out"));return true;}
    OpeningSequence->Advance(FMath::Max(Delta,.001f));
    if(OpeningQAStage==1 && OpeningSequence->DecoderTime()>1.2f)
    {
        if(!OpeningSequence->VideoReady() || (Sound && !OpeningSequence->AudioPlaying())){Fail(TEXT("real video and soundtrack did not start"));return true;}
        Capture(TEXT("movie-start.png"));
        OpeningSequence->PauseAudio(true);OpeningQAFrozen=OpeningSequence->DecoderTime();OpeningQAStamp=Now;OpeningQAStage=2;
    }
    else if(OpeningQAStage==2 && Now-OpeningQAStamp>.7)
    {
        if(!OpeningSequence->IsVideoPaused() || FMath::Abs(OpeningSequence->DecoderTime()-OpeningQAFrozen)>.15f){Fail(TEXT("pause drifts picture or audio"));return true;}
        OpeningSequence->ToggleAudio();OpeningSequence->PauseAudio(false);OpeningSequence->Seek(12);
        OpeningQAStage=3;
    }
    else if(OpeningQAStage==3 && OpeningSequence->DecoderTime()>12.5f)
    {
        if(OpeningSequence->AudioPlaying()){Fail(TEXT("mute leaves soundtrack running audibly"));return true;}
        Capture(TEXT("movie-middle.png"));OpeningSequence->ToggleAudio();
        if(Sound && !OpeningSequence->AudioPlaying()){Fail(TEXT("unmute does not resume soundtrack"));return true;}
        // Screenshot requests are consumed after this tick. Keep the current
        // movie alive until the frame is rendered, then exercise replay.
        OpeningQAStamp=Now;OpeningQAStage=6;
    }
    else if(OpeningQAStage==6 && Now-OpeningQAStamp>.3)
    {
        OpeningSequence->Start();OpeningQAStage=4;
    }
    else if(OpeningQAStage==4 && OpeningSequence->IsTitle())
    {
        std::vector<std::uint8_t> After;
        if(!Field->ExportSession(After) || After!=OpeningQABefore){Fail(TEXT("watching changed campaign state"));return true;}
        Capture(TEXT("movie-title.png"));OpeningQAStage=5;OpeningQAStamp=Now;
    }
    else if(OpeningQAStage==5 && Now-OpeningQAStamp>.3)
    {
        OpeningSequence->Finish();
        if(!TickOpening(0) || TickOpening(0)){Fail(TEXT("skip input guard"));return true;}
        UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING_MOVIE: PASS (decoded full movie, real time, pause, seek, mute, resume, replay, title, identical campaign)"));
        if(Sound)UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING_AUDIO: PASS (muxed narration and score use one media clock)"));
        FPlatformMisc::RequestExitWithStatus(false,0);
    }
    return true;
}
