#include "JourneyBattleMomentum.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
namespace frontline { std::vector<ChainOrder> PlanJourneyAutoTactics(const StrategistJourney&,const std::array<bool,3>&); }
static std::unique_ptr<StrategistJourney> Field()
{
    auto j=std::make_unique<StrategistJourney>();j->ResetCampaign();j->Meet();j->mission=YellowTurbanMission;
    j->grandCampaign=j->grandStrategyCampaign=j->coalitionBattleCampaign=true;
    j->SelectDifficulty(JourneyDifficulty::Story);assert(j->Prepare(1,0));
    for(int y=0;y<StrategistJourney::Rows;++y) for(int x=0;x<StrategistJourney::Columns;++x)
        j->world.tiles[Campaign::At(x,y)].terrain=Terrain::Plain;
    for(auto& a:j->world.armies) a.troops=0;
    for(int a:{0,1,2,3,4,8,9})
    { auto& u=j->world.armies[a];u.troops=2000;u.morale=90;u.stance=battle::Stance::Balanced;u.retreat=false;u.scouting=true; }
    j->world.armies[3].tile=Campaign::At(9,6);j->world.armies[8].tile=Campaign::At(9,3);
    j->world.armies[0].tile=Campaign::At(8,6);j->world.armies[1].tile=Campaign::At(8,3);
    j->world.armies[2].tile=Campaign::At(11,5);
    j->world.armies[4].tile=Campaign::At(11,8);j->world.armies[9].tile=Campaign::At(11,1);
    for(int a:{3,4,8,9}) j->world.armies[a].faction=j->world.armies[3].faction;
    for(auto& a:j->world.armies) a.target=a.tile;
    j->chain.Reset(j->world);j->RefreshIntelligence();return j;
}
int main()
{
    auto j=Field();j->world.armies[3].morale=j->world.armies[8].morale=25;j->RefreshIntelligence();
    assert(j->world.MapDistance(j->world.armies[0].tile,j->world.armies[3].tile)==1);
    assert(j->world.MapDistance(j->world.armies[1].tile,j->world.armies[8].tile)==1);
    std::vector<ChainOrder> orders;
    for(int a=0;a<2;++a)
        for(auto t:TacticChain::Loadout(j->world,a))
        {
            if(!TacticChain::Definition(t).targetsEnemy || t==ChainTactic::Lure) continue;
            auto test=orders;test.push_back({a,a==0 ? 3:8,t,-1});
            if(j->Preview(test).completed==int(test.size())) { orders=std::move(test);break; }
        }
    assert(orders.size()==2);
    const auto before=*j;const auto forecast=ReadBattleMomentumForecast(*j,j->Preview(orders));
    assert((forecast.sources&((1<<3)|(1<<8)))==((1<<3)|(1<<8)));
    assert((forecast.affected&(1<<4)) && (forecast.affected&(1<<9)));
    assert(j->world.armies[4].morale==before.world.armies[4].morale && j->battleReview.momentum.broken==0);
    const auto result=j->Execute(orders);assert(result.completed==2);
    assert(j->battleReview.momentum.affected==forecast.affected);
    int loss=0;for(int a=3;a<GrandBattleArmyCount;++a)
        if(forecast.affected&(1<<a)) { assert(j->chain.pressured[a]);loss+=before.world.armies[a].morale-j->world.armies[a].morale; }
    assert(loss>=forecast.moraleLoss); // Direct tactics may additionally lower a source's morale.

    // A ripple can lower another flag below the break threshold. It must not
    // rewrite that flag's earlier tactic result and create an unpaid cascade.
    auto cascade=Field();cascade->world.armies[3].morale=25;
    cascade->world.armies[8].tile=Campaign::At(9,5);cascade->world.armies[1].tile=Campaign::At(8,5);bool boundary=false;
    for(int morale=26;morale<=90 && !boundary;++morale)
    {
        cascade->world.armies[8].morale=morale;cascade->RefreshIntelligence();
        const auto preview=cascade->Preview(orders);
        if(preview.completed!=2) continue;
        for(const auto& c:preview.events.back().changes)
            if(c.army==8 && c.morale>25 && c.morale<=25+MomentumMoraleLoss) boundary=true;
    }
    assert(boundary);
    const auto noCascade=ReadBattleMomentumForecast(*cascade,cascade->Preview(orders));
    assert(noCascade.sources==(1<<3));assert(noCascade.affected&(1<<8));assert(cascade->Execute(orders).completed==2);
    assert(cascade->world.armies[8].morale<=25);
    assert(cascade->battleReview.momentum.broken==noCascade.sources);

    auto hidden=std::make_unique<StrategistJourney>(before);
    for(auto& c:hidden->intelligence[0].contacts) if(c.id==9) c.current=false;
    const auto privateForecast=ReadBattleMomentumForecast(*hidden,hidden->Preview(orders));
    assert(!(privateForecast.affected&(1<<9)) && !(ReadBattleMomentumNeighbours(*hidden,8)&(1<<9)));
    hidden->world.armies[9].tile=Campaign::At(1,1);hidden->world.armies[9].morale=1;
    assert(ReadBattleMomentumForecast(*hidden,hidden->Preview(orders)).affected==privateForecast.affected);
    hidden->battleReview.momentum.broken=(1<<3)|(1<<8);
    assert(ReadBattleMomentumForecast(*hidden,hidden->Preview(orders)).sources==0);
    hidden->battleReview.momentum.tracked=false;
    assert(ReadBattleMomentumNeighbours(*hidden,3)==0);

    // Equal targets, but one flag has an observable nearby enemy. The auto
    // commander should prefer its ripple, then stop valuing it once spent.
    auto ai=Field();ai->world.armies[1].troops=0;ai->chain.spent[1]=ai->chain.spent[2]=true;
    ai->world.armies[3].tile=Campaign::At(9,6);ai->world.armies[8].tile=Campaign::At(8,5);
    ai->world.armies[3].troops=ai->world.armies[8].troops=30;
    ai->world.armies[8].general=ai->world.armies[3].general;
    ai->world.armies[4].tile=Campaign::At(7,2);ai->world.armies[9].troops=0;ai->RefreshIntelligence();
    assert(ai->intelligence[0].Find(4) && ai->intelligence[0].Find(4)->current);
    assert(ai->world.MapDistance(ai->world.armies[4].tile,ai->world.armies[8].tile)<=3);
    assert(ai->world.MapDistance(ai->world.armies[4].tile,ai->world.armies[3].tile)>3);
    const auto best=PlanJourneyAutoTactics(*ai,{});assert(best.size()==1 && best[0].enemy==8);
    auto privateAi=std::make_unique<StrategistJourney>(*ai);privateAi->world.armies[4].tile=Campaign::At(14,12);
    const auto same=PlanJourneyAutoTactics(*privateAi,{});assert(same.size()==1 && same[0].enemy==best[0].enemy && same[0].tactic==best[0].tactic);
    ai->battleReview.momentum.broken|=1<<8;
    const auto used=PlanJourneyAutoTactics(*ai,{});assert(used.size()==1 && used[0].enemy==3);
    std::cout<<"Momentum decisions: real two-flag combo, full ripple union, hidden privacy, spent flags and auto preference passed\n";
}
