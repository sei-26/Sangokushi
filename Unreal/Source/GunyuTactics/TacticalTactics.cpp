#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalAmbushRead.h"
#include "TacticBattlefield.hpp"
#include "TacticalTacticImpact.h"

using namespace frontline;

void ATacticalField::BuildTacticsPresentation()
{
    const auto& J = State->Journey;
    auto& H = State->HUD;
    const auto Selected = State->SelectedTactics[State->Selected];
    const auto& Definition = TacticChain::Definition(Selected);
    H.SelectedTacticName = JourneyText(Definition.name);
    BuildGuardPresentation();
    BuildTacticTargets();
    BuildTacticAvailability();
    BuildTacticPositions();
    H.Hint = JourneyText(Definition.description);
    H.BattlefieldHint.Reset();
    const auto* Contact=J.intelligence[0].Find(State->Target);
    if(J.campaignFlow && !IsPlaying() && Contact && Contact->current &&
       J.world.MapDistance(J.world.armies[State->Selected].tile,Contact->observed.tile)==1)
    {
        auto View=std::make_unique<Campaign>(J.world);
        for(auto& Unit:View->armies) if(Unit.faction!=0) Unit.troops=0;
        for(const auto& Seen:J.intelligence[0].contacts) if(Seen.current && Seen.id>=0 && Seen.id<int(View->armies.size())) View->armies[Seen.id]=Seen.observed;
        const auto Read=ReadTacticBattlefield(*View,J.chain.concealed,State->Selected,State->Target);
        H.BattlefieldHint=JourneyText(Read.Hint());
    }
    if (!Definition.targetsEnemy) H.Target = TEXT("対象: 自隊と周囲2マスの味方\n荷車を除く / 敵の指定は不要");
    for (const auto Tactic : TacticChain::Loadout(J.world, State->Selected))
    {
        const auto& Info = TacticChain::Definition(Tactic);
        FTacticOptionPresentation Option;
        Option.Id = static_cast<int>(Tactic); Option.Name = JourneyText(Info.name);
        Option.Description = JourneyText(Info.description);
        if(Tactic==ChainTactic::Ambush)
            Option.Description=gunyuambush::Hidden(J,State->Selected) ?
                TEXT("潜伏中。伏兵の威力＋25％、敵の士気−25・混乱。動くと潜伏解除。"):
                TEXT("通常の急襲。敵の士気−12・隙。森で潜伏してから使うと強化。");
        Option.bSelected = Tactic == Selected; Option.bUnique = Info.unique;
        Option.bUsed = Info.unique && J.chain.signatureUsed[State->Selected];
        Option.Cost = FString::Printf(TEXT("消費%d / 必要士気%d・兵150%s"), Info.moraleCost, FMath::Max(15, Info.moraleCost),
            Info.unique ? (Option.bUsed ? TEXT(" / 使用済") : TEXT(" / 1戦1回")) : TEXT(""));
        H.Tactics.Add(MoveTemp(Option));
    }
    if (Definition.unique && J.chain.signatureUsed[State->Selected]) H.Hint = TEXT("この固有戦法は使用済み。通常戦法を選ぼう。固有の使用回数は次の戦闘で回復する。");
    else if (J.chain.spent[State->Selected]) H.Hint = TEXT("この指揮の戦法・攻撃は使用済み。戦法の選択は変更できる。未移動なら移動も可能。");
}

void ATacticalField::SelectTactic(int Id)
{
    if (IsPlaying() || State->Journey.stage != JourneyStage::Battle) return;
    const auto Tactic = static_cast<ChainTactic>(Id);
    if (!TacticChain::CanUse(State->Journey.world, State->Selected, Tactic)) return;
    State->SelectedTactics[State->Selected] = Tactic;
    State->Input = ETacticalInput::Select;
    State->bConfirmEndTurn = State->bConfirmWithdrawal = false;
    State->Report = JourneyText(TacticChain::Name(Tactic)) + TEXT("を選択。選ぶだけでは行動・士気・固有戦法を消費しません。予約して予測を確認できます。");
    for (const auto& Order : State->Orders) if (Order.army == State->Selected)
        State->Report = JourneyText(TacticChain::Name(Tactic)) + TEXT("を選択。この武将は") + JourneyText(TacticChain::Name(Order.tactic)) + TEXT("を予約済み。予約欄でその手を取り消してから、新しい戦法を予約してください。");
    Refresh();
}


void ATacticalField::DispatchQueuedChain()
{
    auto& J=State->Journey;
    auto Before=ObserveUnits();
    if(!State->bNoPlayback)gunyutacticimpact::Capture(J,Before);
    const auto MissionBefore=CaptureMissionProgress();
    const auto WatchBefore=bRealtimeCommand ? JourneyBattleWatch::Capture(J,State->Realtime) : JourneyWatchSnapshot{};
    const bool WatchDecision=State->bAutoBattle && bPauseOnBattleAlert;
    const auto DecisionBefore=WatchDecision ? gunyudecision::Capture(J):gunyudecision::FSnapshot{};
    const int Requested=static_cast<int>(State->Orders.size());
        const auto Result = J.Execute(State->Orders);
        State->Report.Reset();
        for (int Index = 0; Index < static_cast<int>(Result.events.size()); ++Index)
        {
            const auto& Event = Result.events[Index];
            State->Report += FString::Printf(TEXT("%d %s%s: %s  "), Index + 1, *JourneyText(TacticChain::Name(Event.tactic)), Event.success ? TEXT("成功") : TEXT("停止"), *JourneyText(Event.reason));
        }
        QueueChain(Before,MissionBefore);
        RecordBattleWatch(WatchBefore);
        State->Orders.erase(State->Orders.begin(), State->Orders.begin() + Result.completed);
        if (J.stage != JourneyStage::Battle) State->Orders.clear();
        State->Input = ETacticalInput::Select;

    if (bRealtimeCommand && Result.completed<Requested)
    {
        if (IsPlaying()) State->bRealtimePauseAfterPlayback=true;
        else State->Realtime.paused=true;
    }
    if(WatchDecision)
    {
        State->DecisionPending=gunyudecision::Compare(DecisionBefore,gunyudecision::Capture(J));
        if(!IsPlaying()) PublishDecisionMoment();
    }
}
