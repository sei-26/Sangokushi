#include "JourneyLuoyangGate.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<JourneySaveData> Seed(bool modern=true)
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;j.ResetCampaign();j.Meet();
    j.mission=LuoyangMission;j.coalitionPlan=CoalitionPlan::Protect;j.luoyangPlan=LuoyangPlan::SouthGate;
    j.grandCampaign=modern;j.grandStrategyCampaign=j.yangrenStrategyCampaign=j.coalitionBattleCampaign=modern;
    for(int m=0;m<LuoyangMission;++m) j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    assert(j.SelectDifficulty(JourneyDifficulty::Story));s->beforeBattle=j;assert(j.Prepare(1,0));return s;
}
static void Save(JourneySaveData& s)
{
    std::vector<std::uint8_t> b;auto copy=std::make_unique<JourneySaveData>();
    assert(EncodeJourneySave(s,b) && DecodeJourneySave(b,*copy));s=*copy;
}
int main()
{
    auto s=Seed();auto& j=s->journey;assert(HasLuoyangColumn(j) && j.world.armies.size()==6);Save(*s);
    // A captured gate is an opening, not an instant victory.
    auto open=Seed();auto& o=open->journey;
    o.world.armies[0].tile=o.world.armies[0].target=o.goal;
    for(int a:{3,4}) o.world.armies[a].troops=0;
    o.RefreshIntelligence();assert(CheckLuoyangColumn(o)==0 && o.world.tiles[o.goal].owner==0 && o.stage==JourneyStage::Battle);
    const int from=o.world.armies[5].tile;AdvanceLuoyangColumn(o);assert(o.world.armies[5].tile!=from);Save(*open);
    o.world.armies[0].tile=Campaign::At(7,8);o.RefreshIntelligence();const int stop=o.world.armies[5].tile;
    AdvanceLuoyangColumn(o);assert(o.world.armies[5].tile==stop); // Removing the flag stops entry.
    o.world.armies[5].troops=0;assert(o.EndTurn() && o.stage==JourneyStage::Debrief && !o.won);
    for(int c=0;c<40 && j.stage==JourneyStage::Battle;++c)
    {
        auto p=PlanJourneyAutoBattle(j);if(!p.tactics.empty()) j.Execute(p.tactics);
        if(j.stage==JourneyStage::Battle) assert(p.movement.Resolve(j));
        Save(*s);
    }
    if(!j.won) std::cerr<<"gate blocked turn="<<j.turn<<" column="<<j.world.armies[5].tile<<" goal="<<j.goal<<" owner="<<j.world.tiles[j.goal].owner<<"\n";
    assert(j.won && j.world.armies[5].tile==LuoyangEntry);
    // Five-company legacy deployments retain their original instant capture.
    auto old=Seed(false);assert(!HasLuoyangColumn(old->journey) && old->journey.world.armies.size()==5);Save(*old);
    auto prior=Seed();prior->journey.world.armies.pop_back();prior->journey.world.generals.pop_back();
    prior->journey.battleReview.campaign={};
    prior->journey.chain.Reset(prior->journey.world);
    for(auto& sight:prior->journey.intelligence) sight.Reset(prior->journey.world);
    prior->journey.RefreshIntelligence();Save(*prior);
    assert(prior->journey.grandCampaign && !HasLuoyangColumn(prior->journey) && prior->journey.world.armies.size()==5);
    std::cout<<"Luoyang: paid deployment, real gate opening, held passage, moving main force, failure, actual auto victory, round trips and old deployment passed\n";
}
