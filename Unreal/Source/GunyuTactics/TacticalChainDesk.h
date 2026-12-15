#pragma once
#include "TacticalTrial.h"
#include "TacticChain.hpp"

// A draft belongs to the player controller. Nothing is reserved on the field
// until the player explicitly commits this exact sequence.
struct FChainDesk
{
    using FOrder=frontline::ChainOrder;
    struct FPiece { int Id,Tile;FString Name; };
    struct FCell { int Tile;frontline::Terrain Ground; };
    struct FPath
    {
        int Tile[3]={-1,-1,-1};
        int Number[3]={};
        FString Results[3];
        int Enemy=-1,Left=0,Loss=0,Cost=0,Used=0;
        bool Disorder=false,Gap=false;
        int PinActor=-1;
        bool Downhill=false;
        TArray<int> Route;
        TArray<FString> Lines;
    };
    struct FOption
    {
        FOrder Order;
        FString Name,Effect,Hint;
        FPath After;
    };
    int Target=-1,Version=-1,Start=-1,Strength=0,Hover=-1,Retreat=0;
    FString EnemyName,Hint,Officer[3],Status[3];
    TArray<FPiece> Others;
    TArray<FCell> Cells;
    TArray<int> Retreats;
    double LastAdded=-100;
    TArray<FOption> Options;
    FPath Plan;
    std::vector<int> Key;
    std::vector<FOrder> Orders;
    const FPath& Display() const {return Options.IsValidIndex(Hover) ? Options[Hover].After:Plan;}
    bool Begin(const ATacticalField& Field);
    bool Edit(const ATacticalField& Field,int Index);
    bool Commit(ATacticalField& Field) const;
    bool Test(ATacticalField& Field,int Steps,bool Run);
    int Find(int Id,frontline::ChainTactic T) const;
    static constexpr int Undo=-1,ChangeRetreat=-2;
private:
    bool Current(const ATacticalField& Field) const;
    void Rebuild(const frontline::StrategistJourney& J);
    FPath Forecast(const frontline::StrategistJourney& J,const std::vector<FOrder>& Sequence) const;
};
