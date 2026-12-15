#include "TacticalChainDesk.h"
#include "TacticalState.h"
#include "TacticalChainReview.h"
#include "TacticalChainFinish.h"
#include "TacticalBattleResponse.h"
#include "TacticalRankBreak.h"

bool ATacticalController::ChainDeskQA(int Steps,bool Run)
{
    Field->bStartOnStandardDifficulty=false;
    if(!PrepareFirstExperiencePreview(2,0)) return false;
    OpenChainDesk();
    if(!ChainDesk) {UE_LOG(LogTemp,Error,TEXT("GUNYU_DESK failed to open"));return false;}
    if(!Run && Steps<4) return ChainDesk->Test(*Field,Steps,false);
    if(Run && (!ChainDesk->Test(*Field,Steps,true) || !PrepareFirstExperiencePreview(2,0))) return false;
    ChainDesk=MakeShared<FChainDesk>();
    const bool OK=ChainDesk->Test(*Field,Run ? 4:Steps,Run);
    if(Run && OK)
    {
        if(!PrepareFirstExperiencePreview(2,0)) return false;
        ChainDesk=MakeShared<FChainDesk>();
        return ChainDesk->Test(*Field,7,true);
    }
    if(Steps==6) ChainDesk.Reset();
    return OK;
}
bool FChainDesk::Test(ATacticalField& Field,int Steps,bool Run)
{
    using T=frontline::ChainTactic;
    auto& S=*Field.State;
    auto Check=[](bool OK,const TCHAR* Why){if(!OK) UE_LOG(LogTemp,Error,TEXT("GUNYU_DESK: FAIL %s"),Why);return OK;};
    auto Add=[&](int A,T Kind){const int I=Find(A,Kind);return I>=0 && Edit(Field,I);};
    std::vector<std::uint8_t> Before,After;
    if(Steps>=4)
    {
        using namespace frontline;
        auto& J=S.Journey;
        const int Formation[]={Campaign::At(10,7),Campaign::At(10,9),Campaign::At(9,8),Campaign::At(10,8),Campaign::At(11,8)};
        for(int Cell:Formation) J.world.tiles[Cell].terrain=Terrain::Plain;
        for(int A=0;A<4;++A) J.world.armies[A].tile=J.world.armies[A].target=Formation[A];
        J.world.armies[3].troops=3900;J.world.armies[3].morale=95;
        J.chain.concealed[1]=false;J.RefreshIntelligence();S.Target=3;Field.Refresh();
        const bool Pin=Steps==7;
        if(Pin)
        {
            const std::vector<ChainOrder> Solo={{2,3,T::Breakthrough,-1}};
            const auto Flat=J.Preview(Solo);
            J.world.tiles[Formation[2]].terrain=Terrain::Mountain;
            const auto Hill=J.Preview(Solo);
            J.world.tiles[Formation[4]].terrain=Terrain::Mountain;
            const auto Slope=J.Preview(Solo);
            J.world.tiles[Formation[4]].terrain=Terrain::Bridge;
            const auto Bridge=J.Preview(Solo);
            if(!Check(Flat.completed==1 && Flat.events[0].to==Formation[3] &&
                Hill.completed==1 && Hill.events[0].to==Formation[4] &&
                Slope.completed==1 && Slope.events[0].to==Formation[3] && Slope.events[0].setupPercent==125 &&
                Bridge.completed==1 && Bridge.events[0].to==Formation[4] && J.world.armies[3].morale==95 &&
                !J.chain.disordered[3],TEXT("downhill, slope, bridge and immutable forecast"))) return false;
            J.world.tiles[Formation[2]].terrain=Terrain::Plain;
            J.world.tiles[Formation[4]].terrain=Terrain::River;
            J.RefreshIntelligence();Field.Refresh();
        }
        if(!Check(Begin(Field) && Add(0,T::Feint) && Add(1,T::Disrupt) && Add(2,T::Breakthrough) &&
            Plan.Enemy==Formation[Pin ? 3:4] && Options.Num()==2 &&
            (!Pin || (Plan.PinActor==2 && Plan.Tile[2]==Formation[2] && Plan.Gap && Plan.Disorder && Plan.Route.Num()==1)),
            TEXT("both flankers can reach displaced or pinned enemy"))) return false;
        if(Pin && !Run) return true;
        if(!Run && Steps==5) return true;
        const int Left=Plan.Left;
        auto Blocked=Orders;
        Blocked[2].tactic=T::Feint;
        Blocked.push_back({0,3,T::Feint,-1});
        if(!Check(J.Preview(Blocked).completed==0,TEXT("three hits without a push never unlock pursuit"))) return false;
        auto Invalid=Orders;Invalid.push_back({2,3,T::Feint,-1});
        if(!Check(J.Preview(Invalid).completed==0 && Add(1,T::Feint) && Plan.Left<Left && Options.IsEmpty() &&
            Edit(Field,Undo) && Plan.Left==Left && Add(0,T::Feint),TEXT("pusher excluded, choose one flank"))) return false;
        if(!Run && Steps!=6) return true;
        const int Morale=J.world.armies[0].morale;
        S.bNoPlayback=false;
        if(!Check(Commit(Field) && S.Beats.Num()==4 && J.lastChain.completed==4 && J.lastChain.events.back().comboPercent==175 &&
            J.chain.spent[0] && J.world.armies[0].morale==Morale-20 && J.world.armies[3].troops==Plan.Left &&
            gunyufinish::Read(S.Beats).Loss==Strength-Plan.Left,TEXT("paid follow-up matches public preview"))) return false;
        const auto& Last=S.Beats.Last();
        auto Victim=Last.After[Last.Target];
        Victim.Loss=Last.Before[Last.Target].Troops-Victim.Troops;
        if(!Check(gunyubreak::Read(&Last,Victim,.62f).Active() &&
            gunyuresponse::Read(&Last,Last.After,.62f).Caption.Contains(TEXT("挟撃追撃")),
            TEXT("fourth strike breaks ranks and acknowledges pursuit"))) return false;
        Victim.Loss=0;
        if(!Check(!gunyubreak::Read(&Last,Victim,.62f).Active(),TEXT("no recoil without loss"))) return false;
        if(!Run)
        {
            float Time=0;for(int I=0;I<3;++I) Time+=S.Beats[I].Duration;
            Field.AdvancePresentation(Time+S.Beats[3].Duration*.62f);
            return Field.IsPlaying();
        }
        Field.Issue(ETacticalCommand::Skip);
        if(!Check(Field.ExportSession(Before) && Field.ImportSession(Before) && Field.ReadChainReview().Completed==4 &&
            Field.ReadChainReview().Damage==Strength-Plan.Left,TEXT("four hands survive reload"))) return false;
        const auto& Restored=Field.State->Journey.world.armies;
        const auto Review=Field.ReadChainReview();
        if(Pin && !Check(Restored.size()>3 && Restored[3].tile==Formation[3] && Restored[2].tile==Formation[2] &&
            Review.Rows.IsValidIndex(3) && Review.Rows[3].Link.Contains(TEXT("足止め")),TEXT("bank pursuit survives reload in place"))) return false;
        if(Pin) UE_LOG(LogTemp,Display,TEXT("GUNYU_TERRAIN_PIN: PASS"));
        UE_LOG(LogTemp,Display,TEXT("GUNYU_PURSUIT: PASS"));
        return true;
    }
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
