#include "JourneyStrategyLegacy.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneyArchive.hpp"
#include "JourneyEpisode.hpp"
#include "JourneyCampaignOverview.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;
static std::unique_ptr<JourneySaveData> Seed(GrandApproach plan)
{
    auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;
    j.ResetCampaign();j.Meet();j.mission=YellowTurbanMission;
    j.grandCampaign=j.grandStrategyCampaign=j.coalitionBattleCampaign=j.yangrenStrategyCampaign=true;
    for(int m=0;m<YellowTurbanMission;++m) j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    j.SelectDifficulty(JourneyDifficulty::Story);s->beforeBattle=j;
    assert(j.Prepare(1,0) && j.ChooseGrandApproach(plan) && j.battleReview.strategyConsequences);return s;
}
static void Win(StrategistJourney& j)
{
    for(int n=0;n<64 && j.stage==JourneyStage::Battle;++n)
    { auto p=PlanJourneyAutoBattle(j);if(!p.tactics.empty()) j.Execute(p.tactics);if(j.stage==JourneyStage::Battle) assert(p.movement.Resolve(j)); }
    assert(j.won);
}
static std::vector<std::uint8_t> Old28(JourneySaveData& s)
{
    std::vector<std::uint8_t> bytes;JourneyArchive a{false,bytes};a.version=28;
    unsigned magic=0x53594e47,version=28,checksum=0;a(magic,version,checksum);a(s);
    checksum=2166136261u;for(std::size_t n=12;n<bytes.size();++n) checksum=(checksum^bytes[n])*16777619u;
    for(int n=0;n<4;++n) bytes[8+n]=std::uint8_t(checksum>>(n*8));return bytes;
}
int main()
{
    bool dispatched=false;
    for(const auto plan:{GrandApproach::RelieveLeft,GrandApproach::CentralAssault})
    {
        auto s=Seed(plan);auto old=std::make_unique<JourneySaveData>();
        assert(DecodeJourneySave(Old28(*s),*old) && !old->journey.battleReview.strategyConsequences);
        Win(s->journey);Win(old->journey);const auto& j=s->journey;
        const auto delta=StrategyTrustDelta(j.battleReview,true);
        for(int a=0;a<3;++a) assert(j.officerTrust[a]-old->journey.officerTrust[a]==delta[a]);
        assert(!StrategyLegacyMemory(j,0).empty() && StrategyLegacyMemory(j,0)!=StrategyLegacyMemory(j,2));
        const auto hero=StrategyLegacyMemory(j,3);bool heroFound=false;
        for(const auto& line:BuildJourneyEpisode(j).lines) if(line.speaker==3 && line.text==hero) heroFound=true;
        assert(!hero.empty() && heroFound);
        std::vector<std::uint8_t> before,after;assert(EncodeJourneySave(*s,before) && before[4]==JourneySaveVersion);
        BuildJourneyEpisode(j);StrategyLegacyMemory(j,1);assert(EncodeJourneySave(*s,after) && before==after);
        if(plan==GrandApproach::CentralAssault)
        {
            auto both=std::make_unique<StrategistJourney>(j);auto& g=both->history[YellowTurbanMission].review.grand;
            g.relievedOn=1;g.reliefOfficer=1;g.leftReturned=600;
            assert(ReadCampaignOverview(*both)[1].memory.find(U"両立")!=std::u32string::npos);
        }
        auto loaded=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(before,*loaded) && loaded->journey.officerTrust==j.officerTrust);
        const bool earned=EarnedGuangzongDispatch(j);
        assert(loaded->journey.Continue() && loaded->journey.ChooseCoalitionPlan(CoalitionPlan::Advance));
        loaded->beforeBattle=loaded->journey;assert(loaded->journey.Prepare(1,0));
        if(earned)
        {
            dispatched=true;
            assert(HasGuangzongDispatch(loaded->journey));
            assert(loaded->journey.world.armies.size()==11 && loaded->journey.world.armies[7].troops==3200);
            auto prior=std::make_unique<JourneySaveData>(*loaded);prior->journey.history[YellowTurbanMission].won=false;
            assert(!HasGuangzongDispatch(prior->journey));
        }
        Win(loaded->journey); // The new ally must use ordinary movement without blocking the battle.
    }
    assert(dispatched);
    auto unresolved=Seed(GrandApproach::RelieveLeft);auto r=unresolved->journey.battleReview;
    r.grand.leftReturned=0;assert(StrategyTrustDelta(r,true)[0]<0);
    r.strategyConsequences=false;assert((StrategyTrustDelta(r,true)==std::array<int,3>{}));
    assert(unresolved->journey.Withdraw());bool failureHeroFound=false;
    for(const auto& line:BuildJourneyEpisode(unresolved->journey).lines)
        if(line.speaker==3 && line.text==StrategyLegacyMemory(unresolved->journey,3)) failureHeroFound=true;
    assert(!StrategyLegacyMemory(unresolved->journey,3).empty() && failureHeroFound);
    std::cout<<"Strategy legacy: actual two approaches, trust consequences, next-war cooperation, save29, real v28 migration and immutable dialogue passed\n";
}
