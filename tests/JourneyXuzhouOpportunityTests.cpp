#include "JourneyXuzhouOpportunity.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<JourneySaveData> Seed()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;
    j.ResetCampaign();j.Meet();j.mission=XuzhouMission;j.grandCampaign=true;
    j.coalitionPlan=CoalitionPlan::Protect;j.luoyangPlan=LuoyangPlan::SouthGate;
    for(int m=0;m<XuzhouMission;++m) j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    s->beforeBattle=j;assert(j.Prepare(1,0));
    for(auto& a:j.world.armies) if(a.faction!=0) a.troops=0;
    j.world.armies[0].tile=j.world.armies[0].target=Campaign::At(9,6);
    j.world.armies[1].tile=j.world.armies[1].target=Campaign::At(7,8);
    j.world.armies[6].tile=j.world.armies[6].target=Campaign::At(10,1);
    j.world.armies[8].tile=j.world.armies[8].target=Campaign::At(9,3);j.world.armies[8].troops=1100;
    j.chain.Reset(j.world);j.chain.disordered[6]=true;j.RefreshIntelligence();return s;
}
int main()
{
    auto s=Seed();auto& j=s->journey;
    const auto before=ReadXuzhouOpportunity(j);
    assert(before.active && before.bridges[0].observed && before.bridges[0].pressure==1 && before.enemies[8]>=0);
    std::vector<std::uint8_t> bytes,readBytes;assert(EncodeJourneySave(*s,bytes));
    for(int n=0;n<15;++n){ReadXuzhouOpportunity(j);XuzhouOpportunityAdvice(before);XuzhouBridgeCaption(before,0);}
    assert(EncodeJourneySave(*s,readBytes) && bytes==readBytes);
    JourneyRealtime clock;assert(clock.Resolve(j));
    const auto after=ReadXuzhouOpportunity(j);
    assert(after.enemies[8]>=0 && after.enemies[8]!=before.enemies[8] && after.bridges[0].pressure==0 && CompareXuzhouOpportunity(before,after)==0);
    assert(CompareXuzhouOpportunity(after,after)==-1); // No report on every stationary refresh.
    auto hiddenAfter=std::make_unique<StrategistJourney>(j);
    for(auto& c:hiddenAfter->intelligence[0].contacts) if(c.id==8) c.current=false;
    assert(CompareXuzhouOpportunity(before,ReadXuzhouOpportunity(*hiddenAfter))==-1);
    hiddenAfter->world.armies[8].tile=Campaign::At(14,12);hiddenAfter->enemyPolicy=2;
    const auto unknown=ReadXuzhouOpportunity(*hiddenAfter);
    assert(unknown.enemies[8]==-1 && CompareXuzhouOpportunity(before,unknown)==-1);
    auto unseenBefore=before;unseenBefore.enemies[8]=-1;
    assert(CompareXuzhouOpportunity(unseenBefore,after)==-1);
    auto lostSight=after;lostSight.bridges[0].observed=false;
    assert(CompareXuzhouOpportunity(before,lostSight)==-1);
    auto killed=Seed();killed->journey.world.armies[8].troops=0;killed->journey.RefreshIntelligence();
    assert(CompareXuzhouOpportunity(before,ReadXuzhouOpportunity(killed->journey))==-1);
    j.battleReview.grand.openedOn=1;assert(!ReadXuzhouOpportunity(j).active && CompareXuzhouOpportunity(before,ReadXuzhouOpportunity(j))==-1);
    auto south=Seed();auto& p=south->journey;
    p.world.armies[8].tile=Campaign::At(9,9);p.RefreshIntelligence();
    const auto preferred=ReadXuzhouOpportunity(p);
    assert(preferred.preferred==0 && preferred.bridges[1].occupied && XuzhouOpportunityAdvice(preferred).find(U"北橋")!=std::u32string::npos);
    p.intelligence[0].visible[Campaign::At(9,5)]=false;
    assert(ReadXuzhouOpportunity(p).preferred==-1 && XuzhouBridgeCaption(ReadXuzhouOpportunity(p),0).find(U"未確認")!=std::u32string::npos);
    auto southern=Seed();auto& q=southern->journey;
    q.world.armies[8].troops=0;
    q.world.armies[1].tile=q.world.armies[1].target=Campaign::At(9,8);
    q.world.armies[7].tile=q.world.armies[7].target=Campaign::At(12,12);q.chain.disordered[7]=true;
    q.world.armies[9].tile=q.world.armies[9].target=Campaign::At(10,11);q.world.armies[9].troops=1100;q.RefreshIntelligence();
    const auto southBefore=ReadXuzhouOpportunity(q);JourneyRealtime southClock;assert(southClock.Resolve(q));
    assert(CompareXuzhouOpportunity(southBefore,ReadXuzhouOpportunity(q))==1);
    auto restored=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(bytes,*restored) && bytes[4]==JourneySaveVersion && ReadXuzhouOpportunity(restored->journey).enemies==before.enemies);
    std::cout<<"Xu opportunity PASS: actual observed enemy departure, current bridge pressure, unknown/kill/privacy guards, immutable reads and unchanged save31\n";
}
