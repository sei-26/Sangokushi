#include "JourneyBattleMomentum.hpp"
#include "JourneyArchive.hpp"
#include "JourneyCampaignOverview.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<JourneySaveData> Seed()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;j.ResetCampaign();j.Meet();j.mission=YellowTurbanMission;
    j.grandCampaign=j.grandStrategyCampaign=j.coalitionBattleCampaign=true;
    for(int m=0;m<YellowTurbanMission;++m) j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    j.SelectDifficulty(JourneyDifficulty::Story);s->beforeBattle=j;assert(j.Prepare(1,0));
    j.world.armies[0].tile=j.world.armies[0].target=Campaign::At(8,6);
    j.world.armies[3].tile=j.world.armies[3].target=Campaign::At(9,6);j.world.armies[3].morale=25;
    j.world.armies[4].tile=j.world.armies[4].target=Campaign::At(10,6);j.world.armies[4].morale=50;
    j.RefreshIntelligence();return s;
}
int main()
{
    auto s=Seed();auto& j=s->journey;std::vector<ChainOrder> orders;
    for(auto t:TacticChain::Loadout(j.world,0)) if(TacticChain::Definition(t).targetsEnemy && j.Preview({{0,3,t,-1}}).completed==1) {orders={{0,3,t,-1}};break;}
    assert(!orders.empty() && j.battleReview.momentum.tracked);
    const auto overview=ReadCampaignOverview(j);assert(overview.size()==12 && overview[1].current && !overview[4].completed && overview[4].memory.empty() && !overview[5].completed && overview[5].memory.empty());
    auto ledger=std::make_unique<StrategistJourney>(j);auto& north=ledger->history[YellowTurbanMission];
    north.completed=true;north.won=false;north.review.grand.relievedOn=1;north.review.grand.leftReturned=500;
    assert(ReadCampaignOverview(*ledger)[1].memory.find(U"北で救った")==std::u32string::npos);
    north.won=true;assert(ReadCampaignOverview(*ledger)[1].memory.find(U"北で救った")!=std::u32string::npos);
    auto& ford=ledger->history[CoalitionMission];ford.completed=true;ford.won=false;ford.review.grand.coalition.rescuedOn=1;ford.review.grand.coalition.reliefReturned=500;
    assert(ReadCampaignOverview(*ledger)[2].memory.find(U"同行")==std::u32string::npos);
    std::vector<std::uint8_t> before,after;assert(EncodeJourneySave(*s,before));
    const int expected=PreviewBattleMomentum(j,orders);assert(expected&(1<<4));
    assert(EncodeJourneySave(*s,after) && before==after);
    for(auto& c:j.intelligence[0].contacts) if(c.id==4) c.current=false;
    assert(!(PreviewBattleMomentum(j,orders)&(1<<4)));
    j.RefreshIntelligence();const int friendly=j.world.armies[0].morale,enemy=j.world.armies[4].morale;
    const auto result=j.Execute(orders);assert(result.completed==1 && j.chain.spent[0]);
    assert(j.battleReview.momentum.source==3 && j.battleReview.momentum.actor==0 && j.world.armies[4].morale==enemy-MomentumMoraleLoss && j.chain.pressured[4]);
    assert(j.world.armies[0].morale==friendly-TacticChain::Definition(orders[0].tactic).moraleCost);
    RecordBattleMomentum(j,j.lastChain);assert(j.world.armies[4].morale==enemy-MomentumMoraleLoss);
    auto loaded=std::make_unique<JourneySaveData>();assert(EncodeJourneySave(*s,after) && DecodeJourneySave(after,*loaded));
    const auto readBefore=after;ReadCampaignOverview(loaded->journey);assert(EncodeJourneySave(*loaded,after) && readBefore==after);
    RecordBattleMomentum(loaded->journey,loaded->journey.lastChain);assert(loaded->journey.world.armies[4].morale==enemy-MomentumMoraleLoss);
    JourneyArchive old{false,before};before.clear();old.version=27;unsigned magic=0x53594e47,version=27,checksum=0;
    old(magic,version,checksum);old(*s);checksum=2166136261u;for(std::size_t i=12;i<before.size();++i) checksum=(checksum^before[i])*16777619u;
    for(int i=0;i<4;++i) before[8+i]=std::uint8_t(checksum>>(i*8));
    assert(DecodeJourneySave(before,*loaded) && !loaded->journey.battleReview.momentum.tracked);
    auto bad=std::make_unique<JourneySaveData>(*s);bad->journey.battleReview.momentum.broken|=1<<2;
    assert(!EncodeJourneySave(*bad,after));
    std::cout<<"Momentum: actual paid tactic, nearby morale, no friendly loss, no replay farming, immutable observed forecasts, save28 and real v27 migration passed\n";
}
