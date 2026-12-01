#include "JourneySave.hpp"
#include "JourneyArchive.hpp"
#include "JourneyXuzhouRoles.hpp"
#include "JourneyCampaignOverview.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<JourneySaveData> Seed()
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;
    j.ResetCampaign();j.Meet();j.mission=XuzhouMission;j.goal=XuzhouPass;j.grandCampaign=true;
    j.coalitionPlan=CoalitionPlan::Protect;j.luoyangPlan=LuoyangPlan::SouthGate;
    for(int m=0;m<XuzhouMission;++m)j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    s->beforeBattle=j;assert(j.Prepare(1,0));
    for(auto& a:j.world.armies)if(a.faction!=0)a.troops=0;
    j.RefreshIntelligence();return s;
}
static std::vector<std::uint8_t> Save(JourneySaveData& s,unsigned version=JourneySaveVersion)
{
    std::vector<std::uint8_t> bytes;
    if(version==JourneySaveVersion) {assert(EncodeJourneySave(s,bytes));return bytes;}
    JourneyArchive a{false,bytes};a.version=version;
    unsigned magic=0x53594e47,hash=0;a(magic,version,hash);a(s);
    hash=2166136261u;for(std::size_t i=12;i<bytes.size();++i){hash^=bytes[i];hash*=16777619u;}
    for(int n=0;n<4;++n)bytes[8+n]=std::uint8_t(hash>>(n*8));return bytes;
}
static void Close(StrategistJourney& j,int flag=0)
{
    j.world.armies[flag].tile=j.world.armies[flag].target=j.goal;
    j.world.armies[5].tile=j.world.armies[5].target=XuzhouArrival;
    j.battleReview.grand.openedOn=1;j.battleReview.grand.openedBy=2;
    j.RefreshIntelligence();assert(j.EndTurn() && j.won);
}
int main()
{
    const std::array<int,2> unseen{-1,-1};const std::array<int,3> zero{},expected{2,1,1};
    auto s=Seed();auto& j=s->journey;
    assert(j.battleReview.xuzhou.tracked && j.battleReview.xuzhou.crossedBy==unseen);
    j.world.armies[1].tile=j.world.armies[1].target=Campaign::At(8,5);j.RefreshIntelligence();
    assert(j.Move(1,Campaign::At(9,5)) && j.battleReview.xuzhou.crossedBy[0]==1);
    const int northTurn=j.battleReview.xuzhou.crossedOn[0];
    j.world.armies[2].tile=j.world.armies[2].target=Campaign::At(8,9);j.RefreshIntelligence();
    JourneyRealtime clock;assert(clock.Queue(j,2,JourneyDirective::March,Campaign::At(9,9)) && clock.Resolve(j));
    assert(j.battleReview.xuzhou.crossedBy[1]==2);
    assert(j.Move(1,Campaign::At(8,5)) && j.EndTurn() && j.Move(1,Campaign::At(9,5)));
    assert(j.battleReview.xuzhou.crossedBy[0]==1 && j.battleReview.xuzhou.crossedOn[0]==northTurn && j.officerTrust==zero);
    auto old=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(Save(*s,30),*old) && !old->journey.battleReview.xuzhou.tracked);
    Close(j);Close(old->journey);
    assert(j.battleReview.xuzhou.flagBy==0 && j.battleReview.grand.openedBy==2);
    const auto delta=XuzhouRoleTrust(j.battleReview.xuzhou,true);
    assert(delta==expected);
    for(int a=0;a<3;++a)assert(j.officerTrust[a]-old->journey.officerTrust[a]==delta[a]);
    auto restored=std::make_unique<JourneySaveData>();const auto bytes=Save(*s);
    assert(bytes[4]==JourneySaveVersion && DecodeJourneySave(bytes,*restored) && restored->journey.history[XuzhouMission].review.xuzhou==j.battleReview.xuzhou);
    const auto voices=XuzhouRoleVoices(j);
    assert(voices.size()==4 && voices[0].text.find(U"最後の旗")!=std::u32string::npos && voices[1].text.find(U"北の林橋")!=std::u32string::npos && voices[2].text.find(U"南の渡し")!=std::u32string::npos);
    for(int a=0;a<3;++a)
    {
        const auto conversation=JourneyConversation(j,a);
        // The existing supply/preparation response may follow this role exchange.
        assert(conversation.size()>=3 && conversation[0].speaker==a && conversation[0].text==voices[a].text && conversation[1].speaker==3);
    }
    assert(ReadCampaignOverview(j).back().memory.find(U"関羽")!=std::u32string::npos && ReadCampaignOverview(j).back().memory.find(U"劉備")!=std::u32string::npos);
    for(int n=0;n<20;++n){BuildJourneyEpisode(j);XuzhouRoleVoices(j);JourneyConversation(j,n%3);ReadCampaignOverview(j);XuzhouRoleSummary(j.battleReview.xuzhou);}
    assert(Save(*s)==bytes); // Reading history and conversations cannot farm trust.
    auto bad=std::make_unique<JourneySaveData>(*s);bad->journey.history[XuzhouMission].review.xuzhou.flagBy=2;
    std::vector<std::uint8_t> rejected;assert(!EncodeJourneySave(*bad,rejected));

    auto tactic=Seed();auto& t=tactic->journey;
    t.world.armies[2].tile=t.world.armies[2].target=Campaign::At(8,5);
    t.world.armies[3].tile=t.world.armies[3].target=Campaign::At(9,5);t.world.armies[3].troops=600;t.world.armies[3].morale=50;t.RefreshIntelligence();
    const std::vector<ChainOrder> order{{2,3,ChainTactic::Breakthrough,-1}};
    assert(t.Preview(order).completed==1 && t.battleReview.xuzhou.crossedBy[0]==-1);
    assert(t.Execute(order).completed==1 && t.battleReview.xuzhou.crossedBy[0]==2);
    assert(t.Withdraw() && t.battleReview.xuzhou.flagBy==-1 && XuzhouRoleTrust(t.battleReview.xuzhou,false)==zero);
    assert(Save(*tactic).size()>0);

    auto west=Seed();west->journey.world.armies[1].tile=west->journey.world.armies[1].target=Campaign::At(8,5);west->journey.RefreshIntelligence();
    assert(west->journey.Move(1,Campaign::At(7,5)) && west->journey.battleReview.xuzhou.crossedBy[0]==-1);
    auto npc=Seed();auto& n=npc->journey;
    n.world.armies[0].tile=n.world.armies[0].target=n.goal;n.battleReview.grand.openedBy=0;n.battleReview.grand.openedOn=1;n.RefreshIntelligence();
    for(int c=0;c<25 && n.stage==JourneyStage::Battle;++c)assert(n.EndTurn());
    assert(n.won && n.battleReview.xuzhou.crossedBy==unseen && n.battleReview.xuzhou.flagBy==0);
    auto invalid=Seed();invalid->journey.battleReview.xuzhou.crossedBy[0]=1;
    assert(!EncodeJourneySave(*invalid,rejected));
    std::cout<<"Xu roles: actual manual/realtime/tactic crossings, one-time credit, final flag, trust delta, real v30 migration, save31 and immutable story passed\n";
}
