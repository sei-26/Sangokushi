#include "JourneyAutoBattle.hpp"
#include "JourneyXuzhouRead.hpp"
#include <memory>
namespace frontline
{
    void CoordinateYangrenRally(const StrategistJourney& j,JourneyAutoPlan& plan)
    {
        const bool xuzhou=j.HasXuzhou() && j.battleReview.grand.openedOn;
        if((!j.HasYangrenStrategy() && !xuzhou) || j.battleReview.grand.ralliedOn ||
            (j.HasYangrenStrategy() && j.battleReview.grand.yangren.approach==YangrenApproach::Forest && !j.YangrenFirstChargeBroken())) return;
        const int arrival=xuzhou ? XuzhouArrival:YangrenRally;
        // The column cannot march while engaged. Reserving its future lane
        // here would prevent its escort from reaching the very enemy blocking it.
        if(xuzhou)
        {
            const auto r=ReadXuzhouRelief(j);
            if(r.reason!=XuzhouStop::Ready && r.reason!=XuzhouStop::Ally) return;
        }
        else if(j.chain.disordered[5] || j.intelligence[0].EnemyNear(j.world,j.world.armies[5].tile,1)) return;
        auto seen=std::make_unique<Campaign>(j.world);
        for(auto& a:seen->armies) if(a.faction!=0) a.troops=0;
        for(const auto& c:j.intelligence[0].contacts) if(c.current) seen->armies[c.id]=c.observed;
        auto clear=std::make_unique<Campaign>(*seen);
        for(int a=0;a<3;++a) if(clear->armies[a].tile!=j.goal) clear->armies[a].troops=0;
        std::vector<int> passage;
        for(const auto* board:{seen.get(),clear.get()})
        {
            const int next=JourneyAdvanceStep(*board,board->armies[5].tile,arrival,true,j.goal);
            if(next!=board->armies[5].tile) passage.push_back(next);
        }
        std::vector<int> reserved;
        for(const auto& p:j.PlanGrandAllies()) if(p.next!=p.from) reserved.push_back(p.next);
        for(int a=0;a<3;++a)
        {
            if(!TacticChain::Living(j.world,a) || j.chain.moved[a] || j.world.armies[a].tile==j.goal) continue;
            const int from=j.world.armies[a].tile;
            if(std::find(passage.begin(),passage.end(),from)==passage.end())
            {
                const auto r=plan.movement.Route(j,a);
                if(r.size()>1 && std::find(passage.begin(),passage.end(),r[1])!=passage.end())
                { plan.movement.orders[a]={};plan.reasons[a]=xuzhou ? U"田楷の援軍を先に通す。辻と東の道を守る！":U"孫堅の進路を先に空ける。次の反撃に備えて待つ！"; }
                continue;
            }
            if(std::any_of(plan.tactics.begin(),plan.tactics.end(),[&](const auto& o){return o.army==a;})) continue;
            int best=-1,score=100000;
            for(int tile:seen->MapNeighbors(from))
            {
                if(tile==j.goal || tile==arrival || std::find(passage.begin(),passage.end(),tile)!=passage.end() ||
                    std::find(reserved.begin(),reserved.end(),tile)!=reserved.end()) continue;
                auto move=plan.movement;
                if(!move.Queue(j,a,JourneyDirective::March,tile) || move.Route(j,a).size()!=2) continue;
                const int value=seen->MapDistance(tile,j.goal);
                if(value<score) { best=tile;score=value; }
            }
            if(best>=0) { plan.movement.Queue(j,a,JourneyDirective::March,best);reserved.push_back(best);plan.reasons[a]=xuzhou ? U"援軍の道を一歩空ける！ 城へ通すまで辻を守る。":U"南道を一歩空ける！ 孫堅が来たら、隣の旗で反撃を受ける。"; }
        }
    }
}
