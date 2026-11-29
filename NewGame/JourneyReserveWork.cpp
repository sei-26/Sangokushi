#include "JourneyReserveWork.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyRealtime.hpp"
#include <memory>
namespace frontline
{
    std::vector<JourneyReserveWork> ReadReserveWork(const StrategistJourney& j,const std::vector<ChainOrder>& prefix)
    {
        std::vector<JourneyReserveWork> result;auto forecast=std::make_unique<StrategistJourney>(j);
        for(int a=0;a<int(forecast->world.armies.size());++a) if(j.world.Hostile(j.world.player,j.world.armies[a].faction))
        {
            const auto* seen=j.intelligence[0].Find(a);
            if(seen && seen->current) forecast->world.armies[a]=seen->observed;
            else forecast->world.armies[a].troops=0;
        }
        if(!prefix.empty() && forecast->chain.Execute(forecast->world,j.intelligence[0],prefix,j.campaignFlow).completed!=int(prefix.size())) return result;
        // No visibility refresh from a hypothetical position.
        for(auto& contact:forecast->intelligence[0].contacts) if(contact.current) contact.observed=forecast->world.armies[contact.id];
        const auto& w=forecast->world;
        const bool main=w.armies.size()>5 && TacticChain::Living(w,5) && w.armies[5].faction==w.player && !j.HasConvoy();
        for(int a=0;a<3;++a)
        {
            if(std::any_of(prefix.begin(),prefix.end(),[&](const auto& o){return o.army==a;})) continue;
            JourneyReserveWork r;r.officer=a;const auto& actor=w.armies[a];const std::u32string name=w.generals[actor.general].name+U"：";
            if(!TacticChain::Living(w,a) || actor.troops<150) r.text=name+U"兵が足りず援護不可";
            else if(forecast->chain.spent[a]) r.text=name+U"この指揮は行動済み";
            else if(forecast->chain.disordered[a]) r.text=name+U"混乱中・まず立て直す";
            else if(actor.morale<15) r.text=name+U"士気不足・まず立て直す";
            else if(CanGuideColumn(*forecast,a)) { r.priority=100;r.text=name+U"本隊の露払い（行動・士気8）"; }
            else if(main)
            {
                for(auto tactic:TacticChain::Loadout(w,a))
                {
                    if(TacticChain::Definition(tactic).targetsEnemy || w.MapDistance(actor.tile,w.armies[5].tile)>2) continue;
                    const auto support=forecast->Preview({{a,-1,tactic,-1}});if(support.completed!=1) continue;
                    for(const auto& change:support.events[0].changes) if(change.army==5 &&
                        (change.morale>w.armies[5].morale || (forecast->chain.disordered[5] && !change.disordered)))
                    { r.priority=90;r.text=name+U"本隊の士気・混乱を立て直せる"; }
                }
                if(r.text.empty()) for(const auto& c:forecast->intelligence[0].contacts)
                {
                    if(!c.current || c.observed.troops<=0 || w.MapDistance(c.observed.tile,w.armies[5].tile)>1) continue;
                    for(auto tactic:TacticChain::Loadout(w,a)) if(TacticChain::Definition(tactic).targetsEnemy &&
                        forecast->Preview({{a,c.id,tactic,-1}}).completed==1)
                    { r.priority=80;r.text=name+U"本隊に接する敵へ戦法が届く";break; }
                    if(!r.text.empty()) break;
                }
                if(r.text.empty() && !forecast->chain.moved[a] && !forecast->chain.concealed[a] && actor.tile!=j.goal)
                {
                    JourneyRealtime clock;const auto path=clock.ReliefApproach(*forecast,a,w.armies[5].tile);
                    if(path.state==JourneyApproachState::Clear && path.route.size()>1)
                    {
                        const auto n=std::to_string(path.route.size()-1);r.priority=40;
                        r.text=name+U"本隊への援護へ最短"+std::u32string(n.begin(),n.end())+U"歩";
                    }
                }
            }
            if(r.text.empty()) r.text=name+(actor.tile==j.goal ? U"旗に残して次の攻めを支える":U"今は届く援護なし・配置を検討");
            result.push_back(std::move(r));
        }
        std::stable_sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.priority>b.priority;});return result;
    }
}
