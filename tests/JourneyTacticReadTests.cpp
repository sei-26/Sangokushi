#include "JourneyTacticRead.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
using State=NpcTacticReadState;
static std::unique_ptr<JourneySaveData> Field()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;j.ResetCampaign();j.Meet();j.mission=2;s->beforeBattle=j;assert(j.Prepare(1,0));
    for(int y=1;y<13;++y)for(int x=1;x<15;++x)j.world.tiles[Campaign::At(x,y)].terrain=Terrain::Plain;
    j.world.armies[0].tile=j.world.armies[0].target=Campaign::At(8,8);
    j.world.armies[1].tile=j.world.armies[1].target=Campaign::At(3,3);
    j.world.armies[2].tile=j.world.armies[2].target=Campaign::At(3,11);
    j.world.armies[3].tile=j.world.armies[3].target=Campaign::At(10,8);
    j.world.generals[3].tactic=Tactic::Fire;j.world.armies[4].troops=0;j.RefreshIntelligence();return s;
}
static std::vector<std::uint8_t> Bytes(const JourneySaveData& s)
{std::vector<std::uint8_t> b;assert(EncodeJourneySave(s,b));return b;}
static ArmyContact& Contact(StrategistJourney& j)
{for(auto& c:j.intelligence[0].contacts)if(c.id==3)return c;assert(false);return j.intelligence[0].contacts[0];}
int main()
{
    auto s=Field();auto& j=s->journey;JourneyEnemyPlan p;p.army=3;p.from=p.next=Campaign::At(10,8);p.intent=JourneyEnemyIntent::Guard;
    const auto before=Bytes(*s);const auto r=ReadNpcTacticThreat(j,p);
    assert(r.state==State::InRange && r.targets==std::vector<int>{0} && r.summary.find(U"劉備")!=std::u32string::npos);
    assert(std::find(r.area.begin(),r.area.end(),Campaign::At(8,8))!=r.area.end() && std::find(r.area.begin(),r.area.end(),Campaign::At(7,8))==r.area.end());
    for(int n=0;n<20;++n){ReadNpcTacticThreat(j,p);ReadNpcTacticNotice(j);}assert(Bytes(*s)==before);
    // Actual hidden positions, private queues, cooldown and morale do not alter a contact-based read.
    auto hidden=std::make_unique<JourneySaveData>(*s);auto& a=hidden->journey.world.armies[3];
    a.tile=Campaign::At(13,12);a.morale=1;a.target=Campaign::At(3,3);a.tacticReadyDay=1000;a.tacticQueued=true;
    const auto same=ReadNpcTacticThreat(hidden->journey,p);assert(same.state==r.state && same.summary==r.summary && same.area==r.area && same.counter==r.counter);
    Contact(hidden->journey).current=false;assert(ReadNpcTacticThreat(hidden->journey,p).state==State::Unknown && ReadNpcTacticThreat(hidden->journey,p).area.empty());
    Contact(j).observed.morale=29;assert(ReadNpcTacticThreat(j,p).state==State::Conditions);Contact(j).observed.morale=90;
    p.intent=JourneyEnemyIntent::Recover;assert(ReadNpcTacticThreat(j,p).state==State::Disrupted);
    j.world.generals[3].tactic=Tactic::Fortify;Contact(j).observed.tacticLeft=5;
    const auto active=ReadNpcTacticThreat(j,p);assert(active.state==State::Active && active.counter.find(U"混乱では解除されない")!=std::u32string::npos);
    j.world.generals[3].tactic=Tactic::Fire;Contact(j).observed.tacticLeft=0;p.intent=JourneyEnemyIntent::Engage;
    j.world.armies[0].tile=Campaign::At(7,8);p.next=Campaign::At(9,8);
    assert(ReadNpcTacticThreat(j,p).state==State::Approaching);p.next=p.from;
    assert(ReadNpcTacticThreat(j,p).state==State::OutOfRange);
    // The mountain bonus is part of the observed bow range, not hidden caster state.
    j.world.generals[3].tactic=Tactic::Volley;Contact(j).observed.arm=Arm::Bow;
    j.world.tiles[p.from].terrain=Terrain::Mountain;j.world.armies[0].tile=Campaign::At(6,8);
    assert(ReadNpcTacticThreat(j,p).state==State::InRange);Contact(j).observed.arm=Arm::Spear;
    assert(ReadNpcTacticThreat(j,p).state==State::Conditions);
    j.world.generals[3].tactic=Tactic::Rally;assert(ReadNpcTacticThreat(j,p).state==State::Support);
    // A real visible cast survives an unrelated later report and save/load.
    auto cast=Field();auto& c=cast->journey;assert(c.EndTurn() && !c.world.tacticEvents.empty());
    const auto notice=ReadNpcTacticNotice(c);assert(notice.find(U"火計")!=std::u32string::npos);
    JourneyEnemyPlan current=p;current.from=current.next=c.intelligence[0].Find(3)->observed.tile;
    assert(ReadNpcTacticThreat(c,current).state==State::Cooling);
    c.reports.push_back({c.world.day,U"目的地の状況が変わった。"});c.message=c.reports.back().text;assert(ReadNpcTacticNotice(c)==notice);
    auto loaded=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(Bytes(*cast),*loaded) && ReadNpcTacticNotice(loaded->journey)==notice);
    loaded->journey.reports.clear();assert(ReadNpcTacticNotice(loaded->journey).empty());
    assert(ReadNpcTacticThreat(loaded->journey,current).state!=State::Cooling);
    loaded->journey.reports.push_back({loaded->journey.world.day-1,NpcTacticReport(loaded->journey.world,loaded->journey.world.tacticEvents[0])});
    assert(ReadNpcTacticNotice(loaded->journey).empty());
    auto otherBattle=Field();otherBattle->journey.world.day=20;otherBattle->journey.turn=1;
    TacticEvent former;former.general=3;former.tactic=Tactic::Fire;
    otherBattle->journey.reports.push_back({19,NpcTacticReport(otherBattle->journey.world,former)});
    assert(ReadNpcTacticThreat(otherBattle->journey,p).state!=State::Cooling);
    auto unseen=Field();auto& u=unseen->journey;u.world.generals[3].tactic=Tactic::Rally;u.world.armies[3].morale=50;
    u.world.armies[3].tile=u.world.armies[3].target=Campaign::At(13,3);u.RefreshIntelligence();
    assert(!u.intelligence[0].Find(3) || !u.intelligence[0].Find(3)->current);
    assert(u.EndTurn() && !u.world.tacticEvents.empty() && ReadNpcTacticNotice(u).empty());
    std::cout<<"Tactic read PASS: observed current/approach/active/disrupted conditions, mountain bow range, hidden-data isolation, immutable reads, actual visible receipts, unseen casts, stale reports and save/load\n";
}
