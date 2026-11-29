#include "JourneyCouncil.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <set>
#include <iostream>
using namespace frontline;
static void Battle(StrategistJourney& j)
{
    for(int c=0;c<45 && j.stage==JourneyStage::Battle;++c)
    { auto p=PlanJourneyAutoBattle(j);if(!p.tactics.empty()) j.Execute(p.tactics);if(j.stage==JourneyStage::Battle) assert(p.movement.Resolve(j)); }
    assert(j.won);
}
static void Save(JourneySaveData& s)
{ std::vector<std::uint8_t> bytes;auto copy=std::make_unique<JourneySaveData>();assert(EncodeJourneySave(s,bytes) && DecodeJourneySave(bytes,*copy));s=*copy; }
int main()
{
    auto source=std::make_unique<JourneySaveData>();auto& j=source->journey;j.ResetCampaign();j.Meet();
    j.mission=YangrenMission;j.coalitionPlan=CoalitionPlan::Advance;
    j.grandCampaign=j.grandStrategyCampaign=j.yangrenStrategyCampaign=j.coalitionBattleCampaign=true;
    for(int m=0;m<YangrenMission;++m) j.history[m].completed=j.history[m].won=j.history[m].campaignFlow=true;
    j.history[CoalitionMission].review.campaign.commanderEscaped=true;
    j.SelectDifficulty(JourneyDifficulty::Story);source->beforeBattle=j;assert(j.Prepare(1,0) && j.ChooseYangrenApproach(YangrenApproach::Advance));
    assert(HasReturningPursuers(j) && j.world.armies[9].arm==Arm::Cavalry && j.world.armies[9].tile==Campaign::At(8,11));
    Battle(j);assert(j.Continue());Save(*source);
    for(auto aim:{CouncilAim::Rescue,CouncilAim::Regroup,CouncilAim::Pursuit})
    for(auto difficulty:{JourneyDifficulty::Story,JourneyDifficulty::Standard})
    {
        auto s=std::make_unique<JourneySaveData>(*source);auto& q=s->journey;
        assert(CanChooseCouncil(q,aim) && ChooseCouncil(q,aim) && !ChooseCouncil(q,aim));Save(*s);
        assert(q.battleReview.campaign.aim==aim);q.difficulty=difficulty;s->beforeBattle=q;assert(q.Prepare(q.CanPrepare(1) ? 1:0,0));
        assert(q.battleReview.campaign.aim==aim);
        const int hero=aim==CouncilAim::Rescue ? 0:aim==CouncilAim::Regroup ? 1:2;
        const int tile=aim==CouncilAim::Rescue ? Campaign::At(8,9):aim==CouncilAim::Regroup ? Campaign::At(9,6):Campaign::At(10,9);
        assert(q.world.armies[hero].tile==tile);
        if(aim==CouncilAim::Regroup) assert(q.world.armies[5].tile==Campaign::At(8,7) && q.world.armies[4].tile==Campaign::At(12,7));
        std::set<int> occupied;for(const auto& army:q.world.armies) if(army.troops>0) assert(occupied.insert(army.tile).second);
        Save(*s);Battle(q);Save(*s);
    }
    assert(!CanChooseCouncil(j,CouncilAim(-1)) && !CanChooseCouncil(j,CouncilAim(4)));
    std::cout<<"Council: returned enemy, actual victory, three adopted plans, paid distinct deployments, no overlaps, complete outcomes and saved decisions passed\n";
}
