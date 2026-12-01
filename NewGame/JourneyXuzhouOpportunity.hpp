#pragma once
#include <array>
#include <string>
namespace frontline
{
    class StrategistJourney;
    struct XuzhouBridgeRead
    {
        int tile=-1,pressure=0;
        bool observed=false,occupied=false;
    };
    struct XuzhouOpportunity
    {
        bool active=false;
        int preferred=-1;
        std::array<XuzhouBridgeRead,2> bridges{};
        std::array<int,11> enemies;
        XuzhouOpportunity() { enemies.fill(-1); }
    };
    // Current public contacts only. An empty observation is not a safety claim.
    XuzhouOpportunity ReadXuzhouOpportunity(const StrategistJourney&);
    int CompareXuzhouOpportunity(const XuzhouOpportunity& before,const XuzhouOpportunity& after);
    std::u32string XuzhouOpportunityAdvice(const XuzhouOpportunity&);
    std::u32string XuzhouBridgeCaption(const XuzhouOpportunity&,int side);
}
