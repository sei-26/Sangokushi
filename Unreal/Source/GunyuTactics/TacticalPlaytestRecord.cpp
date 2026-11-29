#include "TacticalPlaytestRecord.h"
void FPlaytestRecord::Start(bool Synthetic)
{ *this={};bActive=true;bSynthetic=Synthetic; }
bool FPlaytestRecord::Sample(double Delta,bool Decision,bool Entry)
{
    if(!bActive || !FMath::IsFinite(Delta) || Delta<=0) return false;
    const double Part=FMath::Min(Delta,600.-Seconds);Seconds+=Part;
    if(Decision) DecisionSeconds+=Part;if(Entry) EntrySeconds+=Part;return Seconds>=600.;
}
void FPlaytestRecord::Mark(const FString& Kind,int Mission,int Turn)
{
    if(!bActive) return;
    if(Kind==TEXT("takeover")) ++Takeovers;
    if(Kind==TEXT("unclear")) ++Unclear;
    if(Kind.StartsWith(TEXT("command_"))) ++Commands;
    if(Events.Num()<4096)
        Events.Add(FString::Printf(TEXT("{\"s\":%.2f,\"kind\":\"%s\",\"mission\":%d,\"turn\":%d}"),Seconds,*Kind.ReplaceCharWithEscapedChar(),Mission,Turn));
}
FString FPlaytestRecord::Json() const
{
    return FString::Printf(TEXT("{\"schema\":1,\"synthetic_test\":%s,\"active_seconds\":%.2f,\"decision_pause_seconds\":%.2f,\"entry_phase_seconds\":%.2f,\"takeovers\":%d,\"unclear_markers\":%d,\"issued_commands\":%d,\"events\":[%s]}\n"),
        bSynthetic ? TEXT("true"):TEXT("false"),Seconds,DecisionSeconds,EntrySeconds,Takeovers,Unclear,Commands,*FString::Join(Events,TEXT(",")));
}
bool FPlaytestRecord::SmokeTest()
{
    FPlaytestRecord R;R.Mark(TEXT("takeover"),0,1);if(R.Takeovers) return false;
    R.Start(true);R.Sample(15,true,false);R.Mark(TEXT("takeover"),4,3);R.Mark(TEXT("unclear"),4,3);R.Mark(TEXT("command_2"),4,3);
    if(R.Takeovers!=1 || R.Unclear!=1 || R.Commands!=1 || R.Seconds!=15 || R.DecisionSeconds!=15) return false;
    if(!R.Sample(900,false,true) || R.Seconds!=600 || R.EntrySeconds!=585) return false;
    return R.Json().Contains(TEXT("\"synthetic_test\":true")) && R.Json().Contains(TEXT("\"unclear_markers\":1"));
}
