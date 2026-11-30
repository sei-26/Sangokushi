#include "JourneyXuzhouRead.hpp"
#include "StrategistJourney.hpp"
#include <memory>
namespace frontline
{
    namespace
    {
        std::unique_ptr<Campaign> PublicBoard(const StrategistJourney& j)
        {
            auto w=std::make_unique<Campaign>(j.world);
            for(auto& a:w->armies) if(a.faction!=w->player) a.troops=0;
            for(const auto& c:j.intelligence[0].contacts) if(c.current) w->armies[c.id]=c.observed;
            return w;
        }
        std::vector<int> Route(Campaign& w,int goal)
        {
            std::vector<int> route{w.armies[5].tile};
            for(int n=0;n<64 && route.back()!=XuzhouArrival;++n)
            {
                const int next=JourneyAdvanceStep(w,route.back(),XuzhouArrival,true,goal);
                if(next==route.back()) break;
                route.push_back(next);w.armies[5].tile=next;
            }
            return route;
        }
    }
    XuzhouReliefRead ReadXuzhouRelief(const StrategistJourney& j)
    {
        XuzhouReliefRead r;
        if(!j.HasXuzhou() || !j.HasGrandBattle() || j.world.armies.size()!=GrandBattleArmyCount) return r;
        const auto& w=j.world;r.focus=j.goal;
        if(!TacticChain::Living(w,5)) {r.reason=XuzhouStop::Lost;r.focus=w.armies[5].tile;return r;}
        for(int a=0;a<3;++a) if(w.armies[a].tile==j.goal && CanOccupyObjective(w.armies[a])) r.flagHeld=true;
        if(!j.battleReview.grand.openedOn) {r.reason=XuzhouStop::Breach;return r;}
        if(!r.flagHeld) {r.reason=XuzhouStop::Flag;return r;}
        auto EnemyNear=[&](int tile)
        {
            for(const auto& c:j.intelligence[0].contacts)
                if(c.current && w.Hostile(w.player,c.observed.faction) && CanOccupyObjective(c.observed) && w.MapDistance(tile,c.observed.tile)<=1) return c.id;
            return -1;
        };
        r.enemy=EnemyNear(j.goal);
        if(r.enemy>=0) {r.reason=XuzhouStop::FlagThreat;r.focus=j.intelligence[0].Find(r.enemy)->observed.tile;return r;}
        const int at=w.armies[5].tile;
        if(at==XuzhouArrival) {r.reason=XuzhouStop::Arrived;return r;}
        if(j.chain.disordered[5]) {r.reason=XuzhouStop::Disorder;r.focus=at;return r;}
        r.enemy=EnemyNear(at);
        if(r.enemy>=0) {r.reason=XuzhouStop::Contact;r.focus=j.intelligence[0].Find(r.enemy)->observed.tile;return r;}
        auto seen=PublicBoard(j);r.route=Route(*seen,j.goal);
        if(r.route.back()==XuzhouArrival) {r.reason=XuzhouStop::Ready;return r;}
        auto clear=PublicBoard(j);
        for(int a=0;a<int(clear->armies.size());++a) if(a!=5 && clear->armies[a].faction==w.player) clear->armies[a].troops=0;
        const auto passage=Route(*clear,j.goal);
        if(passage.back()==XuzhouArrival)
            for(int tile:passage) for(int a=0;a<int(w.armies.size());++a)
                if(a!=5 && w.armies[a].faction==w.player && TacticChain::Living(w,a) && w.armies[a].tile==tile)
                {
                    r.reason=XuzhouStop::Ally;r.focus=tile;r.blocker=a;r.route=passage;
                    if(a>=6)
                    {
                        r.enemy=EnemyNear(tile);
                        if(r.enemy>=0) r.focus=j.intelligence[0].Find(r.enemy)->observed.tile;
                    }
                    return r;
                }
        r.reason=XuzhouStop::NoPath;r.focus=at;return r;
    }
    std::u32string XuzhouReliefAdvice(const StrategistJourney& j)
    {
        const auto r=ReadXuzhouRelief(j);
        switch(r.reason)
        {
        case XuzhouStop::Breach:return U"二つの橋から、包囲の辻へ";
        case XuzhouStop::Flag:return U"辻の旗が空いた。一隊を戻そう";
        case XuzhouStop::FlagThreat:return U"辻が交戦中。敵を引き離そう";
        case XuzhouStop::Disorder:return U"援軍が混乱中。仲間を寄せて支えよう";
        case XuzhouStop::Contact:return U"援軍が接敵中。前路の敵を崩そう";
        case XuzhouStop::Ally:
        {
            const auto& name=j.world.generals[j.world.armies[r.blocker].general].name;
            if(r.blocker<3) return name+U"が進路を塞いでいる。道を譲ろう";
            if(j.chain.disordered[r.blocker]) return name+U"が混乱中。近くで支えよう";
            return name+(r.enemy>=0 ? U"が交戦中。近くの敵を崩そう":U"が道を譲る。次の合図で通そう");
        }
        case XuzhouStop::NoPath:return U"援路が塞がれた。本隊の前路を確認しよう";
        case XuzhouStop::Arrived:return U"援軍が郯城へ到着した";
        case XuzhouStop::Ready:return U"辻を保ち、青い進路を空けよう";
        case XuzhouStop::Lost:return U"援軍が崩れた。結果を確かめよう";
        default:return {};
        }
    }
}
