#include "JourneyCampaignSupport.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneySave.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <memory>
using namespace frontline;
static std::unique_ptr<JourneySaveData> Seed()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;
    j.ResetCampaign();j.Meet();j.mission=CoalitionMission;j.coalitionPlan=CoalitionPlan::Protect;
    j.grandCampaign=j.grandStrategyCampaign=j.coalitionBattleCampaign=j.yangrenStrategyCampaign=true;
    for(int m=0;m<CoalitionMission;++m) j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    j.SelectDifficulty(JourneyDifficulty::Story);s->beforeBattle=j;assert(j.Prepare(1,0));
    for(int c=0;c<50 && j.stage==JourneyStage::Battle;++c)
    { auto p=PlanJourneyAutoBattle(j);if(!p.tactics.empty()) j.Execute(p.tactics);if(j.stage==JourneyStage::Battle) assert(p.movement.Resolve(j)); }
    assert(j.won && j.Continue() && j.stage==JourneyStage::Complete && BianshuiReliefOfficer(j)>=0);
    auto shortage=std::make_unique<StrategistJourney>(j);shortage->world.cities[0].food=shortage->world.cities[0].troops=0;
    assert(shortage->Continue() && shortage->CanPrepare(0));
    assert(j.Continue());s->beforeBattle=j;assert(j.Prepare(1,0) && j.ChooseYangrenApproach(YangrenApproach::Advance));
    return s;
}
int main()
{
    auto s=Seed();auto& j=s->journey;
    assert(HasBianshuiSupport(j) && j.world.armies.size()==11 && j.world.armies[7].troops==4000 && j.battleReview.grand.alliedStarted==15000);
    std::vector<std::uint8_t> bytes;auto loaded=std::make_unique<JourneySaveData>();
    assert(EncodeJourneySave(*s,bytes) && DecodeJourneySave(bytes,*loaded) && HasBianshuiSupport(loaded->journey));
    auto old=std::make_unique<StrategistJourney>(j);old->world.generals[old->world.armies[7].general].name=U"孫堅軍・右翼";
    assert(!HasBianshuiSupport(*old));UpdateBianshuiSupport(*old);assert(!old->world.armies[7].tacticQueued);
    auto clear=std::make_unique<Campaign>(j.world);clear->armies[7].troops=0;
    const int next=JourneyAdvanceStep(*clear,clear->armies[5].tile,YangrenRally,false);
    if(next!=clear->armies[5].tile)
    {
        j.world.armies[7].tile=next;bool occupy=false;
        const int yield=BianshuiSupportTarget(j,j.world,occupy);
        assert(yield!=next && occupy && JourneyAdvanceStep(j.world,next,yield,occupy)!=next);
    }
    j.world.armies[5].tile=j.world.armies[5].target=Campaign::At(3,9);j.world.armies[5].morale=60;
    j.world.armies[7].tile=j.world.armies[7].target=Campaign::At(4,9);j.RefreshIntelligence();
    auto expected=std::make_unique<StrategistJourney>(j);assert(expected->world.ActivateTactic(7,true));
    UpdateBianshuiSupport(j);assert(j.world.armies[7].tacticQueued);
    assert(j.EndTurn() && expected->EndTurn());
    assert(j.world.armies[7].tacticReadyDay==expected->world.armies[7].tacticReadyDay && j.world.armies[7].tacticReadyDay>j.world.day);
    assert(j.world.armies[7].morale==expected->world.armies[7].morale && j.world.armies[5].morale==expected->world.armies[5].morale);
    assert(j.world.armies[7].food==expected->world.armies[7].food);
    auto seen=std::make_unique<Campaign>(j.world);auto chain=j.chain;
    seen->armies[8].tile=Campaign::At(12,4);seen->armies[5].tile=Campaign::At(6,10);
    for(int a=0;a<3;++a) { seen->armies[a].troops=1400;seen->armies[a].tile=Campaign::At(2,3+a*2); }
    seen->armies[0].tile=Campaign::At(11,5);seen->armies[6].tile=Campaign::At(2,11);seen->armies[7].tile=Campaign::At(3,11);
    JourneyEnemyPlan base;base.army=8;base.from=base.next=seen->armies[8].tile;
    std::vector<JourneyEnemyPlan> plans{base};ApplyYangrenCounterResponse(*seen,chain,false,plans);assert(plans[0].next==base.from && plans[0].intent==JourneyEnemyIntent::Reserve);
    plans={base};ApplyYangrenCounterResponse(*seen,chain,true,plans);assert(plans[0].targetArmy==0);
    seen->armies[7].tile=Campaign::At(10,5);plans={base};ApplyYangrenCounterResponse(*seen,chain,true,plans);assert(plans[0].targetArmy==5);
    seen->armies[0].troops=0;plans={base};ApplyYangrenCounterResponse(*seen,chain,true,plans);assert(plans[0].targetArmy==5);
    // An actual resolved hit remains known even when current sight is lost.
    s=Seed();auto& k=s->journey;
    k.world.armies[0].tile=k.world.armies[0].target=Campaign::At(8,7);
    k.world.armies[8].tile=k.world.armies[8].target=Campaign::At(9,7);k.world.armies[8].morale=26;
    k.world.tiles[Campaign::At(8,7)].terrain=k.world.tiles[Campaign::At(9,7)].terrain=Terrain::Plain;k.RefreshIntelligence();
    auto memory=k.intelligence[0];const auto hit=k.Execute({{0,8,ChainTactic::Feint,-1}});
    assert(hit.completed==1 && k.world.armies[8].morale<=25);
    memory.visible.fill(false);for(auto& c:memory.contacts) c.current=false;
    auto prediction=hit;prediction.prediction=true;const int original=memory.Find(8)->observed.morale;
    memory.RecordTacticResult(k.world,prediction);assert(memory.Find(8)->observed.morale==original);
    memory.RecordTacticResult(k.world,hit);
    assert(!memory.Find(8)->current && memory.Find(8)->observed.morale==k.world.armies[8].morale &&
        std::none_of(memory.visible.begin(),memory.visible.end(),[](bool v){return v;}));
    // Low force is a decision in the modern campaign, not an arbitrary defeat.
    auto worn=Seed();for(int a=0;a<3;++a) worn->journey.world.armies[a].troops=550;
    assert(worn->journey.EndTurn() && worn->journey.stage==JourneyStage::Battle);
    for(int a=0;a<3;++a) worn->journey.world.armies[a].troops=0;
    assert(worn->journey.EndTurn() && !worn->journey.won && worn->journey.stage==JourneyStage::Debrief);
    std::cout<<"Campaign support: actual rescue, paid rally, saved identity, yield route, observed isolation, tactic knowledge, shortage support and worn-force decisions passed\n";
}
