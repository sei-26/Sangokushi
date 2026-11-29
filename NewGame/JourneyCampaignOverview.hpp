#pragma once
#include "StrategistJourney.hpp"
namespace frontline
{
    struct JourneyCampaignChapter
    {
        int mission=0;bool current=false,completed=false,won=false;
        std::u32string title,date,purpose,outcome,memory;
    };
    std::vector<JourneyCampaignChapter> ReadCampaignOverview(const StrategistJourney&);
}
