#include "JourneyRealtime.hpp"
#include <cmath>
#include "JourneyCoordinatedRelief.hpp"

namespace frontline
{
    void JourneyRealtime::Reset() { *this=JourneyRealtime{}; }
    void JourneyRealtime::Advance(double seconds)
    {
        if (paused || !std::isfinite(seconds) || seconds<=0) return;
        const double delta=seconds*std::clamp(speed,.5,5.);
        elapsed+=delta;activeSeconds+=delta;
    }
    void JourneyRealtime::Consume(bool singleStep)
    {
        if (singleStep) { activeSeconds+=std::max(0.,Period-elapsed);elapsed=0; }
        else elapsed=std::max(0.,elapsed-Period);
        ++pulses;
    }
    bool JourneyRealtime::Queue(const StrategistJourney& journey,int army,JourneyDirective kind,int value)
    {
        if (journey.stage!=JourneyStage::Battle || army<0 || army>=3 || !TacticChain::Living(journey.world,army)) return false;
        if (kind==JourneyDirective::March && !Ground(journey.world,value)) return false;
        if (kind==JourneyDirective::Attack)
        {
            const auto* seen=journey.intelligence[0].Find(value);
            if (!seen || !seen->current || seen->observed.troops<=0) return false;
        }
        if (kind==JourneyDirective::Ambush && journey.world.generals[journey.world.armies[army].general].tactic!=Tactic::Ambush) return false;
        orders[army]={kind,kind==JourneyDirective::March ? value : -1,kind==JourneyDirective::Attack ? value : -1};
        return true;
    }
    void JourneyRealtime::Cancel(int army) { if (army>=0 && army<3) orders[army]={}; }
    bool JourneyRealtime::Resolve(StrategistJourney& journey, const std::array<bool,3>& reservedAttacks)
    {
        if (journey.stage!=JourneyStage::Battle) return false;
        const auto previousReports=journey.reports.size();
        const auto reliefLeader=PrepareCoordinatedRelief(journey,*this);
        journey.ValidateReliefOrders(*this);
        journey.RefreshIntelligence();
        // Capture enemy decisions before any friendly movement. The player UI
        // receives Route(), never these private plans.
        auto enemyPlans=journey.PlanEnemyTurn();
        const auto& world=journey.world;
        std::vector<int> from,next;
        for (const auto& unit : world.armies) { from.push_back(unit.tile);next.push_back(unit.tile); }
        for (int army=0;army<3;++army)
        {
            if (!TacticChain::Living(world,army) || journey.chain.moved[army]) continue;
            const auto route=Route(journey,army);
            if (route.size()>1) next[army]=route[1];
        }
        for (const auto& plan : enemyPlans) next[plan.army]=plan.next;
        for(int in=0;in<3;++in) if(reliefLeader[in]>=0)
        {
            const int out=reliefLeader[in];
            if(!journey.chain.moved[out] && !journey.chain.moved[in] && next[out]!=from[out] && next[out]!=from[in]) next[in]=from[out];
            else { next[out]=from[out];next[in]=from[in]; }
        }
        const auto desired=next;
        for (int army=0;army<static_cast<int>(next.size());++army)
        {
            if (next[army]==from[army] || !TacticChain::Living(world,army)) continue;
            for (int other=0;other<static_cast<int>(next.size());++other)
                if (other!=army && TacticChain::Living(world,other) &&
                    (desired[army]==from[other] || (desired[other]!=from[other] && desired[army]==desired[other])))
                {
                    const bool followGate=army<3 && other<3 && journey.HasConvoy() && desired[army]==journey.goal &&
                        desired[army]==from[other] && desired[other]!=from[other] && desired[other]!=from[army];
                    const bool followRelief=army<3 && reliefLeader[army]==other && desired[other]!=from[other] &&
                        desired[army]==from[other] && desired[other]!=from[army];
                    if(!followGate && !followRelief) { next[army]=from[army];break; }
                }
        }
        // A planned departure can still lose its destination to another move.
        // Only follow after the leading unit has a confirmed free departure.
        for(int army=0;army<3;++army)
            if(next[army]!=from[army] && journey.HasConvoy() && next[army]==journey.goal)
                for(int other=0;other<3;++other)
                    if(other!=army && TacticChain::Living(world,other) && from[other]==journey.goal && next[other]==from[other])
                        next[army]=from[army];
        for(int in=0;in<3;++in) if(reliefLeader[in]>=0 && (next[in]==from[in] || next[reliefLeader[in]]==from[reliefLeader[in]]))
        {next[in]=from[in];next[reliefLeader[in]]=from[reliefLeader[in]];}
        auto MoveFriendly=[&](int army)
        {
            if (next[army]!=from[army])
                if(journey.chain.Move(journey.world,journey.intelligence[0],army,next[army],journey.message))
                    journey.RecordBattleMove(army,from[army],next[army]);
        };
        int gateLeader=-1;
        if(journey.HasConvoy())
            for(int army=0;army<3;++army)
                if(from[army]==journey.goal && next[army]!=from[army]) gateLeader=army;
        std::array<bool,3> handled{};
        for(int in=0;in<3;++in) if(reliefLeader[in]>=0)
        {
            const int out=reliefLeader[in];MoveFriendly(out);
            if(world.armies[out].tile!=from[out]) MoveFriendly(in);
            handled[out]=handled[in]=true;
        }
        if(gateLeader>=0 && !handled[gateLeader]) { MoveFriendly(gateLeader);handled[gateLeader]=true; }
        for (int army=0;army<3;++army) if(!handled[army]) MoveFriendly(army);
        for (auto& plan : enemyPlans) plan.next=next[plan.army];
        journey.ApplyEnemyPlans(enemyPlans);
        for (int army=0;army<3 && journey.stage==JourneyStage::Battle;++army)
        {
            auto& order=orders[army];
            if (!TacticChain::Living(world,army)) { order={};continue; }
            AdvanceMarch(world,army);
            if (journey.chain.spent[army]) continue;
            if (order.kind==JourneyDirective::Hold && !journey.chain.moved[army]) journey.Hold(army);
            if (order.kind==JourneyDirective::Ambush && !journey.chain.concealed[army]) journey.Ambush(army);
            if (order.kind==JourneyDirective::Attack && !reservedAttacks[army])
            {
                const auto* target=journey.intelligence[0].Find(order.target);
                if (target && target->current && world.CanStrike(army,target->observed.tile)) journey.StrikeInBattle(army,order.target);
            }
        }
        return journey.stage!=JourneyStage::Battle || journey.CompleteCommandCycle(previousReports);
    }
}
