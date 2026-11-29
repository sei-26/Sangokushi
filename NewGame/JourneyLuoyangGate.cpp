#include "JourneyLuoyangGate.hpp"
#include <memory>
namespace frontline
{
    bool HasLuoyangColumn(const StrategistJourney& j)
    {
        return j.campaignFlow && j.grandCampaign && j.mission==LuoyangMission && j.luoyangPlan==LuoyangPlan::SouthGate &&
            j.world.armies.size()==6 && j.world.generals.size()==6 && j.world.armies[5].general==5 &&
            j.world.generals[5].name==U"孫堅本隊・入城列";
    }
    void PrepareLuoyangColumn(StrategistJourney& j)
    {
        if(!j.campaignFlow || !j.grandCampaign || j.mission!=LuoyangMission || j.luoyangPlan!=LuoyangPlan::SouthGate) return;
        General g;g.name=U"孫堅本隊・入城列";g.leadership=88;g.trait=Trait::Valiant;
        j.world.generals.push_back(g);
        Army a;a.general=5;a.tile=a.target=Campaign::At(8,10);a.food=3000;
        const int returned=j.history[YangrenMission].review.grand.yangren.mainReturned;
        a.troops=returned>0 ? returned:3500;
        j.world.armies.push_back(a);j.world.tiles[j.goal].owner=1;
    }
    void AdvanceLuoyangColumn(StrategistJourney& j)
    {
        if(!HasLuoyangColumn(j) || j.world.tiles[j.goal].owner!=0 || !j.PositionSecured(j.goal) ||
            !TacticChain::Living(j.world,5) || j.chain.disordered[5] || j.intelligence[0].EnemyNear(j.world,j.world.armies[5].tile,1)) return;
        auto seen=std::make_unique<Campaign>(j.world);
        for(auto& a:seen->armies) if(a.faction!=0) a.troops=0;
        for(const auto& c:j.intelligence[0].contacts) if(c.current) seen->armies[c.id]=c.observed;
        auto& main=j.world.armies[5];
        const int next=JourneyAdvanceStep(*seen,main.tile,LuoyangEntry,true,j.goal);
        if(next!=main.tile) { main.tile=main.target=next;++j.world.revision; }
    }
    int CheckLuoyangColumn(StrategistJourney& j)
    {
        if(!TacticChain::Living(j.world,5)) return -1;
        if(!j.PositionSecured(j.goal)) return 0;
        if(j.world.tiles[j.goal].owner!=0) { j.world.tiles[j.goal].owner=0;++j.world.revision; }
        return j.world.armies[5].tile==LuoyangEntry ? 1:0;
    }
}
