#include "JourneyXuzhouRead.hpp"
#include "JourneySave.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneyMissionImpact.hpp"
#include "JourneyBattleChoices.hpp"
#include "JourneyEpisode.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;

// Boundary fixtures for a paid Xu sortie; real opening-to-Xu routes remain in
// JourneyXuzhouTests and the full campaign tests.
static std::unique_ptr<JourneySaveData> Seed()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;
    j.ResetCampaign();j.Meet();j.mission=XuzhouMission;j.grandCampaign=true;
    j.coalitionPlan=CoalitionPlan::Protect;j.luoyangPlan=LuoyangPlan::SouthGate;
    for(int n=0;n<XuzhouMission;++n) j.history[n].completed=j.history[n].won=j.history[n].campaignFlow=true;
    s->beforeBattle=j;assert(j.Prepare(1,0));
    for(auto& a:j.world.armies) if(a.faction!=0)a.troops=0;
    j.battleReview.grand.openedOn=1;j.battleReview.grand.openedBy=0;
    j.world.armies[0].tile=j.world.armies[0].target=j.goal;
    j.world.armies[1].tile=j.world.armies[1].target=Campaign::At(11,5);
    j.world.armies[2].tile=j.world.armies[2].target=Campaign::At(13,9);
    j.world.armies[5].tile=j.world.armies[5].target=Campaign::At(11,7);
    j.RefreshIntelligence();return s;
}
static int MainStep(const StrategistJourney& j)
{for(const auto& p:j.PlanGrandAllies()) if(p.army==5)return p.next;return j.world.armies[5].tile;}
static std::u32string Text(const StrategistJourney& j)
{std::u32string s;for(const auto& l:BuildJourneyEpisode(j).lines)s+=l.text+l.direction;return s;}
int main()
{
    auto s=Seed();auto& j=s->journey;
    const auto r=ReadXuzhouRelief(j);assert(r.reason==XuzhouStop::Ready && r.route.back()==XuzhouArrival && MainStep(j)==XuzhouArrival);
    std::vector<std::uint8_t> before,after;
    assert(EncodeJourneySave(*s,before));ReadXuzhouRelief(j);XuzhouReliefAdvice(j);j.PlanGrandAllies();
    assert(EncodeJourneySave(*s,after) && before==after && before[4]==JourneySaveVersion);
    auto loaded=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(before,*loaded) && ReadXuzhouRelief(loaded->journey).route==r.route);

    // Losing the flag stops the real column, and restoring it resumes through
    // the normal command cycle. Reading alone never moves or wins anything.
    j.world.armies[0].tile=Campaign::At(9,7);j.RefreshIntelligence();
    assert(ReadXuzhouRelief(j).reason==XuzhouStop::Flag && MainStep(j)==j.world.armies[5].tile);
    const int stopped=j.world.armies[5].tile;assert(j.EndTurn() && !j.won && j.world.armies[5].tile==stopped);
    j.world.armies[0].tile=j.goal;j.RefreshIntelligence();assert(j.EndTurn() && j.won && j.world.armies[5].tile==XuzhouArrival);

    s=Seed();auto& guard=s->journey;
    guard.world.armies[8].tile=guard.world.armies[8].target=Campaign::At(10,6);guard.world.armies[8].troops=500;guard.RefreshIntelligence();
    assert(ReadXuzhouRelief(guard).reason==XuzhouStop::FlagThreat && ReadXuzhouRelief(guard).enemy==8 && MainStep(guard)==guard.world.armies[5].tile);
    guard.world.armies[8].morale=24;guard.RefreshIntelligence();assert(ReadXuzhouRelief(guard).reason==XuzhouStop::Ready);

    s=Seed();auto& blocked=s->journey;
    blocked.world.armies[2].tile=blocked.world.armies[2].target=XuzhouArrival;blocked.RefreshIntelligence();
    assert(ReadXuzhouRelief(blocked).reason==XuzhouStop::Ally && ReadXuzhouRelief(blocked).blocker==2);
    const auto autoPlan=PlanJourneyAutoBattle(blocked);
    assert(autoPlan.movement.orders[2].kind==JourneyDirective::March && autoPlan.movement.orders[2].destination!=XuzhouArrival);
    auto wing=Seed();auto& friendly=wing->journey;
    // A narrow public-terrain fixture forces the route through a wing's normal
    // station, with one legal side cell. Without yielding it never arrives.
    for(auto& tile:friendly.world.tiles)tile.terrain=Terrain::Sea;
    for(int tile:{Campaign::At(8,5),Campaign::At(9,5),Campaign::At(10,5),Campaign::At(11,6),Campaign::At(12,6),XuzhouArrival,
        Campaign::At(10,4),friendly.goal,Campaign::At(11,5),Campaign::At(13,9),Campaign::At(9,9)})friendly.world.tiles[tile].terrain=Terrain::Plain;
    friendly.world.armies[5].tile=friendly.world.armies[5].target=Campaign::At(8,5);
    friendly.world.armies[6].tile=friendly.world.armies[6].target=Campaign::At(9,5);
    friendly.world.armies[7].tile=friendly.world.armies[7].target=Campaign::At(9,9);friendly.RefreshIntelligence();
    const auto waiting=ReadXuzhouRelief(friendly);
    assert(waiting.reason==XuzhouStop::Ally && waiting.blocker>=6 && XuzhouReliefAdvice(friendly).find(U"次の合図")!=std::u32string::npos);
    auto engaged=std::make_unique<StrategistJourney>(friendly);
    engaged->world.armies[4].tile=engaged->world.armies[4].target=Campaign::At(10,4);engaged->world.armies[4].troops=500;engaged->RefreshIntelligence();
    assert(ReadXuzhouRelief(*engaged).enemy==4 && XuzhouReliefAdvice(*engaged).find(U"交戦中")!=std::u32string::npos);
    for(int n=0;n<14 && friendly.stage==JourneyStage::Battle;++n)assert(friendly.EndTurn());
    assert(friendly.won && friendly.world.armies[5].tile==XuzhouArrival); // NPCs clear their own lane, without player orders or teleporting.
    blocked.world.armies[2].tile=Campaign::At(13,9);blocked.chain.disordered[5]=true;blocked.RefreshIntelligence();
    assert(ReadXuzhouRelief(blocked).reason==XuzhouStop::Disorder && MainStep(blocked)==blocked.world.armies[5].tile);
    blocked.chain.disordered[5]=false;blocked.world.tiles[XuzhouArrival].terrain=Terrain::River;
    assert(ReadXuzhouRelief(blocked).reason==XuzhouStop::NoPath);

    s=Seed();auto& contact=s->journey;
    int enemy=-1;
    for(int tile:contact.world.MapNeighbors(contact.world.armies[5].tile))
        if(tile!=XuzhouArrival && TacticChain::Free(contact.world,tile) && contact.world.MapDistance(tile,contact.goal)>1) {enemy=tile;break;}
    assert(enemy>=0);contact.world.armies[4].tile=contact.world.armies[4].target=enemy;contact.world.armies[4].troops=500;contact.RefreshIntelligence();
    assert(ReadXuzhouRelief(contact).reason==XuzhouStop::Contact && ReadXuzhouRelief(contact).enemy==4 && MainStep(contact)==contact.world.armies[5].tile);
    for(int tile:contact.world.MapNeighbors(enemy)) if(TacticChain::Free(contact.world,tile) && tile!=contact.goal && tile!=XuzhouArrival)
    {contact.world.armies[2].tile=contact.world.armies[2].target=tile;break;}
    contact.chain.Reset(contact.world);contact.RefreshIntelligence();
    const std::vector<ChainOrder> strike{{2,4,ChainTactic::Breakthrough,-1}};
    assert(contact.Preview(strike).completed==1 && ReadJourneyMissionImpact(contact,strike).summary.find(U"援軍")!=std::u32string::npos);
    // Private positions, troop counts and orders cannot change the public read.
    for(auto& c:contact.intelligence[0].contacts)c.current=false;
    const auto unknown=ReadXuzhouRelief(contact);const auto unknownStep=MainStep(contact);
    contact.world.armies[4].tile=contact.goal;contact.world.armies[4].troops=9999;
    contact.world.armies[4].target=XuzhouArrival;
    assert(ReadXuzhouRelief(contact).reason==unknown.reason && ReadXuzhouRelief(contact).route==unknown.route && MainStep(contact)==unknownStep);

    s=Seed();auto& hq=s->journey;hq.world.armies[10].tile=hq.world.armies[10].target=Campaign::At(13,8);hq.world.armies[10].troops=6000;hq.RefreshIntelligence();
    assert(hq.Preview({{2,10,ChainTactic::Breakthrough,-1}}).completed==1);
    for(const auto& o:PlanJourneyAutoBattle(hq).tactics)assert(o.enemy!=GrandCommander);
    assert(!ReadJourneyBattleChoices(hq,10).empty()); // Manual targeting stays available.

    hq.stage=JourneyStage::Debrief;hq.won=false;hq.world.armies[5].troops=0;
    assert(Text(hq).find(U"田楷殿の旗が途切れた")!=std::u32string::npos && Text(hq).find(U"本陣の方ばかり")==std::u32string::npos);
    hq.battleReview.resolution=JourneyResolution::Unfought;hq.world.armies.clear();
    assert(Text(hq).find(U"出られなかった")!=std::u32string::npos && Text(hq).find(U"旗が途切れた")==std::u32string::npos);
    auto withdrawn=Seed();assert(withdrawn->journey.Withdraw());
    assert(Text(withdrawn->journey).find(U"退く合図は聞いた")!=std::u32string::npos);
    s=Seed();s->journey.stage=JourneyStage::Debrief;s->journey.won=true;
    assert(Text(s->journey).find(U"敵の本陣には、なお曹操の旗がある")==std::u32string::npos && Text(s->journey).find(U"敵の指揮所も崩れた")!=std::u32string::npos);
    std::cout<<"Xu relief: real flag stop/resume, public blockers, immutable save30 reads, hidden-state independence, auto priority, manual tactics and truthful aftermath passed\n";
}
