#include "JourneyMissionImpact.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<StrategistJourney> Seed(int mission)
{
    auto j=std::make_unique<StrategistJourney>();j->ResetCampaign();j->Meet();j->mission=mission;
    j->grandCampaign=j->grandStrategyCampaign=j->yangrenStrategyCampaign=j->coalitionBattleCampaign=true;
    j->coalitionPlan=CoalitionPlan::Protect;j->luoyangPlan=LuoyangPlan::SouthGate;
    for(int m=0;m<mission;++m) j->history[m].completed=j->history[m].won=j->history[m].campaignFlow=true;
    j->SelectDifficulty(JourneyDifficulty::Story);assert(j->Prepare(1,0));return j;
}
static std::vector<ChainOrder> Neighbour(StrategistJourney& j,int enemy,int tile)
{
    j.world.armies[enemy].tile=j.world.armies[enemy].target=tile;j.world.armies[enemy].troops=50;j.world.armies[enemy].morale=80;
    for(int at:j.world.MapNeighbors(tile)) if(StrategistJourney::OnMap(at) && TacticChain::Free(j.world,at))
    { j.world.armies[0].tile=j.world.armies[0].target=at;break; }
    j.chain.Reset(j.world);j.RefreshIntelligence();
    for(const auto t:TacticChain::Loadout(j.world,0)) if(TacticChain::Definition(t).targetsEnemy && t!=ChainTactic::Lure && j.Preview({{0,enemy,t,-1}}).completed==1) return {{0,enemy,t,-1}};
    assert(false);return {};
}
int main()
{
    auto north=Seed(YellowTurbanMission);const auto northOrders=Neighbour(*north,8,GrandNorthPass);
    const auto a=ReadJourneyMissionImpact(*north,northOrders);assert(a.summary.find(U"救援")!=std::u32string::npos && !a.next.empty());
    assert(north->world.armies[8].troops==50 && !north->chain.spent[0]);
    auto lostLeft=std::make_unique<StrategistJourney>(*north);lostLeft->world.armies[6].troops=0;
    assert(ReadJourneyMissionImpact(*lostLeft,northOrders).summary.find(U"救援")==std::u32string::npos);
    for(auto& c:north->intelligence[0].contacts) if(c.id==8)c.current=false;
    assert(ReadJourneyMissionImpact(*north,northOrders).summary.empty());
    auto river=Seed(CoalitionMission);const auto riverOrders=Neighbour(*river,9,Campaign::At(12,9));
    const auto b=ReadJourneyMissionImpact(*river,riverOrders);assert(b.summary.find(U"包囲")!=std::u32string::npos && b.next.find(U"二隊")!=std::u32string::npos);
    auto forest=Seed(YangrenMission);assert(forest->ChooseYangrenApproach(YangrenApproach::Forest));
    const auto forestOrders=Neighbour(*forest,3,Campaign::At(9,6));
    const auto c=ReadJourneyMissionImpact(*forest,forestOrders);assert(c.summary.find(U"森")!=std::u32string::npos);
    auto gate=Seed(LuoyangMission);const auto gateOrders=Neighbour(*gate,3,gate->goal);
    const auto d=ReadJourneyMissionImpact(*gate,gateOrders);assert(d.summary.find(U"門前")!=std::u32string::npos);
    auto privateWorld=std::make_unique<StrategistJourney>(*river);
    for(auto& seen:privateWorld->intelligence[0].contacts) if(seen.id==10) seen.current=false;
    const auto first=ReadJourneyMissionImpact(*privateWorld,riverOrders);
    privateWorld->world.armies[10].tile=Campaign::At(1,1);privateWorld->world.armies[10].morale=1;
    const auto second=ReadJourneyMissionImpact(*privateWorld,riverOrders);assert(first.summary==second.summary && first.next==second.next);
    std::cout<<"Mission impact: relief, return, forest and gate roles, no hypothetical rewards and hidden-state privacy passed\n";
}
