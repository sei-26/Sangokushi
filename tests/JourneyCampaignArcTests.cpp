#include "JourneyAutoBattle.hpp"
#include "JourneyPreludeOpening.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <iostream>
#include <memory>
using namespace frontline;
static void RoundTrip(JourneySaveData& s)
{
    const int budget=s.journey.TurnBudget();std::vector<std::uint8_t> bytes;auto restored=std::make_unique<JourneySaveData>();
    assert(EncodeJourneySave(s,bytes) && DecodeJourneySave(bytes,*restored));s=*restored;assert(s.journey.TurnBudget()==budget);
}
static bool Battle(JourneySaveData& s)
{
    auto& j=s.journey;s.beforeBattle=j;
    const int choice=j.CanPrepare(1) ? 1:0;
    if(!j.Prepare(choice,0))
    { std::cerr<<"blocked mission="<<j.mission<<" food="<<j.world.cities[0].food<<" troops="<<j.world.cities[0].troops<<"\n";return false; }
    RoundTrip(s);
    for(int c=0;c<60 && j.stage==JourneyStage::Battle;++c)
    {
        auto plan=PlanJourneyAutoBattle(j);
        if(!plan.tactics.empty()) j.Execute(plan.tactics);
        if(j.stage==JourneyStage::Battle) assert(plan.movement.Resolve(j));
    }
    std::cerr<<" mission="<<j.mission<<" won="<<j.won<<" turns="<<j.turn<<" survivors="<<j.survivors<<" camp="<<j.world.cities[0].food<<"\n";
    if(!j.won) for(int a=0;a<int(j.world.armies.size());++a)
        std::cerr<<a<<" at="<<j.world.armies[a].tile<<" troops="<<j.world.armies[a].troops<<" morale="<<j.world.armies[a].morale<<"\n";
    return j.won;
}
int main()
{
    int failures=0,fastEntries=0,entryCommands=0;
    for(auto d:{JourneyDifficulty::Story,JourneyDifficulty::Standard})
    for(auto gz:{GrandApproach::RelieveLeft,GrandApproach::CentralAssault})
    for(auto bi:{CoalitionPlan::Protect,CoalitionPlan::Advance})
    for(auto ya:{YangrenApproach::Forest,YangrenApproach::Advance})
    {
        auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;
        j.ResetCampaign();j.Meet();j.shortPrelude=j.grandCampaign=j.grandStrategyCampaign=j.coalitionBattleCampaign=j.yangrenStrategyCampaign=true;
        assert(j.SelectDifficulty(d));
        std::cerr<<"route difficulty="<<int(d)<<" GZ="<<int(gz)<<" BI="<<int(bi)<<" YA="<<int(ya)<<"\n";
        if(!Battle(*s)) { ++failures;continue; }
        assert(j.Continue() && j.mission==YellowTurbanMission);
        // The approach is chosen after paid deployment, before the first command.
        s->beforeBattle=j;assert(j.Prepare(j.CanPrepare(1) ? 1:0,0));assert(j.ChooseGrandApproach(gz));
        RoundTrip(*s);
        for(int c=0;c<60 && j.stage==JourneyStage::Battle;++c)
        { auto p=PlanJourneyAutoBattle(j);if(!p.tactics.empty()) j.Execute(p.tactics);if(j.stage==JourneyStage::Battle) assert(p.movement.Resolve(j)); }
        if(!j.won) { std::cerr<<"GZ failed\n";++failures;continue; }
        assert(j.Continue() && j.ChooseCoalitionPlan(bi));
        if(!Battle(*s)) { ++failures;continue; }
        assert(j.Continue() && j.Continue() && j.mission==YangrenMission);
        s->beforeBattle=j;
        if(!j.Prepare(j.CanPrepare(1) ? 1:0,0)) { std::cerr<<"Yangren resources blocked\n";++failures;continue; }
        assert(j.ChooseYangrenApproach(ya));
        RoundTrip(*s);bool savedCounter=false;
        for(int c=0;c<60 && j.stage==JourneyStage::Battle;++c)
        {
            auto p=PlanJourneyAutoBattle(j);
            if(j.turn>=20 && ya==YangrenApproach::Advance && d==JourneyDifficulty::Story)
            {
                const auto* c=j.intelligence[0].Find(8);
                std::cerr<<" counter diagnostic t="<<j.turn<<" seen="<<(c && c->current)<<" tactics="<<p.tactics.size()<<" a2="<<int(p.movement.orders[2].kind)<<":"<<p.movement.orders[2].target<<" spent="<<j.chain.spent[2]<<" disorder="<<j.chain.disordered[2]<<"\n";
            }
            if(!p.tactics.empty()) j.Execute(p.tactics);if(j.stage==JourneyStage::Battle) assert(p.movement.Resolve(j));
            if(j.battleReview.grand.yangren.counterOn && !savedCounter) { RoundTrip(*s);savedCounter=true; }
        }
        std::cerr<<" Yangren won="<<j.won<<" turns="<<j.turn<<" main="<<j.world.armies[5].troops<<"\n";
        if(!j.won)
        {
            ++failures;const auto& g=j.battleReview.grand;
            std::cerr<<"flags goal="<<j.goal<<" opened="<<g.openedOn<<" rallied="<<g.ralliedOn<<" counter="<<g.yangren.counterOn<<" repel="<<g.yangren.repelledOn<<" mainDist="<<j.world.MapDistance(j.world.armies[5].tile,YangrenRally)<<"\n";
            for(int a=0;a<int(j.world.armies.size());++a) std::cerr<<a<<" tile="<<j.world.armies[a].tile<<" troops="<<j.world.armies[a].troops<<" morale="<<j.world.armies[a].morale<<"\n";
        }
        else
        {
            assert(j.Continue() && j.ChooseLuoyangPlan(LuoyangPlan::SouthGate));
            if(!Battle(*s)) { std::cerr<<"Luoyang failed\n";++failures; }
            else { if(j.battleReview.campaign.fastEntryOn) ++fastEntries;entryCommands+=j.turn-1; }
        }
    }
    assert(failures==0 && fastEntries>0);std::cout<<"Campaign arc: 16 real routes, fast entries="<<fastEntries<<", mean Luoyang commands="<<entryCommands/16.0<<"\n";
}
