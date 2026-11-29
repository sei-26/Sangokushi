#include "JourneyLuoyangGate.hpp"
#include "JourneyCouncil.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<StrategistJourney> Seed()
{
    auto j=std::make_unique<StrategistJourney>();j->ResetCampaign();j->Meet();j->mission=LuoyangMission;
    j->coalitionPlan=CoalitionPlan::Protect;j->luoyangPlan=LuoyangPlan::SouthGate;
    j->grandCampaign=j->grandStrategyCampaign=j->coalitionBattleCampaign=j->yangrenStrategyCampaign=true;
    for(int m=0;m<LuoyangMission;++m) j->history[m].completed=j->history[m].won=j->history[m].campaignFlow=true;
    j->SelectDifficulty(JourneyDifficulty::Story);assert(j->Prepare(0,0));
    j->world.armies[0].tile=j->world.armies[0].target=j->goal;
    j->world.armies[1].tile=j->world.armies[1].target=Campaign::At(13,5);
    j->world.armies[2].tile=j->world.armies[2].target=Campaign::At(8,9);
    for(int a:{3,4}) j->world.armies[a].troops=0;
    j->chain.Reset(j->world);j->RefreshIntelligence();CheckLuoyangColumn(*j);j->intelligence[0].visible.fill(false);return j;
}
int main()
{
    auto p=Seed();auto& j=*p;assert(ReadLuoyangColumn(j).reason==ColumnStop::Ready && CanGuideColumn(j,2));
    const int morale=j.world.armies[2].morale,revision=j.world.revision;
    j.chain.disordered[5]=true;assert(ReadLuoyangColumn(j).reason==ColumnStop::Disorder && !GuideColumn(j,2));
    assert(j.world.armies[2].morale==morale && j.world.revision==revision && !j.chain.spent[2]);j.chain.disordered[5]=false;
    j.world.armies[0].tile=Campaign::At(10,5);assert(ReadLuoyangColumn(j).reason==ColumnStop::Flag && !CanGuideColumn(j,2));
    j.world.armies[0].tile=j.goal;
    j.world.armies[4].troops=1500;j.world.armies[4].tile=Campaign::At(9,10);j.RefreshIntelligence();
    assert(ReadLuoyangColumn(j).reason==ColumnStop::Contact && !CanGuideColumn(j,2));
    for(auto& c:j.intelligence[0].contacts) c.current=false;
    j.intelligence[0].visible.fill(false);assert(ReadLuoyangColumn(j).reason==ColumnStop::Ready);
    j.world.armies[4].troops=0;
    for(auto& tile:j.world.tiles) tile.terrain=Terrain::River;
    for(int tile:{Campaign::At(8,10),Campaign::At(9,10),Campaign::At(10,10),Campaign::At(11,10),Campaign::At(12,10),Campaign::At(12,9),Campaign::At(12,8),Campaign::At(12,7),Campaign::At(12,6),Campaign::At(12,5),LuoyangEntry,j.goal}) j.world.tiles[tile].terrain=Terrain::Plain;
    j.world.armies[2].tile=Campaign::At(9,10);auto blocked=ReadLuoyangColumn(j);
    if(blocked.reason!=ColumnStop::Ally) std::cerr<<"Block fixture: reason="<<int(blocked.reason)<<" tile="<<blocked.tile<<" blocker="<<blocked.blocker<<"\n";
    assert(blocked.reason==ColumnStop::Ally && blocked.blocker==2 && !CanGuideColumn(j,2));
    auto& c=j.history[CoalitionMission].review.grand.coalition;c.returnedOn=5;c.rescuedBy=1;
    assert(CouncilMemory(j,1).find(U"汴水")!=std::u32string::npos && CouncilMemory(j,0).empty());
    j.history[CoalitionMission].won=false;assert(CouncilMemory(j,0).find(U"悔しさ")!=std::u32string::npos);
    j.history[CoalitionMission].completed=false;assert(CouncilMemory(j,0).empty());
    std::cout<<"Clarity: actual blockers, no wasted aid, no hidden enemy leak, ally routes and historical officer memory passed\n";
}
