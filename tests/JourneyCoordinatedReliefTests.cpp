#include "../NewGame/JourneyArchive.hpp"
#include "../NewGame/JourneyCoordinatedRelief.hpp"
#include "../NewGame/JourneyMarchBlocker.hpp"
#include <cassert>
#include <iostream>
#include <memory>
using namespace frontline;
using Outcome=JourneyReliefOutcome;
static std::vector<std::uint8_t> Bytes(const JourneySaveData& s)
{std::vector<std::uint8_t> b;assert(EncodeJourneySave(s,b));return b;}
static std::unique_ptr<JourneySaveData> Staged()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;j.ResetCampaign();j.Meet();j.mission=2;
    s->beforeBattle=j;assert(j.Prepare(0,1));assert(j.Move(1,Campaign::At(7,6)));assert(j.Move(0,Campaign::At(8,8)));assert(j.EndTurn());
    j.world.armies[3].tile=j.world.armies[3].target=Campaign::At(13,12);
    j.world.armies[4].tile=j.world.armies[4].target=Campaign::At(13,2);j.RefreshIntelligence();s->realtimeMode=true;return s;
}
static std::vector<std::uint8_t> Old31(const JourneySaveData& s)
{
    auto copy=std::make_unique<JourneySaveData>(s);std::vector<std::uint8_t> b;JourneyArchive w{false,b};w.version=31;
    unsigned magic=0x53594e47,version=31,checksum=0;w(magic,version,checksum);w(*copy);
    checksum=2166136261u;for(std::size_t i=12;i<b.size();++i){checksum^=b[i];checksum*=16777619u;}
    for(int i=0;i<4;++i)b[8+i]=static_cast<std::uint8_t>(checksum>>(8*i));return b;
}
int main()
{
    const int source=Campaign::At(8,9),to=Campaign::At(9,9),incoming=Campaign::At(8,8);
    auto s=Staged();auto& j=s->journey;const auto trust=j.officerTrust;const int turn=j.turn;
    assert(QueueCoordinatedRelief(j,s->realtime,2,0,to));
    const auto planned=Bytes(*s);const auto route=s->realtime.MarchPlan(j,0);
    assert(route.complete && route.route.size()==2 && route.route.back()==source && ReadJourneyMarchBlocker(j,s->realtime,0).army==-1 && Bytes(*s)==planned);
    assert(j.world.armies[2].tile==source && j.world.armies[0].tile==incoming && j.turn==turn && j.officerTrust==trust && !j.chain.moved[0] && !j.chain.moved[2]);
    auto restored=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(Bytes(*s),*restored) && restored->journey.battleReview.relief[0].coordinated);
    assert(s->realtime.Resolve(j) && restored->realtime.Resolve(restored->journey));assert(Bytes(*s)==Bytes(*restored));
    const auto& r=j.battleReview.relief[0];
    assert(j.world.armies[2].tile==to && j.world.armies[0].tile==source && j.heldTurns==2 && !j.guarding[0]);
    assert(r.outcome==Outcome::Held && r.gapCycles==0 && r.departedTurn==turn && r.arrivedTurn==turn && r.checkedTurn==turn && j.officerTrust==trust);
    // Migrating a genuinely old order keeps the old two-cycle semantics.
    auto old=Staged();assert(QueueCoordinatedRelief(old->journey,old->realtime,2,0,to));
    assert(DecodeJourneySave(Old31(*old),*restored) && !restored->journey.battleReview.relief[0].coordinated);
    assert(!restored->realtime.MarchPlan(restored->journey,0).complete);
    assert(restored->realtime.Resolve(restored->journey) && restored->journey.battleReview.relief[0].gapCycles==1);
    assert(restored->realtime.Resolve(restored->journey) && restored->journey.battleReview.relief[0].outcome==Outcome::Recovered);
    // A competing friendly move blocks both participants, rather than abandoning the post.
    auto blocked=Staged();auto& b=blocked->journey;assert(QueueCoordinatedRelief(b,blocked->realtime,2,0,to));
    b.world.armies[1].tile=b.world.armies[1].target=Campaign::At(10,9);b.RefreshIntelligence();
    assert(blocked->realtime.Queue(b,1,JourneyDirective::March,to));assert(blocked->realtime.Resolve(b));
    assert(b.world.armies[2].tile==source && b.world.armies[0].tile==incoming && b.battleReview.relief[0].outcome==Outcome::Ordered);
    // A normal movement already spent by either participant makes both wait.
    auto spent=Staged();assert(QueueCoordinatedRelief(spent->journey,spent->realtime,2,0,to));spent->journey.chain.moved[0]=true;
    assert(spent->realtime.Resolve(spent->journey) && spent->journey.world.armies[2].tile==source && spent->journey.world.armies[0].tile==incoming);
    assert(spent->realtime.Resolve(spent->journey) && spent->journey.world.armies[0].tile==source);
    // Cancellation and a lost successor stop the still-matching departure order.
    for(bool dead:{false,true})
    {
        auto c=Staged();assert(QueueCoordinatedRelief(c->journey,c->realtime,2,0,to));
        if(dead)c->journey.world.armies[0].troops=0;else assert(c->realtime.Queue(c->journey,0,JourneyDirective::Hold));
        assert(c->realtime.Resolve(c->journey) && c->journey.world.armies[2].tile==source && c->realtime.orders[2].kind==JourneyDirective::Hold && c->journey.battleReview.relief[0].outcome==Outcome::Unconfirmed);
        if(!dead)assert(c->realtime.orders[0].kind==JourneyDirective::Hold);
    }
    auto changed=Staged();assert(QueueCoordinatedRelief(changed->journey,changed->realtime,2,0,to));
    assert(changed->realtime.Queue(changed->journey,2,JourneyDirective::March,Campaign::At(7,9)));
    const auto explicitOrder=changed->realtime.orders[2];PrepareCoordinatedRelief(changed->journey,changed->realtime);
    assert(changed->realtime.orders[2].destination==explicitOrder.destination && changed->realtime.orders[0].kind==JourneyDirective::None);
    // Ordinary adjacency alone never grants swap or follow permission.
    auto swap=Staged();const auto clean=Bytes(*swap);assert(!QueueCoordinatedRelief(swap->journey,swap->realtime,2,0,incoming) && Bytes(*swap)==clean);
    // Arrival is movement, not a free brace: an adjacent enemy can still break the post.
    auto danger=Staged();danger->journey.world.armies[3].tile=danger->journey.world.armies[3].target=Campaign::At(9,10);danger->journey.RefreshIntelligence();
    assert(QueueCoordinatedRelief(danger->journey,danger->realtime,2,0,to));assert(danger->realtime.Resolve(danger->journey));
    assert(danger->journey.world.armies[0].tile==source && !danger->journey.guarding[0] && danger->journey.battleReview.relief[0].outcome==Outcome::Lost);
    // Preparing a distant successor keeps the old guard in place using its normal Hold order.
    auto approach=Staged();auto& a=approach->journey;a.world.armies[0].tile=a.world.armies[0].target=Campaign::At(5,8);
    a.world.armies[1].tile=a.world.armies[1].target=Campaign::At(5,6);a.RefreshIntelligence();
    assert(approach->realtime.Queue(a,2,JourneyDirective::March,to));assert(approach->realtime.Queue(a,1,JourneyDirective::Hold));
    assert(QueueGuardedReliefApproach(a,approach->realtime,2,0) && approach->realtime.paused && approach->realtime.orders[2].kind==JourneyDirective::Hold && approach->realtime.orders[0].arrival==JourneyArrival::Hold && !a.guarding[2]);
    assert(a.battleReview.relief.empty());assert(DecodeJourneySave(Bytes(*approach),*restored));
    for(int i=0;i<4 && a.world.MapDistance(a.world.armies[0].tile,source)>1;++i)assert(approach->realtime.Resolve(a));
    assert(a.world.armies[2].tile==source && a.world.MapDistance(a.world.armies[0].tile,source)==1 && a.battleReview.relief.empty());
    // A long authored Xu battle can hand off its capture flag beyond the old 16-turn limit.
    auto late=std::make_unique<JourneySaveData>();auto& x=late->journey;
    x.ResetCampaign();x.Meet();x.mission=XuzhouMission;x.goal=XuzhouPass;x.grandCampaign=true;
    x.coalitionPlan=CoalitionPlan::Protect;x.luoyangPlan=LuoyangPlan::SouthGate;
    for(int m=0;m<XuzhouMission;++m)x.history[m].completed=x.history[m].won=x.history[m].campaignFlow=true;
    late->beforeBattle=x;assert(x.Prepare(1,0));late->realtimeMode=true;
    for(auto& unit:x.world.armies)if(unit.faction!=x.world.player)unit.troops=0;
    x.world.armies[2].tile=x.world.armies[2].target=x.goal;
    x.world.armies[0].tile=x.world.armies[0].target=Campaign::At(10,6);x.turn=20;x.RefreshIntelligence();
    assert(JourneyReliefPost(x,2)==x.goal && QueueCoordinatedRelief(x,late->realtime,2,0,Campaign::At(11,7)));
    assert(DecodeJourneySave(Bytes(*late),*restored));
    late->journey.battleReview.relief[0].realtime=false;assert(!ValidJourneySave(*late));
    // An officer shared by two explicitly replaced operations belongs to the new operation only.
    auto overlap=Staged();auto& o=overlap->journey;
    o.assignments[0]={JourneyDuty::Hold,incoming,true};
    assert(QueueCoordinatedRelief(o,overlap->realtime,2,0,to));
    assert(QueueCoordinatedRelief(o,overlap->realtime,0,2,Campaign::At(9,8)));
    assert(o.battleReview.relief.size()==2 && o.battleReview.relief[0].outcome==Outcome::Unconfirmed);
    assert(overlap->realtime.Resolve(o) && o.world.armies[0].tile==Campaign::At(9,8) && o.world.armies[2].tile==incoming);
    std::cout<<"Coordinated relief PASS: real same-pulse moves and guard check, conflicts, movement budgets, cancellation, no swaps/free brace, guarded approach and v31 migration\n";
}
