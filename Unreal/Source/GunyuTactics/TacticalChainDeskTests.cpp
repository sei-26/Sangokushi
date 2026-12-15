#include "TacticalChainDesk.h"
#include "TacticalState.h"

bool ATacticalController::ChainDeskQA(int Steps,bool Run)
{
    Field->bStartOnStandardDifficulty=false;
    if(!PrepareFirstExperiencePreview(2,0)) return false;
    OpenChainDesk();
    if(!ChainDesk) {UE_LOG(LogTemp,Error,TEXT("GUNYU_DESK failed to open"));return false;}
    return ChainDesk->Test(*Field,Steps,Run);
}
bool FChainDesk::Test(ATacticalField& Field,int Steps,bool Run)
{
    using T=frontline::ChainTactic;
    auto& S=*Field.State;
    auto Check=[](bool OK,const TCHAR* Why){if(!OK) UE_LOG(LogTemp,Error,TEXT("GUNYU_DESK: FAIL %s"),Why);return OK;};
    auto Add=[&](int A,T Kind){const int I=Find(A,Kind);return I>=0 && Edit(Field,I);};
    std::vector<std::uint8_t> Before,After;
    const int Lure=Find(0,T::Lure);
    const auto& Cards=Field.Presentation().BattleChoices;
    if(!Check(Cards.Num()==2 && Cards[1].bCanDraft && Cards[1].EnemySteps.Num()==3 &&
        Cards[1].EnemySteps[0].X==Start && Cards[1].EnemySteps[0].Y!=Start &&
        Cards[1].EnemySteps[1].X==Cards[1].EnemySteps[0].Y &&
        Cards[1].EnemySteps[2].Y!=Cards[1].EnemySteps[2].X,TEXT("suggested arrows track each real enemy position"))) return false;
    if(!Check(Lure>=0 && Find(1,T::Ambush)<0 && !Commit(Field) && Field.ExportSession(Before),TEXT("only reachable attacks at opening"))) return false;
    if(Steps==0) {Hover=Lure;return true;}
    if(!Check(Edit(Field,Lure) && Plan.Route.Num()==2 && Plan.Enemy==S.Journey.world.armies[0].tile &&
        Plan.Loss==60 && Find(1,T::Ambush)>=0 && Find(0,T::Lure)<0,TEXT("moving the enemy unlocks Guan Yu"))) return false;
    if(Steps==1) return true;
    if(Run)
    {
        if(!Check(Edit(Field,Undo) && Add(0,T::Oath) && Plan.Left==Strength && Plan.Cost==25 && Edit(Field,Undo) &&
            Add(0,T::Lure),TEXT("trying support and returning to lure costs nothing"))) return false;
        if(!Check(Add(1,T::AzureDragon) && Plan.Cost==35 && Edit(Field,Undo) && Edit(Field,Undo) &&
            Find(1,T::Ambush)<0 && Plan.Loss==0 && !S.Journey.chain.signatureUsed[1],TEXT("undoing a signature is free"))) return false;
        if(Retreats.Num()>1)
        {
            const int Old=Options[Find(0,T::Lure)].Order.destination;
            if(!Check(Edit(Field,ChangeRetreat) && Options[Find(0,T::Lure)].Order.destination!=Old,TEXT("rotate lure retreat"))) return false;
        }
        if(!Add(0,T::Lure)) return false;
    }
    if(!Check(Add(1,T::Ambush) && Plan.Disorder && Plan.Left<Strength && Find(2,T::Breakthrough)>=0,
        TEXT("prepared ambush creates a breakthrough"))) return false;
    if(Steps==2) {Hover=Find(2,T::Breakthrough);return true;}
    if(!Check(Add(2,T::Breakthrough) && Plan.Left==0 && Plan.Route.Num()==3 && Options.IsEmpty() &&
        Field.ExportSession(After) && Before==After,TEXT("three hands, two movements, no advance or hidden payment"))) return false;
    if(!Run) return true;
    if(!Check(Edit(Field,Undo) && Add(2,T::Feint) && Plan.Left>0 && Edit(Field,Undo) && Add(2,T::Breakthrough),
        TEXT("a different third tactic changes the result without spending the turn"))) return false;
    ++Version;const bool Stale=Commit(Field);--Version;
    if(!Check(!Stale && !Field.IsPlaying() && Field.ExportSession(After) && Before==After,TEXT("stale plan refused"))) return false;
    S.bNoPlayback=false;
    if(!Check(Commit(Field) && Field.IsPlaying() && !Commit(Field) && S.Journey.lastChain.completed==3 &&
        S.Journey.lastChain.events.back().to==Plan.Enemy && S.Beats.Num()==3 &&
        S.Beats[0].Duration<S.Beats[2].Duration,TEXT("commit once with predicted landing and quicker opening beats"))) return false;
    Field.Issue(ETacticalCommand::Skip);
    return Check(S.Journey.won && Field.Presentation().Journey.bDebrief,TEXT("real opening victory"));
}
