#include "JourneyBattleMomentum.hpp"
namespace frontline
{
    void PrepareBattleMomentum(StrategistJourney& j)
    {j.battleReview.momentum={};j.battleReview.momentum.tracked=j.HasGrandBattle();}
    int ReadBattleMomentumNeighbours(const StrategistJourney& j,int source)
    {
        if(!j.battleReview.momentum.tracked || source<0 || source>=GrandBattleArmyCount ||
            !(MomentumSources&(1<<source)) || (j.battleReview.momentum.broken&(1<<source))) return 0;
        const auto* flag=j.intelligence[0].Find(source);
        if(!flag || !flag->current || flag->observed.troops<=0 || !j.world.Hostile(0,flag->observed.faction)) return 0;
        int result=0;
        for(const auto& c:j.intelligence[0].contacts)
            if(c.current && c.id!=source && c.id>=3 && c.id<GrandBattleArmyCount && c.observed.troops>0 &&
                c.observed.faction==flag->observed.faction && j.world.MapDistance(flag->observed.tile,c.observed.tile)<=3) result|=1<<c.id;
        return result;
    }
    BattleMomentumForecast ReadBattleMomentumForecast(const StrategistJourney& j,const ChainResult& prediction)
    {
        BattleMomentumForecast out;
        if(!j.battleReview.momentum.tracked || !j.HasGrandBattle()) return out;
        std::array<Army,GrandBattleArmyCount> observed{};
        std::array<bool,GrandBattleArmyCount> pressured{};
        for(int a=0;a<GrandBattleArmyCount;++a) pressured[a]=j.chain.pressured[a];
        int known=0;
        for(const auto& c:j.intelligence[0].contacts)
            if(c.current && c.id>=3 && c.id<GrandBattleArmyCount && j.world.Hostile(0,c.observed.faction))
            { observed[c.id]=c.observed;known|=1<<c.id; }
        // Match actual resolution: ripple follows the completed chain, at the
        // recorded break location, against surviving neighbouring armies.
        for(const auto& e:prediction.events) for(const auto& c:e.changes)
            if(c.army>=3 && c.army<GrandBattleArmyCount && (known&(1<<c.army)))
            { observed[c.army].tile=c.tile;observed[c.army].troops=c.troops;observed[c.army].morale=c.morale;pressured[c.army]=c.pressured; }
        for(const auto& e:prediction.events)
        {
            if(!e.success || e.army<0 || e.army>2 || e.enemy<3 || e.enemy>=GrandBattleArmyCount ||
                !(known&(1<<e.enemy)) || !(MomentumSources&(1<<e.enemy)) ||
                ((j.battleReview.momentum.broken|out.sources)&(1<<e.enemy))) continue;
            const auto fact=std::find_if(e.changes.begin(),e.changes.end(),[&](const auto& c)
                { return c.army==e.enemy && (c.troops<=0 || c.morale<=25); });
            if(fact==e.changes.end()) continue;
            out.sources|=1<<e.enemy;
            for(int a=3;a<GrandBattleArmyCount;++a)
            {
                auto& unit=observed[a];
                if(!(known&(1<<a)) || a==e.enemy || unit.troops<=0 || unit.faction!=observed[e.enemy].faction ||
                    j.world.MapDistance(fact->tile,unit.tile)>3) continue;
                out.moraleLoss+=std::min(MomentumMoraleLoss,unit.morale);unit.morale=std::max(0,unit.morale-MomentumMoraleLoss);
                out.affected|=1<<a;
                if(!pressured[a]) out.newPressure|=1<<a;
                pressured[a]=true;
            }
        }
        return out;
    }
    void RecordBattleMomentum(StrategistJourney& j,ChainResult& result)
    {
        auto& m=j.battleReview.momentum;if(!m.tracked || result.prediction || !j.HasGrandBattle()) return;
        auto last=std::find_if(result.events.rbegin(),result.events.rend(),[](const auto& e){return e.success;});
        if(last==result.events.rend()) return;
        int allAffected=0;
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
            allAffected|=affected;
            m.broken|=1<<e.enemy;m.source=e.enemy;m.actor=e.army;m.turn=j.turn;m.affected=allAffected;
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
        return ReadBattleMomentumForecast(j,j.Preview(orders)).affected;
    }
}
