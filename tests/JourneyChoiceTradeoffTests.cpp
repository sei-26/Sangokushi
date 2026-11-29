#include "JourneyBattleChoices.hpp"
#include "JourneyChoiceTradeoff.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <iostream>
#include <memory>
using namespace frontline;
static std::unique_ptr<StrategistJourney> Battlefield()
{
    auto j=std::make_unique<StrategistJourney>();j->ResetCampaign();j->Meet();j->mission=YellowTurbanMission;
    j->grandCampaign=j->grandStrategyCampaign=j->coalitionBattleCampaign=true;
    j->SelectDifficulty(JourneyDifficulty::Story);assert(j->Prepare(1,0));
    for(int y=0;y<StrategistJourney::Rows;++y) for(int x=0;x<StrategistJourney::Columns;++x)
        j->world.tiles[Campaign::At(x,y)].terrain=Terrain::Plain;
    const int positions[]={Campaign::At(8,6),Campaign::At(9,5),Campaign::At(9,7),Campaign::At(9,6),Campaign::At(10,6)};
    for(int a=0;a<5;++a)
    { auto& u=j->world.armies[a];u.tile=u.target=positions[a];u.morale=90;u.stance=battle::Stance::Balanced;u.scouting=true; }
    j->world.armies[3].troops=9000;j->world.armies[3].morale=41;j->world.armies[2].troops=2100;
    j->world.tiles[positions[1]].terrain=Terrain::Forest;
    j->world.armies[8].tile=Campaign::At(10,5);j->world.armies[9].tile=Campaign::At(10,7);
    for(int a:{4,8,9}) j->world.armies[a].faction=j->world.armies[3].faction;
    j->chain.Reset(j->world);j->RefreshIntelligence();j->chain.concealed[1]=true;
    return j;
}
int main()
{
    auto j=Battlefield();const auto original=std::make_unique<StrategistJourney>(*j);
    const auto choices=ReadJourneyBattleChoices(*j,3);assert(!choices.empty());
    const auto& solo=choices[0];
    assert(solo.orders.size()==1 && solo.orders[0].army==1 && solo.orders[0].tactic==ChainTactic::Ambush && solo.brokenFlags && solo.shakenEnemies);
    const auto charge=j->Preview({{2,3,ChainTactic::Breakthrough,-1}});
    assert(charge.completed==1 && charge.events[0].damage>solo.damage); // Lower direct damage, useful observable ripple.
    assert(j->world.armies[3].morale==original->world.armies[3].morale && j->chain.spent==original->chain.spent);

    for(const auto& plan:choices)
    {
        const auto read=ReadJourneyChoiceTradeoff(*j,plan.orders);assert(read.valid);
        auto actual=std::make_unique<StrategistJourney>(*j);assert(actual->Execute(plan.orders).completed==int(plan.orders.size()));
        int cost=0;
        for(int a=0;a<3;++a)
        {
            assert(read.moraleAfter[a]==actual->world.armies[a].morale);
            cost+=read.moraleCost[a];
            if(read.participants&(1<<a)) assert(actual->chain.spent[a]);
        }
        assert(cost==plan.moraleCost);
        const auto forecast=ForecastJourneyChoice(*j,plan.orders);assert(forecast && forecast->intelligence[0].visible==j->intelligence[0].visible);
        for(int a=3;a<int(j->world.armies.size());++a)
        {
            const auto* seen=j->intelligence[0].Find(a);
            if(seen && seen->current) assert(forecast->world.armies[a].morale==actual->world.armies[a].morale);
        }
    }
    const std::vector<ChainOrder> rally{{0,-1,ChainTactic::Oath,-1}};
    const auto rallyRead=ReadJourneyChoiceTradeoff(*j,rally);auto rallied=std::make_unique<StrategistJourney>(*j);
    assert(rallyRead.valid && rallied->Execute(rally).completed==1);
    assert(rallyRead.moraleCost[0]==25 && rallyRead.moraleAfter[0]==rallied->world.armies[0].morale);
    assert(j->world.armies[0].morale-rallyRead.moraleAfter[0]!=rallyRead.moraleCost[0]); // Recovery is not a discount.
    auto weak=std::make_unique<StrategistJourney>(*j);weak->chain.spent[2]=true;
    const auto spent=ReadJourneyChoiceTradeoff(*weak,solo.orders);assert(!(spent.readyReserves&(1<<2)) && spent.reserveReason[2]==U"行動済み");
    weak->chain.spent[2]=false;weak->world.armies[2].morale=10;
    const auto low=ReadJourneyChoiceTradeoff(*weak,solo.orders);assert(!(low.readyReserves&(1<<2)) && low.reserveReason[2]==U"士気15未満");
    weak->world.armies[2].morale=90;weak->world.armies[2].troops=100;
    const auto small=ReadJourneyChoiceTradeoff(*weak,solo.orders);assert(!(small.readyReserves&(1<<2)) && small.reserveReason[2]==U"兵150未満");
    weak->world.armies[2].troops=2100;weak->chain.disordered[2]=true;
    const auto disorder=ReadJourneyChoiceTradeoff(*weak,solo.orders);
    assert(disorder.readyReserves&(1<<2)); // Current rules allow a real tactic despite this status.

    auto privateWorld=std::make_unique<StrategistJourney>(*j);
    for(auto& c:privateWorld->intelligence[0].contacts) if(c.id==9) c.current=false;
    const auto before=ReadJourneyChoiceTradeoff(*privateWorld,solo.orders);
    privateWorld->world.armies[9].tile=Campaign::At(1,1);privateWorld->world.armies[9].morale=1;privateWorld->world.armies[9].troops=9999;
    const auto after=ReadJourneyChoiceTradeoff(*privateWorld,solo.orders);
    assert(before.readyReserves==after.readyReserves && before.moraleAfter==after.moraleAfter && before.reserveReason==after.reserveReason);
    assert(!ReadJourneyChoiceTradeoff(*j,{{0,99,ChainTactic::Feint,-1}}).valid);

    auto setup=Battlefield();setup->chain.spent[0]=true;setup->chain.concealed[1]=false;
    setup->world.armies[3].morale=70;setup->world.armies[2].troops=3000;
    setup->world.armies[4].tile=Campaign::At(13,11);setup->RefreshIntelligence();
    const auto different=ReadJourneyBattleChoices(*setup,3);assert(different.size()==2);
    assert(different[1].orders.size()==2 && different[1].orders[0].army!=different[0].orders[0].army);
    auto paid=std::make_unique<StrategistJourney>(*setup);assert(paid->Execute(different[1].orders).completed==2);
    assert(paid->chain.spent[1] && paid->chain.spent[2]);
    std::cout<<"Choice tradeoffs: observed ripple priority, alternative first moves, actual costs and reserves, status accuracy and private-state invariance passed\n";
}
