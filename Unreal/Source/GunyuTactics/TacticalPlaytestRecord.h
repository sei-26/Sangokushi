#pragma once
#include "CoreMinimal.h"
// Opt-in local observations. Never part of a game save or a network request.
struct FPlaytestRecord
{
    bool bActive=false,bSynthetic=false;
    double Seconds=0,DecisionSeconds=0,EntrySeconds=0;
    int Takeovers=0,Unclear=0,Commands=0,Blocked=0;
    double FirstTactic=-1,FirstVictory=-1;
    bool bObservedBattle=false;
    bool bStarted=false;
    int Feedback[3]={-1,-1,-1};
    bool Answer(int Question,int Value);
    TMap<int,double> MissionSeconds;
    TArray<FString> Events;
    void Start(bool Synthetic=false);
    bool Sample(double Delta,bool Decision,bool Entry,int Mission=-1);
    void ObserveBattle(bool Battle,bool Won,int Mission,int Turn);
    void Mark(const FString& Kind,int Mission,int Turn);
    FString Json() const;
    static bool SmokeTest();
};
