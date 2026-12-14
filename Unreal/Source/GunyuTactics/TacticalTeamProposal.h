#pragma once
#include "TacticalPresentation.h"
#include "TacticChain.hpp"

namespace gunyuteam
{
    // Speak only for the attacks already accepted by the public forecast.
    // There is no second plan, target selection or stored sequence here.
    inline const TCHAR* Line(const std::vector<frontline::ChainOrder>& Orders,int Step,bool Prepared)
    {
        using T=frontline::ChainTactic;
        const auto& O=Orders[Step];
        const int Previous=Step ? Orders[Step-1].army:-1;
        const int Next=Step+1<int(Orders.size()) ? Orders[Step+1].army:-1;
        switch(O.tactic)
        {
        case T::Lure:
            return Next==1 && Orders[Step+1].tactic==T::Ambush && Prepared ?
                TEXT("敵が見えた。私が森へ誘おう。"):TEXT("私が引けば、敵は追ってくる。");
        case T::Ambush:
            if(Prepared)
                return Previous==0 && Orders[Step-1].tactic==T::Lure ?
                    TEXT("兄者、森に入れば私の番だ。"):TEXT("森から私が横腹を突きます。");
            return Next==2 ? TEXT("翼徳、私が隙を作る。"):TEXT("私が斬り込み、隙を作ろう。");
        case T::Breakthrough:
            if(Previous==1 && Orders[Step-1].tactic==T::Ambush)
                return Prepared ? TEXT("待ってたぜ！　俺が突っ込む！"):TEXT("おう！　その隙に飛び込むぜ！");
            if(Previous==1) return TEXT("兄貴の次は俺の番だ！");
            if(Previous==0) return TEXT("兄者、そこをどいてくれ！");
            return TEXT("俺が道をこじ開けてやらあ！");
        case T::Feint:
            if(O.army==0) return TEXT("私に敵の目を引きつけよう。");
            if(O.army==1) return TEXT("私が隙を作る。見逃すな。");
            return TEXT("こっちを向かせりゃいいんだな！");
        case T::Disrupt:
            if(O.army==0) return Previous==2 ? TEXT("翼徳、私も続くぞ！"):TEXT("私が敵の構えを崩そう。");
            if(O.army==1) return TEXT("敵の構えは私が崩します。");
            return TEXT("そんな守り、俺が崩すぜ！");
        case T::AzureDragon: return TEXT("この一太刀に賭けましょう。");
        case T::SerpentRoar: return TEXT("俺のひと声で腰を抜かすぜ！");
        default: return TEXT("");
        }
    }

    inline bool Show(const FTacticalPresentation& H,int Hover,int HoverVersion)
    {
        if(!H.bBattle || H.bBusy || H.TeamProposal.Num()<2 || H.BattleChoices.Num()!=2 ||
            H.TeamProposal.Num()!=H.BattleChoices[1].Attackers.Num()) return false;
        return Hover<0 ? H.bIntroduceTeam : Hover==1 && HoverVersion==H.BattleChoiceVersion;
    }
}
