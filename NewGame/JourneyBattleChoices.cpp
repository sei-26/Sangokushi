#include "JourneyBattleChoices.hpp"
#include <algorithm>
#include "JourneyReserveWork.hpp"
#include "JourneyBattleMomentum.hpp"
#include <limits>
namespace frontline
{
    std::vector<int> BattleChoiceContext(const StrategistJourney& j,int target)
    {
        std::vector<int> key{int(j.stage),j.mission,j.turn,j.goal,j.Definition().secondGoal,target,j.campaignFlow ? 1:0,int(j.Definition().kind),j.convoyStep,j.HasConvoy() ? 1:0};
        auto Add=[&](int id,const Army& a)
        {
            key.insert(key.end(),{id,a.general,a.tile,a.troops,a.morale,int(a.stance),a.faction,int(a.arm),a.supplied ? 1:0,a.retreat ? 1:0});
            const auto& g=j.world.generals[a.general];
            key.insert(key.end(),{g.leadership,g.politics,g.intelligence,g.charm,int(g.trait),int(g.tactic)});
            for(const auto* flags:{&j.chain.spent,&j.chain.moved,&j.chain.concealed,&j.chain.disordered,&j.chain.pressured,&j.chain.inspired,&j.chain.signatureUsed})
                key.push_back(id>=0 && id<int(flags->size()) && (*flags)[id] ? 1:0);
        };
        for(int a=0;a<3 && a<int(j.world.armies.size());++a) Add(a,j.world.armies[a]);
        for(int a=3;a<int(j.world.armies.size());++a) if(j.world.armies[a].faction==j.world.player) Add(a,j.world.armies[a]);
        key.insert(key.end(),{int(j.battleReview.campaign.aim),j.battleReview.campaign.escortOn,j.battleReview.campaign.columnMovedOn,int(j.world.tiles[j.goal].owner)});
        key.push_back(j.depotInterception);
        key.push_back(j.battleReview.momentum.tracked);key.push_back(j.battleReview.momentum.broken);
        if(j.HasXuzhou()) key.push_back(j.battleReview.grand.openedOn);
        // Stale contacts and private enemy positions never invalidate a visible choice.
        for(const auto& c:j.intelligence[0].contacts) if(c.current) Add(c.id,c.observed);
        for(int y=0;y<StrategistJourney::Rows;++y) for(int x=0;x<StrategistJourney::Columns;++x)
        { key.push_back(int(j.world.tiles[Campaign::At(x,y)].terrain));key.push_back(j.intelligence[0].visible[Campaign::At(x,y)] ? 1:0); }
        return key;
    }
    namespace
    {
        struct RatedChoice { JourneyBattleChoice plan;int score=std::numeric_limits<int>::min(); };
        RatedChoice Evaluate(const StrategistJourney& j,int target,const std::vector<ChainOrder>& orders)
        {
            RatedChoice rated;auto& out=rated.plan;const auto preview=j.Preview(orders);
            if(preview.completed!=int(orders.size()) || preview.events.size()!=orders.size()) return rated;
            out.target=target;out.orders=orders;
            std::array<int,3> survivors{};
            const auto* column=j.depotInterception ? j.intelligence[0].Find(4):nullptr;
            const int roadblock=column && column->current ? column->observed.tile+1:-1;
            int targetTile=j.intelligence[0].Find(target)->observed.tile;
            int targetTroops=j.intelligence[0].Find(target)->observed.troops;
            const int initialTargetTile=targetTile,initialTargetTroops=targetTroops;
            for(int a=0;a<3;++a) survivors[a]=j.world.armies[a].troops;
            for(const auto& order:orders) out.moraleCost+=TacticChain::Definition(order.tactic).moraleCost;
            for(const auto& event:preview.events)
            {
                if(event.enemy==target) out.damage+=event.damage;
                for(const auto& change:event.changes)
                {
                    if(change.army==target)
                    {
                        out.disordered=change.disordered;out.pressured=change.pressured;
                        targetTile=change.tile;targetTroops=change.troops;
                    }
                    if(change.army>=0 && change.army<3)
                    {
                        const int from=j.world.armies[change.army].tile;
                        if(from==roadblock && change.tile!=from) return {};
                        if(j.Definition().kind==JourneyObjective::HoldPositions && (from==j.goal || from==j.Definition().secondGoal) && change.tile!=from) return {};
                        if(j.HasConvoy() && change.tile!=from)
                        {
                            const auto& path=j.ConvoyPath();const int next=path[std::min(j.convoyStep+1,int(path.size())-1)];
                            if(change.tile==next) return {};
                        }
                        survivors[change.army]=change.troops;
                    }
                }
            }
            for(int a=0;a<3;++a) out.friendlyLoss+=std::max(0,j.world.armies[a].troops-survivors[a]);
            const auto wave=ReadBattleMomentumForecast(j,preview);out.shakenEnemies=wave.affected;out.brokenFlags=wave.sources;
            if(roadblock>=0 && target==3 && j.DepotGuardProtects(column->observed.tile,initialTargetTile,initialTargetTroops,j.chain.disordered[3]))
                out.opensDepotColumn=!j.DepotGuardProtects(column->observed.tile,targetTile,targetTroops,out.disordered);
            rated.score=out.damage+(out.disordered && !j.chain.disordered[target] ? 180:0)+
                (out.pressured && !j.chain.pressured[target] ? 80:0)-out.friendlyLoss+(out.opensDepotColumn ? 250:0)+wave.moraleLoss*2;
            for(int a=3;a<GrandBattleArmyCount;++a) if(wave.newPressure&(1<<a)) rated.score+=30;
            return rated;
        }
        bool Better(const RatedChoice& a,const RatedChoice& b)
        {
            return a.score>b.score || (a.score==b.score && !a.plan.orders.empty() &&
                (a.plan.moraleCost<b.plan.moraleCost || (a.plan.moraleCost==b.plan.moraleCost && a.plan.orders.size()<b.plan.orders.size())));
        }
        RatedChoice Extend(const StrategistJourney& j,int target,const std::vector<ChainOrder>& prefix,std::vector<RatedChoice>* starts=nullptr)
        {
            RatedChoice best;
            for(int a=0;a<3;++a)
            {
                if(!TacticChain::Living(j.world,a) || j.chain.spent[a] ||
                   std::any_of(prefix.begin(),prefix.end(),[&](const ChainOrder& o) { return o.army==a; })) continue;
                if(j.Definition().kind==JourneyObjective::HoldPositions && (j.world.armies[a].tile==j.goal || j.world.armies[a].tile==j.Definition().secondGoal)) continue;
                for(auto tactic:TacticChain::Loadout(j.world,a))
                {
                    const auto& info=TacticChain::Definition(tactic);
                    if((info.unique && !j.depotInterception) || !info.targetsEnemy || tactic==ChainTactic::Lure) continue;
                    auto orders=prefix;orders.push_back({a,target,tactic,-1});
                    auto choice=Evaluate(j,target,orders);
                    if(starts && !choice.plan.orders.empty()) starts->push_back(choice);
                    if(Better(choice,best)) best=std::move(choice);
                }
            }
            return best;
        }
    }
    std::vector<JourneyBattleChoice> ReadJourneyBattleChoices(const StrategistJourney& j,int target)
    {
        const auto* seen=j.intelligence[0].Find(target);
        if(j.depotInterception && target==4) return {};
        if(j.stage!=JourneyStage::Battle || !seen || !seen->current || seen->observed.troops<=0 ||
           !j.world.Hostile(0,seen->observed.faction) || target<0 || target>=int(j.chain.disordered.size())) return {};
        std::vector<RatedChoice> starts;
        auto solo=Extend(j,target,{},&starts);
        if(solo.plan.orders.empty() || solo.score<=0) return {};
        auto team=solo;
        // A bait-and-pincer plan can be worthwhile even when the bait alone is not.
        for(int a=0;a<3;++a)
        {
            if(!TacticChain::Living(j.world,a) || j.chain.spent[a] || j.world.armies[a].tile==j.goal || j.world.armies[a].tile==j.Definition().secondGoal ||
               !TacticChain::CanUse(j.world,a,ChainTactic::Lure)) continue;
            for(int tile:j.world.MapNeighbors(j.world.armies[a].tile))
            {
                if(!StrategistJourney::OnMap(tile) || !j.intelligence[0].visible[tile]) continue;
                if(j.HasConvoy() && std::find(j.ConvoyPath().begin(),j.ConvoyPath().end(),tile)!=j.ConvoyPath().end()) continue;
                auto bait=Evaluate(j,target,{{a,target,ChainTactic::Lure,tile}});
                if(!bait.plan.orders.empty()) starts.push_back(std::move(bait));
            }
        }
        for(auto candidate:starts)
        {
            for(int step=1;step<3;++step)
            {
                auto next=Extend(j,target,candidate.plan.orders);
                if(next.plan.orders.empty() || !Better(next,candidate)) break;
                candidate=std::move(next);
            }
            if(candidate.plan.orders.size()>1 && Better(candidate,team)) team=std::move(candidate);
        }
        const auto& t=team.plan;
        std::vector<JourneyBattleChoice> result{std::move(solo.plan)};
        if(t.orders.size()>1 && (t.damage>result[0].damage || (t.disordered && !result[0].disordered) ||
            (t.pressured && !result[0].pressured) || (t.opensDepotColumn && !result[0].opensDepotColumn) ||
            (t.brokenFlags&~result[0].brokenFlags) || (t.shakenEnemies&~result[0].shakenEnemies))) result.push_back(std::move(team.plan));
        for(auto& choice:result)
        {
            for(const auto& work:ReadReserveWork(j,choice.orders)) choice.reserveWork.push_back(work.text);
        }
        return result;
    }
}
