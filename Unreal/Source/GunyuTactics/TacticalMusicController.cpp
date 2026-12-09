#include "TacticalTrial.h"
#include "TacticalMusic.h"
#include "TacticalOpeningSequence.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "HighResScreenshot.h"

void ATacticalController::UpdateMusic(float Delta)
{
    if(!Music.IsValid() || !Field)return;
    const bool Opening=OpeningSequence.IsValid() && OpeningSequence->IsActive();
    const auto* Beat=Field->CurrentBeat();
    const bool Duck=bEpisodeOpen || bSaveMenuOpen || (Beat && Beat->Kind!=EBattleCue::March);
    Music->Update(Opening ? EGunyuMusic::Silence:ReadMusicScene(Field->Presentation()),Delta,Duck,!FApp::HasFocus());
}

bool ATacticalController::TickMusicQA(float Delta)
{
    const double Now=FPlatformTime::Seconds();
    auto Check=[](bool Good,const TCHAR* Why)
    {
        if(!Good){UE_LOG(LogTemp,Error,TEXT("GUNYU_MUSIC_QA: FAIL %s"),Why);FPlatformMisc::RequestExitWithStatus(false,1);}
        return Good;
    };
    if(!Music.IsValid())return Check(false,TEXT("director missing"));
    if(MusicQAStage==0)
    {
        if(!Check(Music->Ready() && Field->ExportSession(MusicQABefore),TEXT("four imported tracks and isolated campaign")))return true;
        FTacticalPresentation P;
        if(!Check(ReadMusicScene(P)==EGunyuMusic::Encounter,TEXT("encounter")))return true;
        P.Journey.bPreparation=true;
        if(!Check(ReadMusicScene(P)==EGunyuMusic::Council,TEXT("council")))return true;
        P.bBattle=true;P.bGrandBattle=true;
        if(!Check(ReadMusicScene(P)==EGunyuMusic::Battle,TEXT("first battle")))return true;
        P.Mission=1;
        if(!Check(ReadMusicScene(P)==EGunyuMusic::GrandBattle,TEXT("grand battle")))return true;
        P.bBattle=false;P.Journey.bDebrief=true;P.bWon=false;
        if(!Check(ReadMusicScene(P)==EGunyuMusic::Council,TEXT("defeat must not celebrate")))return true;
        P.bWon=true;
        if(!Check(ReadMusicScene(P)==EGunyuMusic::Encounter,TEXT("victory")))return true;
        if(!Music->Enabled())Music->Toggle();
        MusicQAStage=1;MusicQAStamp=Now;
    }
    const double Age=Now-MusicQAStamp;
    const int Stage=MusicQAStage;
    const auto Scene=Stage<=4 ? static_cast<EGunyuMusic>(Stage-1):EGunyuMusic::GrandBattle;
    Music->Update(Stage==10 ? EGunyuMusic::Silence:Scene,Delta,Stage==7,Stage==8);
    if(!Check(Music->PlayingCount()<=2,TEXT("at most two overlapping voices")))return true;
    if(Age<3.5)return true;
    if(Stage<=4)
    {
        if(!Check(Music->Current()==Scene && Music->PlayingCount()>=1 && Music->Gain()>.1f,TEXT("real track playback and crossfade")))return true;
        // Every supplied track crosses its actual end on a second real audio voice.
        if(MusicQAStarts==0){Music->SeekNearEndForQA();MusicQAStarts=Music->StartCount();MusicQAStamp=Now;return true;}
        if(!Check(Music->StartCount()>MusicQAStarts && Music->PlayingCount()>=1,TEXT("tail/head loop restarts real audio")))return true;
        MusicQAStarts=0;
        if(Stage==4)Music->Toggle();
    }
    if(Stage==5)
    {if(!Check(Music->Gain()<.001f,TEXT("mute")))return true;Music->Toggle();}
    if(Stage==6 && !Check(Music->Gain()>.4f,TEXT("unmute")))return true;
    if(Stage==7)
    {if(!Check(Music->Gain()<.3f,TEXT("tactic ducking")))return true;MusicQAPosition=Music->Position();MusicQAStarts=Music->StartCount();}
    if(Stage==8 && !Check(FMath::Abs(Music->Position()-MusicQAPosition)<.001f,TEXT("background pause freezes playback position")))return true;
    if(Stage==9)
    {if(!Check(Music->Position()>MusicQAPosition+2 && Music->StartCount()==MusicQAStarts,TEXT("resume without restart")))return true;MusicQAPosition=Music->Position();}
    if(Stage==10 && !Check(FMath::Abs(Music->Position()-MusicQAPosition)<.001f,TEXT("OP owns the soundtrack")))return true;
    if(Stage==11)
    {
        std::vector<std::uint8_t> After;
        if(!Check(Field->ExportSession(After) && After==MusicQABefore,TEXT("soundtrack cannot mutate story or orders")))return true;
        ToggleSaveMenu();
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("music-settings.png")),true,false);
    }
    if(Stage==12)
    {
        UE_LOG(LogTemp,Display,TEXT("GUNYU_MUSIC_QA: PASS (four real tracks, routing, loop overlaps, crossfade, mute, duck, focus/OP pause, resume, campaign invariance)"));
        FPlatformMisc::RequestExitWithStatus(false,0);return true;
    }
    ++MusicQAStage;MusicQAStamp=Now;return true;
}
