#pragma once
#include "CoreMinimal.h"
// Opt-in local observations. Never part of a game save or a network request.
struct FPlaytestRecord
{
    bool bActive=false,bSynthetic=false;
    double Seconds=0,DecisionSeconds=0,EntrySeconds=0;
    int Takeovers=0,Unclear=0,Commands=0;
    TArray<FString> Events;
    void Start(bool Synthetic=false);
    bool Sample(double Delta,bool Decision,bool Entry);
    void Mark(const FString& Kind,int Mission,int Turn);
    FString Json() const;
    static bool SmokeTest();
};
