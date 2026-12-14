#pragma once
#include "TacticalState.h"

namespace gunyuambush
{
    // Assignment completion records history. Only the present stance and
    // terrain determine the ambush bonus for an officer who can still act.
    inline bool Hidden(const frontline::StrategistJourney& J,int Id)
    {
        return frontline::TacticChain::Living(J.world,Id) && J.chain.concealed[Id] &&
            J.world.tiles[J.world.armies[Id].tile].terrain==frontline::Terrain::Forest;
    }

    inline bool EnemyBeside(const frontline::StrategistJourney& J,int Id)
    {
        for(const auto& C:J.intelligence[0].contacts)
            if(C.current && C.observed.troops>0 && J.world.Hostile(J.world.player,C.observed.faction) &&
               J.world.MapDistance(J.world.armies[Id].tile,C.observed.tile)==1) return true;
        return false;
    }

    inline bool OfferedInChain(const FJourneyState& S)
    {
        if(S.bSupportBattleChoices || S.HUD.BattleChoices.Num()!=2 || S.BattleChoices.size()!=2) return false;
        for(const auto& O:S.BattleChoices[1].orders)
            if(O.tactic==frontline::ChainTactic::Ambush && Hidden(S.Journey,O.army)) return true;
        return false;
    }

    inline FString Badge(const frontline::StrategistJourney& J,int Id)
    {
        if(!frontline::TacticChain::Living(J.world,Id)) return TEXT("伏兵・離脱");
        if(J.chain.spent[Id]) return TEXT("伏兵役・行動済");
        if(Hidden(J,Id)) return TEXT("伏兵＋25％");
        if(J.world.armies[Id].tile!=J.assignments[Id].tile) return TEXT("伏兵・未到着");
        if(EnemyBeside(J,Id)) return TEXT("伏兵・敵隣接");
        return J.chain.moved[Id] ? TEXT("伏兵・移動済"):TEXT("伏兵・未準備");
    }

    inline FString Advice(const frontline::StrategistJourney& J,int Id)
    {
        if(!frontline::TacticChain::Living(J.world,Id)) return TEXT("この隊は戦場を離れています。");
        if(J.chain.spent[Id]) return TEXT("行動済みです。次の指揮で準備し直せます。");
        if(Hidden(J,Id)) return TEXT("森で潜伏中。伏兵の威力が25％上がり、敵を混乱させます。移動すると潜伏が解けます。");
        if(EnemyBeside(J,Id)) return TEXT("敵が隣にいるため、潜伏できません。今は通常の急襲で隙を作るか、敵を離してから森で準備しましょう。");
        if(J.world.armies[Id].tile!=J.assignments[Id].tile) return TEXT("担当の森に着いてから伏兵を準備しましょう。");
        if(J.chain.moved[Id]) return TEXT("移動済みです。森にとどまり、次の指揮で伏兵を準備しましょう。");
        return TEXT("森に到着。伏兵を準備しましょう。周囲の敵に見破られることがあります。");
    }

    // Use the observed enemy's predicted destination, never a private unit
    // position. This is a warning for the tutorial's single lure only.
    inline bool ExposesGuan(const frontline::StrategistJourney& J,const frontline::ChainEvent& Event)
    {
        if(!Event.success || Event.tactic!=frontline::ChainTactic::Lure || !Hidden(J,1) ||
           !frontline::StrategistJourney::OnMap(Event.to)) return false;
        const int Forest=J.world.armies[1].tile;
        return J.world.MapDistance(Forest,Event.to)==1 && J.world.ClearShot(Event.to,Forest);
    }
}
