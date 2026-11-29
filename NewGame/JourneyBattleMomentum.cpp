#include "JourneyBattleMomentum.hpp"
#include <memory>
namespace frontline
{
    void PrepareBattleMomentum(StrategistJourney& j)
    {j.battleReview.momentum={};j.battleReview.momentum.tracked=j.HasGrandBattle();}
    void RecordBattleMomentum(StrategistJourney& j,ChainResult& result)
    {
        auto& m=j.battleReview.momentum;if(!m.tracked || result.prediction || !j.HasGrandBattle()) return;
        auto last=std::find_if(result.events.rbegin(),result.events.rend(),[](const auto& e){return e.success;});
        if(last==result.events.rend()) return;
        for(const auto& e:result.events)
        {
            if(!e.success || e.army<0 || e.army>2 || e.enemy<0 || e.enemy>=GrandBattleArmyCount ||
                !(MomentumSources&(1<<e.enemy)) || (m.broken&(1<<e.enemy))) continue;
            const auto fact=std::find_if(e.changes.begin(),e.changes.end(),[&](const auto& c){return c.army==e.enemy && (c.troops<=0 || c.morale<=25);});
            if(fact==e.changes.end() || !j.world.Hostile(0,j.world.armies[e.enemy].faction)) continue;
            const int center=fact->tile;int affected=0;
            for(int a=3;a<int(j.world.armies.size());++a)
            {
                auto& unit=j.world.armies[a];
                if(a==e.enemy || unit.faction!=j.world.armies[e.enemy].faction || !TacticChain::Living(j.world,a) ||
                    j.world.MapDistance(center,unit.tile)>3) continue;
                unit.morale=std::max(0,unit.morale-MomentumMoraleLoss);j.chain.pressured[a]=true;affected|=1<<a;
                const auto* seen=j.intelligence[0].Find(a);
                if(seen && seen->current)
                {
                    auto prior=std::find_if(last->changes.begin(),last->changes.end(),[&](const auto& c){return c.army==a;});
                    ChainUnitChange change{a,unit.tile,unit.troops,unit.morale,j.chain.concealed[a],j.chain.disordered[a],true,j.chain.inspired[a]};
                    if(prior!=last->changes.end()) *prior=change;else last->changes.push_back(change);
                    j.intelligence[0].RecordAttackResult(j.world,a);
                }
            }
            m.broken|=1<<e.enemy;m.source=e.enemy;m.actor=e.army;m.turn=j.turn;m.affected=affected;
            last->reason+=U" 指揮の旗を崩した。近い敵の戦意と守りが揺らぐ。";++j.world.revision;
        }
    }
    void RecordBattleMomentumAttack(StrategistJourney& j,int actor,int target)
    {
        if(target<0 || target>=int(j.world.armies.size())) return;
        const auto& a=j.world.armies[target];ChainResult result;ChainEvent e;e.army=actor;e.enemy=target;e.success=true;
        e.changes.push_back({target,a.tile,a.troops,a.morale,j.chain.concealed[target],j.chain.disordered[target],j.chain.pressured[target],j.chain.inspired[target]});
        result.events.push_back(e);RecordBattleMomentum(j,result);
    }
    int PreviewBattleMomentum(const StrategistJourney& j,const std::vector<ChainOrder>& orders)
    {
        if(!j.battleReview.momentum.tracked || orders.empty()) return 0;
        auto copy=std::make_unique<StrategistJourney>(j);
        for(int a=0;a<int(copy->world.armies.size());++a) if(j.world.Hostile(0,j.world.armies[a].faction))
        {
            const auto* seen=j.intelligence[0].Find(a);
            if(seen && seen->current) copy->world.armies[a]=seen->observed;else copy->world.armies[a].troops=0;
        }
        auto result=copy->chain.Execute(copy->world,copy->intelligence[0],orders,copy->campaignFlow);
        const int before=copy->battleReview.momentum.broken;RecordBattleMomentum(*copy,result);
        return copy->battleReview.momentum.broken!=before ? copy->battleReview.momentum.affected:0;
    }
}
