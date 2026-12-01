#include "JourneyCoordinatedRelief.hpp"
#include "JourneyRealtime.hpp"
#include <memory>
namespace frontline
{
    int JourneyReliefPost(const StrategistJourney& j,int a)
    {
        if(j.stage!=JourneyStage::Battle || a<0 || a>=3 || !TacticChain::Living(j.world,a)) return -1;
        const int from=j.world.armies[a].tile;const auto& duty=j.assignments[a];
        return (j.Definition().kind==JourneyObjective::HoldPositions && (from==j.goal || from==j.Definition().secondGoal)) ||
            (j.Definition().kind==JourneyObjective::CaptureCamp && from==j.goal) ||
            (duty.duty==JourneyDuty::Hold && duty.tile==from) ? from:-1;
    }
    bool QueueCoordinatedRelief(StrategistJourney& j,JourneyRealtime& clock,int out,int in,int to)
    {
        const int from=JourneyReliefPost(j,out);
        if(from<0 || in<0 || in>=3 || in==out || !TacticChain::Living(j.world,in) ||
            !StrategistJourney::OnMap(to) || j.world.MapDistance(from,to)!=1 ||
            j.world.MapDistance(j.world.armies[in].tile,from)!=1 || j.chain.moved[out] || j.chain.moved[in]) return false;
        auto view=std::make_unique<StrategistJourney>(j);
        for(int a=0;a<int(view->world.armies.size());++a) if(j.world.Hostile(j.world.player,view->world.armies[a].faction))
        {const auto* c=j.intelligence[0].Find(a);view->world.armies[a]=c && c->current ? c->observed:Army{};}
        std::u32string reason;
        if(!view->chain.Move(view->world,j.intelligence[0],out,to,reason) || !view->chain.Move(view->world,j.intelligence[0],in,from,reason)) return false;
        auto orders=clock;
        if(!orders.Queue(j,out,JourneyDirective::March,to) || !orders.Queue(j,in,JourneyDirective::March,from) || !orders.SetArrival(j,in,JourneyArrival::Hold)) return false;
        const auto before=j.battleReview;
        j.RecordReliefOrder(out,in,from,to,true,true);
        bool recorded=false;
        for(const auto& r:j.battleReview.relief) if(r.outgoing==out && r.incoming==in && r.source==from && r.destination==to && r.coordinated && r.outcome==JourneyReliefOutcome::Ordered) recorded=true;
        if(!recorded) {j.battleReview=before;return false;}
        // One officer cannot lead two simultaneous handoffs. Explicitly replacing
        // its orders cancels the older plan, without inventing a completed relief.
        for(auto& r:j.battleReview.relief) if(r.coordinated && r.outcome==JourneyReliefOutcome::Ordered &&
            !(r.outgoing==out && r.incoming==in && r.source==from && r.destination==to) &&
            (r.outgoing==out || r.outgoing==in || r.incoming==out || r.incoming==in)) r.outcome=JourneyReliefOutcome::Unconfirmed;
        orders.paused=true;clock=std::move(orders);return true;
    }
    bool QueueGuardedReliefApproach(const StrategistJourney& j,JourneyRealtime& clock,int out,int in)
    {
        const int from=JourneyReliefPost(j,out);
        if(from<0 || in==out) return false;
        const auto route=clock.ReliefApproach(j,in,from);
        if(route.state!=JourneyApproachState::Clear || route.route.size()<2) return false;
        auto orders=clock;
        if(!orders.Queue(j,out,JourneyDirective::Hold) || !orders.Queue(j,in,JourneyDirective::March,route.staging) || !orders.SetArrival(j,in,JourneyArrival::Hold)) return false;
        orders.paused=true;clock=std::move(orders);return true;
    }
    std::array<int,3> PrepareCoordinatedRelief(StrategistJourney& j,JourneyRealtime& clock)
    {
        std::array<int,3> leader{-1,-1,-1};
        for(auto& r:j.battleReview.relief) if(r.coordinated && r.realtime && r.outcome==JourneyReliefOutcome::Ordered)
        {
            const int out=r.outgoing,in=r.incoming;const auto& a=clock.orders[out];const auto& b=clock.orders[in];
            const bool outMatches=a.kind==JourneyDirective::March && a.destination==r.destination;
            const bool inMatches=b.kind==JourneyDirective::March && b.destination==r.source && b.arrival==JourneyArrival::Hold;
            if(!outMatches || !inMatches || !TacticChain::Living(j.world,out) || !TacticChain::Living(j.world,in) ||
                j.world.armies[out].tile!=r.source || j.world.MapDistance(j.world.armies[in].tile,r.source)!=1)
            {
                if(outMatches) clock.Queue(j,out,JourneyDirective::Hold);
                if(inMatches) clock.Cancel(in);
                r.outcome=JourneyReliefOutcome::Unconfirmed;continue;
            }
            leader[in]=out;
        }
        return leader;
    }
}
