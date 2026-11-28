#pragma once
namespace frontline
{
    enum class YangrenApproach { None, Forest, Advance };
    inline constexpr int YangrenResponseCycles=8;
    struct JourneyYangrenBattle
    {
        bool active=false;
        YangrenApproach approach=YangrenApproach::None;
        int orderedOn=0,counterOn=0,repelledOn=0,mainReturned=0;
    };
}
