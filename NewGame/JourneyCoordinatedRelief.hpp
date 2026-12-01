#pragma once
#include <array>
namespace frontline
{
    class StrategistJourney;
    class JourneyRealtime;
    int JourneyReliefPost(const StrategistJourney&,int officer);
    bool QueueCoordinatedRelief(StrategistJourney&,JourneyRealtime&,int outgoing,int incoming,int destination);
    bool QueueGuardedReliefApproach(const StrategistJourney&,JourneyRealtime&,int outgoing,int incoming);
    std::array<int,3> PrepareCoordinatedRelief(StrategistJourney&,JourneyRealtime&);
}
