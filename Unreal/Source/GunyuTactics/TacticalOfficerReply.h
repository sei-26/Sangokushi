#pragma once
#include "TacticalState.h"

namespace gunyureply
{
    // A reply points at the existing solo card. It never computes a second
    // attack, selects a unit or carries a combo across separate decisions.
    inline FTacticalPresentation::FOfficerReply Read(const FJourneyState& State)
    {
        using namespace frontline;
        const auto& H=State.HUD;
        const auto& J=State.Journey;
        if(State.SoloReplyTurn!=J.turn || !H.bBattle || H.bGuardOrder || H.bBusy ||
           State.bAutoBattle || State.Input!=ETacticalInput::Select || State.bSupportBattleChoices ||
           !State.Orders.empty() || State.ChainSignal.Armed() || H.BattleChoices.IsEmpty() ||
           J.lastChain.completed!=1 || J.lastChain.events.size()!=1 || J.lastChain.prediction) return {};

        const auto& Last=J.lastChain.events.front();
        const auto& Card=H.BattleChoices[0];
        const int Id=Card.Actor;
        if(!Last.success || Last.army<0 || Last.army>=3 || !J.chain.spent[Last.army] ||
           Last.enemy<3 || Last.enemy!=Card.Target || Last.enemy!=State.Target ||
           Id<0 || Id>=3 || Id==Last.army || Card.Attackers.Num()!=1 || Card.Attackers[0]!=Id ||
           !TacticChain::Living(J.world,Id) || J.chain.spent[Id]) return {};

        const auto* Contact=J.intelligence[0].Find(Last.enemy);
        if(!Contact || !Contact->current || Contact->observed.troops<=0) return {};
        const bool Lured=Last.tactic==ChainTactic::Lure;
        const bool Ambush=Last.tactic==ChainTactic::Ambush;
        const bool Opening=J.chain.disordered[Last.enemy] || J.chain.pressured[Last.enemy];
        const TCHAR* Line;
        if(Id==0)
            Line=Last.army==2 ? TEXT("翼徳、少しは私にも働かせてくれ。"):
                Opening ? TEXT("雲長が開けてくれた道だ。私が行こう。"):TEXT("雲長、ここは私に任せてくれ。");
        else if(Id==1)
            Line=Lured && Last.army==0 ? TEXT("兄者、そこまでで結構。あとは私が。"):
                Last.army==2 ? TEXT("翼徳、ひと息つけ。次は私の番だ。"):
                Opening ? TEXT("兄者、見えました。あの隙です。"):TEXT("軍師、合図を。私が参る。");
        else
            Line=Ambush && Last.army==1 ? TEXT("関羽の兄貴、俺の分も残しとけよ！"):
                Lured ? TEXT("おいおい、俺の前まで来ちまったぜ！"):
                Opening ? TEXT("がら空きだ！　軍師、俺に行かせろ！"):TEXT("待ちくたびれたぜ。俺の出番だろ？");
        return {Id,Last.enemy,Line};
    }
}
