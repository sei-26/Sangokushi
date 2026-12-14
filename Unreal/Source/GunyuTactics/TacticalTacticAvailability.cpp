#include "TacticalTrial.h"
#include "TacticalState.h"
using namespace frontline;

FString ATacticalField::TacticReservationBlockReason(int Candidate) const
{
    if(IsPlaying()) return TEXT("行動を再生中。演出を終えると命令できます。");
    const auto& J=State->Journey;const int Id=State->Selected;
    if(J.stage!=JourneyStage::Battle) return TEXT("戦闘中に戦法を予約できます。");
    if(Id<0 || Id>=3 || !TacticChain::Living(J.world,Id)) return TEXT("生存している味方武将を選んでください。");
    if(J.chain.spent[Id] && J.guarding[Id])
    {
        if(!bRealtimeCommand) return TEXT("固守で行動済み。Spaceで次の指揮へ。");
        return HasGuardOrder() ? TEXT("固守で行動済み。継続を解除し『1周期』で次の指揮へ。"):
            TEXT("固守で行動済み。停止中の『1周期』で次の指揮へ。");
    }
    if(J.chain.spent[Id]) return bRealtimeCommand ? TEXT("この指揮は行動済み。一時停止→「1周期」で回復。") : TEXT("この指揮は行動済み。Spaceで次の指揮へ。");
    const auto Tactic=State->SelectedTactics[Id];
    if(!TacticChain::CanUse(J.world,Id,Tactic)) return TEXT("この武将が使える戦法を選んでください。");
    for(int I=0;I<int(State->Orders.size());++I)
        if(State->Orders[I].army==Id) return FString::Printf(TEXT("第%d手に予約済み。取消で組み直すか、詳しい采配へ。"),I+1);
    if(State->Orders.size()>=3) return TEXT("予約は最大3手。不要な手を×で外してください。");
    const auto& Definition=TacticChain::Definition(Tactic);
    if(Definition.unique && J.chain.signatureUsed[Id]) return TEXT("固有戦法は使用済み。戦法▼から通常戦法へ切替。");
    if(Tactic==ChainTactic::Lure && J.chain.moved[Id]) return TEXT("移動済みで誘導できません。別の戦法か次の指揮へ。");
    if(!Definition.targetsEnemy) return FString();
    const auto* Contact=J.intelligence[0].Find(Candidate==-2 ? State->Target:Candidate);
    if(!Contact || !Contact->current || Contact->observed.troops<=0)
    {
        if(Candidate==-2 && State->Target<0 && std::any_of(J.intelligence[0].contacts.begin(),J.intelligence[0].contacts.end(),
            [](const auto& C){return C.current && C.observed.troops>0;}))
            return TEXT("標的は未選択。敵の札か『届く敵へ』で選ぼう。");
        return J.HasConvoy() ? TEXT("確認中の敵なし。護送路を空け、指揮を進めよう。") : TEXT("確認中の敵なし。見えている敵を指定・索敵しよう。");
    }
    return FString();
}
void ATacticalField::BuildTacticAvailability()
{
    auto& H=State->HUD;H.TacticAvailability=TacticReservationBlockReason();
    H.bTacticUnavailable=!H.TacticAvailability.IsEmpty();
    if(H.bTacticUnavailable) return;
    const auto& J=State->Journey;const auto Tactic=State->SelectedTactics[State->Selected];
    if(TacticChain::Definition(Tactic).targetsEnemy)
    {
        for(const auto& Read:H.TacticTargets) if(Read.bSelected)
        {
            H.bTacticUnavailable=!Read.bReady;
            H.TacticAvailability=Read.bReady && Tactic!=ChainTactic::Ambush ? (Tactic==ChainTactic::Lure ? TEXT("後退先あり。予約から水色の候補を指定。"):
                Read.Step==1 ? TEXT("単独で発動できます。予約 → 発動 / C。"):
                FString::Printf(TEXT("第%d手の成立見込み / 火力%d％"),Read.Step,Read.ComboPercent)):
                Read.Detail.Left(Read.Detail.Find(TEXT("\n"))<0 ? Read.Detail.Len():Read.Detail.Find(TEXT("\n")));
            return;
        }
    }
    auto Orders=State->Orders;
    Orders.push_back({State->Selected,TacticChain::Definition(Tactic).targetsEnemy ? State->Target:-1,Tactic,-1});
    const auto Preview=J.Preview(Orders);
    if(Preview.completed==int(Orders.size())) H.TacticAvailability=Orders.size()==1 ? TEXT("単独で発動できます。予約 → 発動 / C。") : TEXT("連鎖に追加できます。予約欄で順番を確認。");
    else
    {
        H.bTacticUnavailable=true;
        H.TacticAvailability=Preview.events.empty() ? TEXT("予約欄で成立条件を確認してください。") : JourneyText(Preview.events.back().reason);
    }
}
void ATacticalField::RetargetObservedEnemy()
{
    if(IsPlaying() || State->Journey.stage!=JourneyStage::Battle || State->Target<0) return;
    const auto& Known=State->Journey.intelligence[0];const auto* Current=Known.Find(State->Target);
    if(Current && Current->current && Current->observed.troops>0) return;
    // Only target a live observed contact. Hidden army slots never authorize selection.
    State->Target=-1;
    for(const auto& Contact:Known.contacts)
        if(Contact.current && Contact.observed.troops>0 && State->Journey.world.Hostile(State->Journey.world.player,Contact.observed.faction))
        { State->Target=Contact.id;break; }
}
