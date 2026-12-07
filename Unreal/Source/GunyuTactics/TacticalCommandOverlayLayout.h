#pragma once
// Shared by the actual panels and the nameplate placement/verification.
namespace gunyucommandlayout
{
    constexpr float EnemyTop=116,EnemyWidth=1000,EnemyHeight=88;
    constexpr float EnemyDetailHeight=210,MissionResponseHeight=200;
    constexpr float FeedTop=666,FeedWidth=1180,FeedHeight=102;
    constexpr float EnemyDetailTop(bool Detailed) { return Detailed ? 174.f:210.f; }
    constexpr float FlowTop(bool Realtime) { return FeedTop-8-(Realtime ? 218.f:118.f); }
}
