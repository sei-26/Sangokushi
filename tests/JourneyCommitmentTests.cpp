#include "JourneyCommitment.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<JourneySaveData> Seed()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;
    j.ResetCampaign();j.Meet();j.mission=XuzhouMission;j.grandCampaign=true;
    j.coalitionPlan=CoalitionPlan::Protect;j.luoyangPlan=LuoyangPlan::SouthGate;
    for(int m=0;m<XuzhouMission;++m)j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    s->beforeBattle=j;assert(j.Prepare(1,0));
    for(auto& u:j.world.armies)if(u.faction!=0)u.troops=0;
    j.world.armies[0].tile=j.world.armies[0].target=j.goal;
    j.world.armies[1].tile=j.world.armies[1].target=Campaign::At(6,5);j.chain.concealed[1]=true;
    j.world.armies[2].tile=j.world.armies[2].target=Campaign::At(5,9);
    j.RefreshIntelligence();return s;
}
int main()
{
    auto s=Seed();auto& j=s->journey;const int focus=Campaign::At(8,5);
    const auto flag=ReadJourneyCommitment(j,0,focus),ambush=ReadJourneyCommitment(j,1,focus),free=ReadJourneyCommitment(j,2,focus);
    assert(flag.protectPosition && ambush.protectPosition && !free.protectPosition && flag.priority>ambush.priority && ambush.priority>free.priority);
    assert(flag.departure.find(U"主力")!=std::u32string::npos && ambush.departure.find(U"潜伏")!=std::u32string::npos);
    assert(free.distance==j.world.MapDistance(j.world.armies[2].tile,focus));
    const int morale=j.world.armies[0].morale;j.world.armies[0].morale=24;
    assert(ReadJourneyCommitment(j,0).role==U"旗の立直し" && ReadJourneyCommitment(j,0).protectPosition);j.world.armies[0].morale=morale;
    std::vector<std::uint8_t> before,after;assert(EncodeJourneySave(*s,before));
    for(int n=0;n<15;++n)for(int a=0;a<3;++a)ReadJourneyCommitment(j,a,focus);
    assert(EncodeJourneySave(*s,after) && before==after);
    auto restored=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(before,*restored) && before[4]==JourneySaveVersion && ReadJourneyCommitment(restored->journey,1,focus).snapshot==ambush.snapshot);
    j.chain.spent[2]=true;assert(ReadJourneyCommitment(j,2,focus).snapshot!=free.snapshot && ReadJourneyCommitment(j,2).readiness.find(U"戦法済")!=std::u32string::npos);
    j.chain.spent[2]=false;--j.world.armies[2].morale;
    assert(ReadJourneyCommitment(j,2).snapshot!=free.snapshot);++j.world.armies[2].morale;
    j.world.armies[9].tile=Campaign::At(5,8);j.world.armies[9].troops=1600;
    // Private positions are changed without refreshing observation.
    assert(ReadJourneyCommitment(j,2,focus).detail==free.detail && ReadJourneyCommitment(j,2,focus).snapshot==free.snapshot);
    j.world.armies[0].tile=j.world.armies[0].target=Campaign::At(9,6);
    j.world.armies[5].tile=j.world.armies[5].target=Campaign::At(9,7);j.world.armies[5].morale=50;j.chain.disordered[5]=true;j.RefreshIntelligence();
    assert(ReadJourneyCommitment(j,0).role==U"本隊支援");
    j.chain.signatureUsed[0]=true;assert(ReadJourneyCommitment(j,0).role!=U"本隊支援");
    auto defense=std::make_unique<StrategistJourney>();defense->Reset();defense->Meet();defense->mission=2;
    assert(defense->Prepare(1,0) && defense->Definition().kind==JourneyObjective::HoldPositions);
    defense->assignments[2]={};defense->world.armies[2].tile=defense->Definition().secondGoal;
    const auto southern=ReadJourneyCommitment(*defense,2);
    assert(southern.protectPosition && southern.role==U"南旗の守り");
    defense->world.armies[2].troops=0;assert(!ReadJourneyCommitment(*defense,2).living);
    std::cout<<"Commitment PASS: north/south flags, actual concealment, support availability, current budgets, stale snapshots, privacy and immutable save31\n";
}
