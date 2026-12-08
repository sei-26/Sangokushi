#include "TacticalTrial.h"
#include "TacticalOpeningSequence.h"
#include "TacticalOpeningRescue.h"
#include "Widgets/SCanvas.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "HighResScreenshot.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif
void ATacticalController::BuildOpeningInterface(TSharedRef<SCanvas> Canvas)
{
    float Preview=0;
    const bool Forced=FParse::Param(FCommandLine::Get(),TEXT("GunyuOpening")) ||
        (bCapture && FParse::Param(FCommandLine::Get(),TEXT("OpeningRescueReel"))) ||
        (bCapture && FParse::Value(FCommandLine::Get(),TEXT("OpeningTime="),Preview));
    const bool Start=gunyuopening::ShouldStart(bShowOpening,bSmoke,bCapture,Forced,FParse::Param(FCommandLine::Get(),TEXT("GunyuNoOpening")));
    OpeningSequence=SNew(SOpeningSequence).World(GetWorld()).StartActive(Start)
        .OnFinished(FSimpleDelegate::CreateLambda([this] { bOpeningReleased=true;IgnoreMapInputThroughFrame=Frames+1; }));
    Canvas->AddSlot().Position(FVector2D::ZeroVector).Size(FVector2D(1600,900))[OpeningSequence.ToSharedRef()];
}
void ATacticalController::StartOpening()
{
    if(!OpeningSequence.IsValid() || !Field || Field->IsPlaying())return;
    bInterfaceVisible=true;bOpeningReleased=false;OpeningFrames=0;OpeningSequence->Start();
}
bool ATacticalController::TickOpening(float Delta)
{
    if(!OpeningSequence.IsValid())return false;
    if(!OpeningSequence->IsActive())
    { if(bOpeningReleased) { bOpeningReleased=false;return true; }return false; }
    ++OpeningFrames;
    if(bCapture && FParse::Param(FCommandLine::Get(),TEXT("OpeningRescueReel")))
    {
        // Record actual Slate/game frames, not a separate reconstruction of the OP.
        // Three engine frames per output frame let the new time paint before capture.
        OpeningSequence->PauseAudio(true);
#if WITH_EDITOR
        if(OpeningFrames==120)FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        if(OpeningFrames<130)return true;
        const int Step=OpeningFrames-130,Frame=Step/3;
        constexpr int FrameCount=576; // 24 seconds, 24 fps: vignette + final title.
        if(Frame>=FrameCount)
        {
            const bool Ready=OpeningSequence->AssetsReady();
            UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING_RESCUE_REEL: %s (%d real frames)"),Ready ? TEXT("PASS"):TEXT("FAIL"),FrameCount);
            FPlatformMisc::RequestExitWithStatus(false,Ready ? 0:1);return true;
        }
        if(Step%3==0)OpeningSequence->Seek(gunyuopening::RescueStart+Frame/24.f);
        if(Step%3==1)
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("OpeningRescueReel")/FString::Printf(TEXT("frame-%04d.png"),Frame)),true,false);
        return true;
    }
    float Preview=0;
    if(bCapture && FParse::Value(FCommandLine::Get(),TEXT("OpeningTime="),Preview))
    {
        OpeningSequence->PauseAudio(true);
        OpeningSequence->Seek(Preview);
#if WITH_EDITOR
        if(OpeningFrames==120)FAssetCompilingManager::Get().FinishAllCompilation();
#endif
        if(OpeningFrames==130)
        {
            const bool Ready=OpeningSequence->AssetsReady();
            UE_LOG(LogTemp,Display,TEXT("GUNYU_OPENING_CAPTURE: %s (time %.1f)"),Ready ? TEXT("PASS"):TEXT("FAIL"),Preview);
            if(!Ready) {FPlatformMisc::RequestExitWithStatus(false,1);return true;}
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("trial.png")),true,false);
        }
        if(OpeningFrames==150)FPlatformMisc::RequestExit(false);
        return true;
    }
    if(WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::Enter) || WasInputKeyJustPressed(EKeys::SpaceBar))
    { OpeningSequence->Finish();return true; }
    const bool Foreground=FApp::HasFocus() || bSmoke;
    OpeningSequence->PauseAudio(!Foreground);
    if(Foreground)OpeningSequence->Advance(FMath::Max(Delta,0.f));
    return true;
}
