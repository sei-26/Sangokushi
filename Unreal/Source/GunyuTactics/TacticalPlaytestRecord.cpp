#include "TacticalPlaytestRecord.h"
void FPlaytestRecord::Start(bool Synthetic)
{ *this={};bActive=bStarted=true;bSynthetic=Synthetic; }
bool FPlaytestRecord::Answer(int Question,int Value)
{
    if(!bStarted || Question<0 || Question>2 || (Value!=0 && Value!=1)) return false;
    Feedback[Question]=Value;return true;
}
bool FPlaytestRecord::Sample(double Delta,bool Decision,bool Entry,int Mission)
{
    if(!bActive || !FMath::IsFinite(Delta) || Delta<=0) return false;
    const double Part=FMath::Min(Delta,600.-Seconds);Seconds+=Part;
    if(Mission>=0) MissionSeconds.FindOrAdd(Mission)+=Part;
    if(Decision) DecisionSeconds+=Part;if(Entry) EntrySeconds+=Part;return Seconds>=600.;
}
void FPlaytestRecord::Mark(const FString& Kind,int Mission,int Turn)
{
    if(!bActive) return;
    if(Kind==TEXT("takeover")) ++Takeovers;
    if(Kind==TEXT("unclear")) ++Unclear;
    if(Kind.StartsWith(TEXT("command_"))) ++Commands;
    if(Kind.StartsWith(TEXT("blocked_"))) ++Blocked;
    if(Kind==TEXT("tactic_completed") && FirstTactic<0) FirstTactic=Seconds;
    if(Events.Num()<4096)
        Events.Add(FString::Printf(TEXT("{\"s\":%.2f,\"kind\":\"%s\",\"mission\":%d,\"turn\":%d}"),Seconds,*Kind.ReplaceCharWithEscapedChar(),Mission,Turn));
}
void FPlaytestRecord::ObserveBattle(bool Battle,bool Won,int Mission,int Turn)
{
    if(!bActive) return;
    if(bObservedBattle && !Battle && Won && FirstVictory<0) {FirstVictory=Seconds;Mark(TEXT("first_victory"),Mission,Turn);}
    bObservedBattle=Battle;
}
FString FPlaytestRecord::Json() const
{
    TArray<FString> Missions;TArray<int> Keys;MissionSeconds.GetKeys(Keys);Keys.Sort();
    for(int Key:Keys) Missions.Add(FString::Printf(TEXT("\"%d\":%.2f"),Key,MissionSeconds[Key]));
    return FString::Printf(TEXT("{\"schema\":3,\"synthetic_test\":%s,\"active_seconds\":%.2f,\"decision_pause_seconds\":%.2f,\"entry_phase_seconds\":%.2f,\"takeovers\":%d,\"unclear_markers\":%d,\"issued_commands\":%d,\"blocked_commands\":%d,\"first_tactic_seconds\":%.2f,\"first_victory_seconds\":%.2f,\"mission_seconds\":{%s},\"events\":[%s],\"feedback\":{\"goal_understood\":%d,\"choice_owned\":%d,\"result_understood\":%d}}\n"),
        bSynthetic ? TEXT("true"):TEXT("false"),Seconds,DecisionSeconds,EntrySeconds,Takeovers,Unclear,Commands,Blocked,FirstTactic,FirstVictory,*FString::Join(Missions,TEXT(",")),*FString::Join(Events,TEXT(",")),Feedback[0],Feedback[1],Feedback[2]);
}
bool FPlaytestRecord::SmokeTest()
{
    FPlaytestRecord R;R.Mark(TEXT("takeover"),0,1);if(R.Takeovers) return false;
    if(R.Answer(0,1)) return false;
    R.Start(true);R.Sample(15,true,false);R.Mark(TEXT("takeover"),4,3);R.Mark(TEXT("unclear"),4,3);R.Mark(TEXT("command_2"),4,3);
    if(R.Takeovers!=1 || R.Unclear!=1 || R.Commands!=1 || R.Seconds!=15 || R.DecisionSeconds!=15) return false;
    if(!R.Sample(900,false,true) || R.Seconds!=600 || R.EntrySeconds!=585) return false;
    FPlaytestRecord V;V.Start(true);V.ObserveBattle(false,true,0,1);if(V.FirstVictory>=0) return false;
    V.ObserveBattle(true,false,0,1);V.Sample(20,false,false,0);V.Mark(TEXT("tactic_completed"),0,2);
    V.Sample(10,false,false,0);V.Mark(TEXT("tactic_completed"),0,3);V.Mark(TEXT("blocked_4"),0,3);V.ObserveBattle(false,true,0,3);
    if(V.FirstTactic!=20 || V.FirstVictory!=30 || V.Blocked!=1 || V.MissionSeconds[0]!=30) return false;
    if(!V.Answer(0,1) || !V.Answer(1,0) || !V.Answer(2,1) || V.Answer(3,1) || V.Answer(0,2) || !V.Json().Contains(TEXT("\"choice_owned\":0"))) return false;
    return R.Json().Contains(TEXT("\"synthetic_test\":true")) && R.Json().Contains(TEXT("\"unclear_markers\":1"));
}
