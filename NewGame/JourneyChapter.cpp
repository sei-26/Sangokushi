#include "StrategistJourney.hpp"
#include "JourneyChapter.hpp"

namespace frontline
{
    bool StrategistJourney::StartAtChapter(int chapter)
    {
        if(chapter<1 || chapter>int(JourneyChapters.size())) return false;
        const auto& entry=JourneyChapters[chapter-1];
        ResetCampaign();
        grandCampaign=grandStrategyCampaign=yangrenStrategyCampaign=coalitionBattleCampaign=shortPrelude=true;
        mission=chapterStart=entry.mission;
        stage=JourneyStage::Preparation;
        enemyPolicy=1;
        if(mission>=CoalitionMission) coalitionPlan=CoalitionPlan::Advance;
        if(mission>=XuzhouMission) luoyangPlan=LuoyangPlan::SouthGate;
        world.day+=(entry.year-184)*365;
        goal=Definition().goal;
        reports.clear();
        Report(entry.introduction);
        return true;
    }
}
