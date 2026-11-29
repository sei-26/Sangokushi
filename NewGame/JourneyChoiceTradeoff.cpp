#include "JourneyChoiceTradeoff.hpp"
#include "JourneyBattleMomentum.hpp"
namespace frontline
{
    std::unique_ptr<StrategistJourney> ForecastJourneyChoice(const StrategistJourney& j,const std::vector<ChainOrder>& orders)
    {
        auto copy=std::make_unique<StrategistJourney>(j);
        for(int a=0;a<int(copy->world.armies.size());++a) if(j.world.Hostile(j.world.player,j.world.armies[a].faction))
        {
            const auto* seen=j.intelligence[0].Find(a);
            if(seen && seen->current) copy->world.armies[a]=seen->observed;
            else copy->world.armies[a].troops=0;
        }
        if(!orders.empty())
        {
            auto result=copy->chain.Execute(copy->world,copy->intelligence[0],orders,j.campaignFlow);
            if(result.completed!=int(orders.size())) return {};
            RecordBattleMomentum(*copy,result);
        }
        for(auto& c:copy->intelligence[0].contacts) if(c.current) c.observed=copy->world.armies[c.id];
        return copy;
    }
    JourneyChoiceTradeoff ReadJourneyChoiceTradeoff(const StrategistJourney& j,const std::vector<ChainOrder>& orders)
    {
        JourneyChoiceTradeoff out;
        if(orders.empty()) return out;
        const auto forecast=ForecastJourneyChoice(j,orders);if(!forecast) return out;
        out.valid=true;const auto& w=forecast->world;
        for(const auto& o:orders)
        { out.participants|=1<<o.army;out.moraleCost[o.army]+=TacticChain::Definition(o.tactic).moraleCost; }
        for(int a=0;a<3;++a)
        {
            const auto& unit=w.armies[a];out.moraleAfter[a]=unit.morale;
            if(out.participants&(1<<a)) continue;
            auto& reason=out.reserveReason[a];
            if(!TacticChain::Living(w,a)) { reason=U"戦場にいない";continue; }
            if(forecast->chain.spent[a]) { reason=U"行動済み";continue; }
            if(unit.troops<150) { reason=U"兵150未満";continue; }
            if(unit.morale<15) { reason=U"士気15未満";continue; }
            bool ready=false;
            for(const auto tactic:TacticChain::Loadout(w,a))
            {
                const auto& info=TacticChain::Definition(tactic);
                if(!info.targetsEnemy) ready|=forecast->Preview({{a,-1,tactic,-1}}).completed==1;
                else if(tactic!=ChainTactic::Lure)
                    for(const auto& c:forecast->intelligence[0].contacts)
                        if(c.current && c.observed.troops>0 && w.Hostile(w.player,c.observed.faction) &&
                            forecast->Preview({{a,c.id,tactic,-1}}).completed==1) { ready=true;break; }
                if(ready) break;
            }
            if(ready) out.readyReserves|=1<<a;
            reason=ready ? (forecast->chain.disordered[a] ? U"混乱中・成立する戦法あり":U"成立する戦法あり"):
                U"届く戦法なし・配置を検討";
        }
        return out;
    }
}
