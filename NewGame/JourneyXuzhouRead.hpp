#pragma once
#include <string>
#include <vector>
namespace frontline
{
    class StrategistJourney;
    enum class XuzhouStop { Unavailable, Breach, Flag, FlagThreat, Disorder, Contact, Ally, NoPath, Arrived, Ready, Lost };
    struct XuzhouReliefRead
    {
        XuzhouStop reason=XuzhouStop::Unavailable;
        int focus=-1,enemy=-1,blocker=-1;
        bool flagHeld=false;
        std::vector<int> route;
    };
    // Friendly state and current player contacts only. Reading never advances
    // movement, changes visibility or settles an objective.
    XuzhouReliefRead ReadXuzhouRelief(const StrategistJourney&);
    std::u32string XuzhouReliefAdvice(const StrategistJourney&);
}
