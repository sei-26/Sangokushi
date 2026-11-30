#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyLuoyangGate.hpp"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
void ATacticalField::TogglePlaytest()
{
    if(State->Playtest.bActive) { FinishPlaytest();Refresh();return; }
    State->Playtest.Start();State->PlaytestPath.Reset();MarkPlaytest(TEXT("start"));
    State->Playtest.ObserveBattle(State->Journey.stage==frontline::JourneyStage::Battle,State->Journey.won,State->Journey.mission,State->Journey.turn);
    State->Report=TEXT("10分の試遊記録を開始。迷ったらF7、終了はF8。操作の種類と時間をこのPCへ記録する。");Refresh();
}
void ATacticalField::MarkPlaytest(const FString& Kind)
{ State->Playtest.Mark(Kind,State->Journey.mission,State->Journey.turn); }
void ATacticalField::SamplePlaytest(float Delta,bool bInMenu)
{
    if(bInMenu || !State->Playtest.bActive) return;
    const auto& J=State->Journey;const bool Entry=frontline::HasLuoyangColumn(J) && J.stage==frontline::JourneyStage::Battle && J.world.tiles[J.goal].owner==0;
    State->Playtest.ObserveBattle(J.stage==frontline::JourneyStage::Battle,J.won,J.mission,J.turn);
    if(State->Playtest.Sample(Delta,State->HUD.bDecisionPaused,Entry,J.mission)) { FinishPlaytest();Refresh(); }
}
void ATacticalField::FinishPlaytest()
{
    if(!State || !State->Playtest.bActive) return;
    MarkPlaytest(TEXT("finish"));State->Playtest.bActive=false;
    const FString Folder=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Playtests"));
    IFileManager::Get().MakeDirectory(*Folder,true);
    const FString Path=FPaths::Combine(Folder,FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S-"))+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".json"));
    if(FFileHelper::SaveStringToFile(State->Playtest.Json(),*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    { State->PlaytestPath=Path;State->Report=TEXT("試遊記録をSaved/Playtestsへ保存した。"); }
    else State->Report=TEXT("試遊記録を保存できなかった。記録フォルダーを確認しよう。");
}
FString ATacticalField::PlaytestStatus() const
{
    const auto& R=State->Playtest;
    if(R.bActive) return FString::Printf(TEXT("試遊記録 %d:%02d / 10:00　迷ったらF7／終了F8"),int(R.Seconds)/60,int(R.Seconds)%60);
    return State->PlaytestPath.IsEmpty() ? TEXT("10分の試遊を記録。操作の種類・時間と、F7で記した迷いをローカル保存。"):
        TEXT("記録済み：Saved/Playtests/")+FPaths::GetCleanFilename(State->PlaytestPath);
}
void ATacticalField::EndPlay(const EEndPlayReason::Type Reason)
{ FinishPlaytest();Super::EndPlay(Reason); }
bool ATacticalField::CanRatePlaytest() const
{ return State && State->Playtest.bStarted && (State->Playtest.bActive || !State->PlaytestPath.IsEmpty()); }
int ATacticalField::PlaytestFeedback(int Question) const
{ return State && Question>=0 && Question<3 ? State->Playtest.Feedback[Question]:-1; }
bool ATacticalField::RatePlaytest(int Question,int Answer)
{
    if(!CanRatePlaytest() || !State->Playtest.Answer(Question,Answer)) return false;
    if(!State->Playtest.bActive && !FFileHelper::SaveStringToFile(State->Playtest.Json(),*State->PlaytestPath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
    { State->Report=TEXT("ふり返りを保存できなかった。記録フォルダーを確認しよう。");Refresh();return false; }
    MarkPlaytest(TEXT("feedback_")+FString::FromInt(Question));Refresh();return true;
}
