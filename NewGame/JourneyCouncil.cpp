#include "JourneyCouncil.hpp"
#include "JourneyLuoyangGate.hpp"
namespace frontline
{
    bool CanChooseCouncil(const StrategistJourney& j,CouncilAim aim)
    {
        return int(aim)>=1 && int(aim)<=3 && j.grandCampaign &&
            j.CanChooseLuoyangPlan(aim==CouncilAim::Pursuit ? LuoyangPlan::WesternDepot:LuoyangPlan::SouthGate);
    }
    bool ChooseCouncil(StrategistJourney& j,CouncilAim aim)
    {
        if(!CanChooseCouncil(j,aim) || !j.ChooseLuoyangPlan(aim==CouncilAim::Pursuit ? LuoyangPlan::WesternDepot:LuoyangPlan::SouthGate)) return false;
        j.battleReview.campaign.aim=aim;++j.world.revision;return true;
    }
    void ApplyCouncilDeployment(StrategistJourney& j)
    {
        switch(j.battleReview.campaign.aim)
        {
        case CouncilAim::Rescue:j.world.armies[0].tile=j.world.armies[0].target=Campaign::At(8,9);break;
        case CouncilAim::Regroup:j.world.armies[1].tile=j.world.armies[1].target=Campaign::At(9,6);break;
        case CouncilAim::Pursuit:j.world.armies[2].tile=j.world.armies[2].target=Campaign::At(10,9);break;
        default:break;
        }
        if(HasReturningPursuers(j))
        {
            j.world.generals[9].name=U"徐栄の追撃隊";
            j.world.armies[9].tile=j.world.armies[9].target=Campaign::At(8,11);
            j.world.armies[9].arm=Arm::Cavalry;
        }
    }
    bool HasReturningPursuers(const StrategistJourney& j)
    { return j.HasYangrenStrategy() && j.history[CoalitionMission].won && j.history[CoalitionMission].review.campaign.commanderEscaped; }
    void RecordCampaignDecision(StrategistJourney& j,bool won)
    {
        if(won && j.HasCoalitionBattle()) j.battleReview.campaign.commanderEscaped=TacticChain::Living(j.world,GrandCommander);
    }
}
