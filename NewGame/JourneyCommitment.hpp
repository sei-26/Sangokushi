#pragma once
#include <string>
#include <vector>
namespace frontline
{
    class StrategistJourney;
    struct JourneyCommitment
    {
        bool living=false,protectPosition=false;
        int priority=0,distance=-1;
        std::u32string role,departure,readiness,detail;
        std::vector<int> snapshot;
    };
    // Current public facts only. Reading never moves an officer or observes
    // from a hypothetical destination; readiness does not promise a target.
    JourneyCommitment ReadJourneyCommitment(const StrategistJourney&,int officer,int focus=-1);
}
