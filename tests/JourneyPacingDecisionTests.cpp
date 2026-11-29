#include "JourneyCouncil.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyReserveWork.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneyArchive.hpp"
#include <cassert>
#include <iostream>
#include <memory>
using namespace frontline;
static std::unique_ptr<JourneySaveData> Seed()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;j.ResetCampaign();j.Meet();
    j.mission=LuoyangMission;j.coalitionPlan=CoalitionPlan::Protect;j.luoyangPlan=LuoyangPlan::SouthGate;
    j.grandCampaign=j.grandStrategyCampaign=j.coalitionBattleCampaign=j.yangrenStrategyCampaign=true;
    for(int m=0;m<LuoyangMission;++m) j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    j.SelectDifficulty(JourneyDifficulty::Story);s->beforeBattle=j;assert(j.Prepare(1,0));return s;
}
static void RoundTrip(JourneySaveData& s)
{ std::vector<std::uint8_t> b;auto out=std::make_unique<JourneySaveData>();assert(EncodeJourneySave(s,b) && DecodeJourneySave(b,*out));s=*out; }
int main()
{
    auto s=Seed();auto& j=s->journey;j.world.armies[0].tile=j.world.armies[0].target=j.goal;
    j.world.armies[1].tile=j.world.armies[1].target=Campaign::At(12,5);
    j.world.armies[2].tile=j.world.armies[2].target=Campaign::At(9,9);
    for(int a:{3,4}) j.world.armies[a].troops=0;
    j.RefreshIntelligence();assert(CheckLuoyangColumn(j)==0);
    j.intelligence[0].visible.fill(true);assert(ReadLuoyangEntry(j).safe);
    const int before=j.world.armies[5].tile;AdvanceLuoyangColumn(j);
    assert(j.world.armies[5].tile!=before && j.world.armies[5].tile!=LuoyangEntry);
    ++j.turn;j.RefreshIntelligence();j.intelligence[0].visible.fill(true);
    AdvanceLuoyangColumn(j);assert(j.world.armies[5].tile==LuoyangEntry && j.battleReview.campaign.fastEntryOn==j.turn);RoundTrip(*s);
    s=Seed();auto& a=s->journey;a.world.armies[0].tile=a.world.armies[0].target=a.goal;
    a.world.armies[2].tile=a.world.armies[2].target=Campaign::At(8,9);
    a.world.armies[3].troops=0;a.RefreshIntelligence();CheckLuoyangColumn(a);a.intelligence[0].visible.fill(false);
    a.chain.spent[2]=true;assert(!CanGuideColumn(a,2));a.chain.spent[2]=false;
    a.chain.disordered[2]=true;assert(!CanGuideColumn(a,2));a.chain.disordered[2]=false;
    const int morale=a.world.armies[2].morale,food=a.world.cities[0].food,turn=a.turn;
    assert(GuideColumn(a,2) && a.world.armies[2].morale==morale-8 && a.chain.spent[2] &&
        a.world.cities[0].food==food && a.turn==turn && !GuideColumn(a,1));
    AdvanceLuoyangColumn(a);assert(a.battleReview.campaign.guidedSteps==1);RoundTrip(*s);
    std::vector<std::uint8_t> old;JourneyArchive writer{false,old};writer.version=26;
    unsigned magic=0x53594e47,version=26,checksum=0;writer(magic,version,checksum);writer(*s);
    checksum=2166136261u;for(std::size_t i=12;i<old.size();++i) checksum=(checksum^old[i])*16777619u;
    for(int i=0;i<4;++i) old[8+i]=std::uint8_t(checksum>>(i*8));
    auto loaded=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(old,*loaded) && !loaded->journey.battleReview.campaign.columnPacing);
    s=Seed();auto& f=s->journey;f.world.armies[0].tile=Campaign::At(8,9);f.world.armies[5].morale=55;f.RefreshIntelligence();
    std::vector<std::uint8_t> b1,b2;assert(EncodeJourneySave(*s,b1));const auto work=ReadReserveWork(f,{});
    assert(!work.empty() && std::any_of(work.begin(),work.end(),[](const auto& r){return r.officer==0 && r.priority==90;}));
    assert(EncodeJourneySave(*s,b2) && b1==b2);
    std::cout<<"Pacing: confirmed entry, one real cycle, paid escort, guardrails, v26 migration and useful immutable reserve forecasts passed\n";
}
