#include "JourneyAutoBattle.hpp"
namespace frontline
{
    int ReserveYangrenEscort(const StrategistJourney& j,std::array<int,3>& duties)
    {
        if(!j.HasYangrenStrategy() || j.battleReview.grand.ralliedOn ||
            j.battleReview.grand.yangren.approach!=YangrenApproach::Forest) return -1;
        int best=-1,score=10000;
        for(int a=0;a<3;++a) if(duties[a]<0 && TacticChain::Living(j.world,a))
        {
            const int distance=j.world.MapDistance(j.world.armies[a].tile,j.world.armies[5].tile);
            if(distance<score) { best=a;score=distance; }
        }
        if(best>=0) duties[best]=j.world.armies[5].tile; // Reserve the role from concentration on the northern fight.
        return best;
    }
    void QueueYangrenEscort(const StrategistJourney& j,JourneyAutoPlan& plan,int army)
    {
        int enemy=-1,score=10000;
        for(const auto& c:j.intelligence[0].contacts)
        {
            if(!c.current || c.observed.troops<=0 || c.observed.morale<25 || c.id==GrandCommander || c.id==8) continue;
            const int distance=j.world.MapDistance(c.observed.tile,j.world.armies[5].tile);
            if(c.id!=9 && distance>3) continue;
            if(distance<score) { enemy=c.id;score=distance; }
        }
        if(enemy>=0)
        {
            plan.movement.Queue(j,army,JourneyDirective::Attack,enemy);
            plan.reasons[army]=U"南道を塞ぐ敵を引き受ける。孫堅が動ける道を残す！";return;
        }
        const auto route=plan.movement.ReliefApproach(j,army,j.world.armies[5].tile).route;
        if(route.size()>1) plan.movement.Queue(j,army,JourneyDirective::March,route.back());
        else plan.movement.Queue(j,army,JourneyDirective::Hold);
        plan.reasons[army]=U"孫堅の近くで南道を支える。森だけへ全員を集めない！";
    }
}
