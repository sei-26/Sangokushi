#include "JourneyNpcTactics.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<StrategistJourney> Field(int id,int faction,Tactic skill)
{
    auto j=std::make_unique<StrategistJourney>();j->ResetCampaign();j->Meet();j->mission=2;assert(j->Prepare(1,0));
    while(j->world.generals.size()<12)j->world.generals.push_back(General{});
    while(j->world.armies.size()<12)j->world.armies.push_back(Army{});
    for(auto& a:j->world.armies)a.troops=0;
    for(int y=1;y<13;++y)for(int x=1;x<15;++x){auto& t=j->world.tiles[Campaign::At(x,y)];t.terrain=Terrain::Plain;t.owner=faction;}
    auto& a=j->world.armies[id];a=Army{};a.general=id;a.faction=faction;a.tile=Campaign::At(5,5);a.target=Campaign::At(6,5);a.troops=2000;a.food=6000;
    j->world.generals[id].name=U"検証の武将";j->world.generals[id].faction=faction;j->world.generals[id].tactic=skill;
    const int other=faction==1 ? 0:11;
    auto& b=j->world.armies[other];b=Army{};b.faction=1-faction;b.general=other;b.tile=b.target=Campaign::At(6,5);b.troops=9000;b.arm=Arm::Transport;
    j->world.cities[0].tile=Campaign::At(3,5);j->world.cities[0].owner=faction;j->world.cities[0].food=5000;j->world.cities[0].troops=5000;
    j->world.cities[1].tile=Campaign::At(6,5);j->world.cities[1].owner=1-faction;j->world.cities[1].troops=5000;
    j->chain.Reset(j->world);j->RefreshIntelligence();return j;
}
static bool Planned(const StrategistJourney& j,int id)
{const auto p=PlanJourneyNpcTactics(j);return std::find(p.begin(),p.end(),id)!=p.end();}
static bool Fired(const StrategistJourney& j,int id,Tactic skill)
{for(const auto& e:j.world.tacticEvents)if(e.general==id && e.tactic==skill)return true;return false;}
int main()
{
    // No NPC slot or side is excluded; actual engine effects and cooldown follow.
    for(int faction:{0,1})for(int id=3;id<=10;++id)
    {
        auto j=Field(id,faction,Tactic::Charge);const auto day=j->world.day;const auto revision=j->world.revision;
        assert(Planned(*j,id) && Planned(*j,id) && j->world.day==day && j->world.revision==revision && !j->world.armies[id].tacticQueued);
        const auto aims=QueueJourneyNpcTactics(*j);assert(j->world.armies[id].tacticQueued && j->chain.spent[id]);
        j->world.AdvanceBattleDay();RestoreJourneyNpcTacticAims(*j,aims);
        assert(Fired(*j,id,Tactic::Charge) && j->world.armies[id].tacticLeft==5 && !Planned(*j,id));
        for(int a=0;a<3;++a)if(TacticChain::Living(j->world,a) && j->world.armies[a].arm!=Arm::Transport)assert(!TacticChain::Loadout(j->world,a).empty());
    }
    for(auto skill:{Tactic::Rally,Tactic::Charge,Tactic::Fortify,Tactic::Volley,Tactic::Fire,Tactic::Supply,Tactic::MountedCharge,Tactic::Ambush,Tactic::SiegeStrike})
    {
        auto j=Field(8,1,skill);auto& a=j->world.armies[8];
        if(skill==Tactic::Rally)a.morale=50;
        if(skill==Tactic::Supply){a.food=100;a.morale=40;}
        if(skill==Tactic::Volley)a.arm=Arm::Bow;
        if(skill==Tactic::MountedCharge)a.arm=Arm::Cavalry;
        if(skill==Tactic::Ambush)j->world.tiles[a.tile].terrain=Terrain::Forest;
        if(skill==Tactic::SiegeStrike){a.arm=Arm::Siege;j->world.armies[0].troops=0;}
        j->RefreshIntelligence();assert(Planned(*j,8));const auto aims=QueueJourneyNpcTactics(*j);
        j->world.AdvanceBattleDay();RestoreJourneyNpcTacticAims(*j,aims);assert(Fired(*j,8,skill));
        assert(a.tacticReadyDay==j->world.day+30 && a.morale>=0 && !a.tacticQueued);
    }
    auto j=Field(9,1,Tactic::Charge);
    j->chain.disordered[9]=true;assert(!Planned(*j,9));j->chain.disordered[9]=false;
    j->chain.spent[9]=true;assert(!Planned(*j,9));j->chain.spent[9]=false;
    j->world.armies[9].morale=29;assert(!Planned(*j,9));j->world.armies[9].morale=100;
    j->world.armies[9].arm=Arm::Transport;assert(!Planned(*j,9));j->world.armies[9].arm=Arm::Spear;
    j->world.armies[9].tacticReadyDay=j->world.day+1;assert(!Planned(*j,9));j->world.armies[9].tacticReadyDay=0;
    j->world.armies[9].troops=0;assert(!Planned(*j,9));
    // An unobserved actual target cannot enable a spell or alter the chosen fire aim.
    auto fire=Field(7,1,Tactic::Fire);fire->world.armies[0].tile=Campaign::At(7,5);fire->RefreshIntelligence();
    auto& hidden=fire->world.armies[1];hidden=fire->world.armies[0];hidden.general=1;hidden.tile=Campaign::At(5,6); // Deliberately do not refresh contacts.
    assert(Planned(*fire,7));const int objective=fire->world.armies[7].target;
    const auto aims=QueueJourneyNpcTactics(*fire);assert(fire->world.armies[7].target==Campaign::At(7,5));
    fire->world.AdvanceBattleDay();RestoreJourneyNpcTacticAims(*fire,aims);
    assert(Fired(*fire,7,Tactic::Fire) && fire->world.tacticEvents[0].target==Campaign::At(7,5) && fire->world.armies[7].target==objective);
    auto unseen=Field(10,1,Tactic::Fire);unseen->intelligence[1].contacts.clear();assert(!Planned(*unseen,10));
    // A real command cycle, not just direct planning, fires a previously unsupported enemy slot.
    auto live=Field(4,1,Tactic::Fortify);assert(live->EndTurn() && Fired(*live,4,Tactic::Fortify));
    std::cout<<"NPC tactics PASS: both sides and every NPC slot, nine native skills, actual effects/cost/cooldown, action and confusion gates, hidden aim, objective preservation and real command cycle\n";
}
