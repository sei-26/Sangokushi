#include "TacticalChainDesk.h"
#include "TacticalState.h"
#include "TacticalSettledTarget.h"
#include "TacticalBattleResponse.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
using namespace frontline;

bool FChainDesk::Current(const ATacticalField& Field) const
{
    const auto& S=*Field.State;const auto& J=S.Journey;
    return J.stage==JourneyStage::Battle && !Field.IsPlaying() && !S.bAutoBattle && !S.bSupportBattleChoices &&
        !S.bRealtimeStepping && !S.bRealtimeChainRequested && !S.bConfirmWithdrawal && !S.bConfirmEndTurn &&
        S.Input==ETacticalInput::Select && S.Orders.empty() && !S.ChainSignal.Armed() &&
        Target>=3 && Target==S.Target && Version==S.BattleChoiceVersion && S.HUD.BattleChoices.Num()>0 &&
        gunyucommand::SettledTargetReason(J,Target).IsEmpty() && Key==BattleChoiceContext(J,Target);
}
bool FChainDesk::Begin(const ATacticalField& Field)
{
    const auto& S=*Field.State;const auto& J=S.Journey;
    Target=S.Target;Version=S.BattleChoiceVersion;Key=S.BattleChoiceKey;
    if(!Current(Field)) return false;
    const auto* Seen=J.intelligence[0].Find(Target);
    if(!Seen || !Seen->current || Seen->observed.troops<=0) return false;
    Start=Seen->observed.tile;Strength=Seen->observed.troops;
    auto Name=[&](const Army& A){ return JourneyText(J.world.generals[A.general].name); };
    EnemyName=Name(Seen->observed);
    for(int A=0;A<3;++A) Officer[A]=Name(J.world.armies[A]);
    for(const auto& C:J.intelligence[0].contacts)
        if(C.id!=Target && C.id>=3 && C.current && C.observed.troops>0)
            Others.Add({C.id,C.observed.tile,Name(C.observed)});
    for(int Y=0;Y<StrategistJourney::Rows;++Y) for(int X=0;X<StrategistJourney::Columns;++X)
    {
        const int Tile=Campaign::At(X,Y);
        if(StrategistJourney::OnMap(Tile) && J.world.MapDistance(Start,Tile)<=4)
            Cells.Add({Tile,J.world.tiles[Tile].terrain});
    }
    Rebuild(J);return true;
}
FChainDesk::FPath FChainDesk::Forecast(const StrategistJourney& J,const std::vector<FOrder>& Sequence) const
{
    FPath P;
    for(int A=0;A<3;++A) if(TacticChain::Living(J.world,A)) P.Tile[A]=J.world.armies[A].tile;
    P.Enemy=Start;P.Route.Add(Start);P.Left=Strength;
    P.Disorder=J.chain.disordered[Target];P.Gap=J.chain.pressured[Target];
    if(Sequence.empty()) return P;
    const auto Read=J.Preview(Sequence);
    if(Read.completed!=int(Sequence.size())) return {};
    for(const auto& E:Read.events)
    {
        P.Used|=1<<E.army;P.Cost+=TacticChain::Definition(E.tactic).moraleCost;
        if(E.tactic==ChainTactic::Breakthrough && E.setupPercent==125 && Campaign::Valid(E.from))
        {
            if(E.from==E.to) P.PinActor=E.army;
            P.Downhill=J.world.tiles[P.Tile[E.army]].terrain==Terrain::Mountain &&
                J.world.tiles[E.from].terrain!=Terrain::Mountain;
        }
        for(const auto& C:E.changes)
        {
            if(C.army==Target)
            {
                P.Enemy=C.tile;P.Left=C.troops;P.Disorder=C.disordered;P.Gap=C.pressured;
                if(P.Route.Last()!=P.Enemy) P.Route.Add(P.Enemy);
            }
            if(C.army>=0 && C.army<3)
            {
                const int From=P.Tile[C.army];
                if(From!=C.tile)
                {
                    if(J.HasConvoy() && std::find(J.ConvoyPath().begin(),J.ConvoyPath().end(),C.tile)!=J.ConvoyPath().end()) return {};
                    const auto* Wagon=J.depotInterception ? J.intelligence[0].Find(4):nullptr;
                    if(Wagon && Wagon->current && From==Wagon->observed.tile+1) return {};
                }
                P.Tile[C.army]=C.tile;
                P.Loss+=FMath::Max(0,J.world.armies[C.army].troops-C.troops);
            }
        }
        P.Number[E.army]=P.Lines.Num()+1;
        P.Lines.Add(Officer[E.army]+TEXT("　")+(E.combo==4 ? FString(TEXT("追撃")):JourneyText(TacticChain::Name(E.tactic))));
        P.Results[E.army]=E.tactic==ChainTactic::Oath ? FString(TEXT("鼓舞　次撃＋20％")):
            E.tactic==ChainTactic::Lure ? FString(TEXT("敵を引き込む")):
            FString::Printf(TEXT("敵兵 −%d%s"),E.damage,E.setupPercent>100 ? TEXT("　仕込み＋25％"):TEXT(""));
    }
    return P;
}
int FChainDesk::Find(int Id,ChainTactic T) const
{
    return Options.IndexOfByPredicate([&](const FOption& O){return O.Order.army==Id && O.Order.tactic==T;});
}
void FChainDesk::Rebuild(const StrategistJourney& J)
{
    Hover=-1;Options.Reset();Retreats.Reset();Plan=Forecast(J,Orders);
    for(int A=0;A<3;++A)
    {
        const int Pos=Plan.Tile[A];
        if(Pos<0) {Status[A]=TEXT("退却済み");continue;}
        if(Orders.size()==3 && Plan.Left>0 && Orders.back().tactic==ChainTactic::Breakthrough && Orders.back().army!=A)
        {
            auto Seq=Orders;Seq.push_back({A,Target,ChainTactic::Feint,-1});
            auto After=Forecast(J,Seq);
            if(After.Enemy>=0)
            {
                Status[A]=TEXT("追撃の好機！");
                auto Effect=FString::Printf(TEXT("−%d%s"),Plan.Left-After.Left,After.Left ? TEXT(" 隙"):TEXT(" 撃破"));
                Options.Add({Seq.back(),TEXT("追撃"),Effect,Plan.PinActor>=0 ?
                    TEXT("足止めした敵に追撃。士気10で火力175％。"):
                    TEXT("押し出した敵にもう一撃。士気10を使い、牽制が火力175％に。"),MoveTemp(After)});
                continue;
            }
        }
        if(Plan.Used&(1<<A)) {Status[A]=FString::Printf(TEXT("第%d手"),Plan.Number[A]);continue;}
        if(J.chain.spent[A]) {Status[A]=TEXT("行動済み");continue;}
        if(!Plan.Left) {Status[A]=TEXT("温存");continue;}
        if(J.Definition().kind==JourneyObjective::HoldPositions && (Pos==J.goal || Pos==J.Definition().secondGoal))
        {Status[A]=TEXT("烽火を守る");continue;}
        const int Before=Options.Num();
        for(auto T:TacticChain::Loadout(J.world,A))
        {
            const auto& D=TacticChain::Definition(T);
            auto Offer=[&](int Destination)
            {
                auto Seq=Orders;Seq.push_back({A,D.targetsEnemy ? Target:-1,T,Destination});
                auto After=Forecast(J,Seq);
                if(After.Enemy<0) return;
                if(T==ChainTactic::Lure)
                {
                    Retreats.Add(Destination);
                    if(Retreats.Num()!=Retreat+1) return;
                }
                FString Effect;
                if(T==ChainTactic::Lure) Effect=TEXT("引き込む");
                else if(T==ChainTactic::Oath) Effect=TEXT("味方を鼓舞");
                else
                {
                    Effect=FString::Printf(TEXT("−%d"),Plan.Left-After.Left);
                    if(!After.Left) Effect+=TEXT(" 撃破");
                    else if(After.PinActor==A) Effect+=TEXT(" 拘束");
                    else if(After.Downhill && T==ChainTactic::Breakthrough) Effect+=TEXT(" 下り");
                    else if(After.Enemy!=Plan.Enemy) Effect+=TEXT(" 押出");
                    else if(!Plan.Disorder && After.Disorder) Effect+=TEXT(" 混乱");
                    else if(!Plan.Gap && After.Gap) Effect+=TEXT(" 隙");
                }
                FString Note;
                if(After.PinActor==A && After.Left) Note=TEXT("川岸・山際で足止め。両隊は動かず、敵に混乱と隙。");
                else if(T==ChainTactic::Breakthrough && After.Downhill) Note=TEXT("高所からの突破。混乱なしでも敵を押し出せる。");
                if(T==ChainTactic::Breakthrough && Seq.size()==3 && (After.Enemy!=Plan.Enemy || After.PinActor==A) && After.Left>0)
                {
                    FString Names;
                    for(int I=0;I<2;++I)
                    {
                        auto Extra=Seq;
                        Extra.push_back({Seq[I].army,Target,ChainTactic::Feint,-1});
                        if(Forecast(J,Extra).Enemy<0) continue;
                        if(!Names.IsEmpty()) Names+=TEXT("・");
                        Names+=Officer[Seq[I].army];
                    }
                    Note=Names.IsEmpty() ? FString(TEXT("追撃できる味方が隣にいない。")):
                        Names+TEXT("が追撃できる！　四手目は火力175％。");
                    if(After.PinActor==A) Note=TEXT("足止め成功の見込み。")+Note;
                    else if(After.Downhill) Note=TEXT("高所から押し出す。")+Note;
                }
                if(After.Enemy!=Plan.Enemy && After.Left>0)
                {
                    FString Reach;
                    for(int B=0;B<3;++B)
                    {
                        if((After.Used&(1<<B)) || After.Tile[B]<0 || J.chain.spent[B] ||
                           J.world.MapDistance(After.Tile[B],Plan.Enemy)==1 || J.world.MapDistance(After.Tile[B],After.Enemy)!=1) continue;
                        if(J.Definition().kind==JourneyObjective::HoldPositions &&
                            (After.Tile[B]==J.goal || After.Tile[B]==J.Definition().secondGoal)) continue;
                        auto Follow=Seq;Follow.push_back({B,Target,ChainTactic::Feint,-1});
                        if(Forecast(J,Follow).Enemy<0) continue;
                        if(!Reach.IsEmpty()) Reach+=TEXT("・");
                        Reach+=Officer[B];
                    }
                    if(!Reach.IsEmpty()) Note=Reach+TEXT("の戦法が新たに届く。");
                }
                if(Note.IsEmpty())
                {
                    if(!After.Left) Note=TEXT("敵を撃破する見込み。ここで連鎖が終わる。");
                    else if(T==ChainTactic::Oath) Note=TEXT("周囲２マスの味方を鼓舞し、次の一撃を強める。");
                    else if(T==ChainTactic::Lure) Note=TEXT("囮が退き、敵をその場へ引き込む。");
                    else if(T==ChainTactic::Ambush && J.chain.concealed[A]) Note=TEXT("森の伏兵で敵の列を乱し、突破の機会を作る。");
                    else if(After.Enemy!=Plan.Enemy) Note=TEXT("敵を１マス押し出し、空いたマスに進む。");
                    else if(!Plan.Gap && After.Gap) Note=TEXT("隙を作ると、次の崩しや青龍偃月が強まる。");
                    else if(!Plan.Disorder && After.Disorder) Note=TEXT("敵を混乱させる。続く突破の威力が上がる。");
                    else Note=TEXT("敵の兵と士気を削る。");
                }
                Options.Add({Seq.back(),JourneyText(D.name),Effect,MoveTemp(Note),MoveTemp(After)});
            };
            if(T!=ChainTactic::Lure) Offer(-1);
            else for(int Tile:J.world.MapNeighbors(Pos))
                if(StrategistJourney::OnMap(Tile) && J.intelligence[0].visible[Tile]) Offer(Tile);
        }
        const bool Adjacent=J.world.MapDistance(Pos,Plan.Enemy)==1;
        if(Options.Num()==Before) Status[A]=Adjacent ? TEXT("兵力・士気不足"):TEXT("敵に届かない");
        else if(!Adjacent) Status[A]=TEXT("支援のみ");
        else if(J.world.MapDistance(Pos,Start)>1) Status[A]=TEXT("ここなら届く！");
        else Status[A]=FString::Printf(TEXT("士気 %d"),J.world.armies[A].morale);
    }
    const int Break=Find(2,ChainTactic::Breakthrough);
    Hint=Orders.size()==3 && Options.Num() && Plan.PinActor>=0 ? TEXT("足止めから追撃へ。隣の武将を一人選ぶと士気10でもう一撃。"):
        Orders.size()==3 && Options.Num() ? TEXT("追撃の好機！　緑の武将を一人選ぶと、士気10でもう一撃。"):
        Orders.size()==4 && Plan.PinActor>=0 ? TEXT("四連鎖！　足止めした敵に追撃する。"):
        Orders.size()==4 ? TEXT("四連鎖！　押し出した敵を迎え撃つ。"):
        Plan.Left==0 ? TEXT("撃破の見込み。発動すれば、この順で武将たちが動く。"):
        Options.IsEmpty() ? TEXT("ここまでの策で発動するか、一手戻って組み直そう。"):
        Break>=0 && Options[Break].After.PinActor==2 ? TEXT("川岸・山際で突破すると、敵をその場で足止めできる。"):
        Break>=0 && Options[Break].After.Downhill ? TEXT("張飛が高所にいる。敵の混乱を待たずに突破できる。"):
        Plan.Lines.IsEmpty() ? TEXT("戦法に触れて結果を予測。クリックで一手ずつ追加。"):
        Plan.Disorder && Find(2,ChainTactic::Breakthrough)>=0 ? TEXT("敵が混乱。張飛の突破で押し出せる。"):
        Find(1,ChainTactic::Ambush)>=0 && J.chain.concealed[1] ? TEXT("関羽の伏兵が届く。森から敵の列を崩せる。"):
        TEXT("このまま発動しても、別の武将を続けてもいい。");
}
bool FChainDesk::Edit(const ATacticalField& Field,int Index)
{
    if(!Current(Field)) return false;
    if(Index==Undo && !Orders.empty()) { Orders.pop_back();Retreat=0;LastAdded=-100; }
    else if(Index==ChangeRetreat && Retreats.Num()>1) Retreat=(Retreat+1)%Retreats.Num();
    else if(Options.IsValidIndex(Index))
    {
        Orders.push_back(Options[Index].Order);Retreat=0;LastAdded=FPlatformTime::Seconds();
        using Cue=gunyuresponse::ESound;
        const auto Sound=Orders.size()==1 ? Cue::Connect:Orders.size()==2 ? Cue::Combo2:Cue::Combo3;
        if(Field.EffectsVolume>0 && !Field.State->bNoPlayback)
            if(auto* Wave=LoadObject<USoundBase>(nullptr,gunyuresponse::SoundPath(Sound)))
                UGameplayStatics::PlaySound2D(&Field,Wave,.43f*FMath::Min(1.f,Field.EffectsVolume),1.16f);
    }
    else return false;
    Rebuild(Field.State->Journey);return true;
}
bool FChainDesk::Commit(ATacticalField& Field) const
{
    if(!Current(Field) || Orders.empty() || Orders.size()>4) return false;
    auto& S=*Field.State;
    if(Forecast(S.Journey,Orders).Enemy<0) return false;
    S.Selected=Orders.front().army;S.Orders=Orders;
    const bool Paused=Field.bRealtimeCommand && S.Realtime.paused;
    if(Paused) { S.bRealtimeStepping=true;S.bRealtimePauseAfterPlayback=true; }
    Field.DispatchQueuedChain();
    // Keep the hit and relay phases intact. Shorten only the lead-in hands
    // of a manually composed chain at ordinary speed, never fast-forward twice.
    if(S.Realtime.speed==1 && Field.PlaybackSpeed==1.f)
        for(int I=0;I+1<S.Beats.Num();++I)
            if(S.Beats[I].Kind!=EBattleCue::Stop) S.Beats[I].Duration*=.68f;
    if(!Field.IsPlaying() && Paused) { S.bRealtimeStepping=false;S.bRealtimePauseAfterPlayback=false;S.Realtime.paused=true; }
    Field.Refresh();return true;
}
