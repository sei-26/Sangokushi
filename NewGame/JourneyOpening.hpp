#pragma once
#include "CampaignTypes.hpp"
#include "JourneyRelief.hpp"
#include "JourneyGrandBattle.hpp"
#include "JourneyXuzhouRoles.hpp"
#include <vector>

namespace frontline
{
    enum class JourneyConvoyRoute { Road, SouthernWood };
    struct JourneyConvoyPlan
    {
        const char32_t* name;
        const char32_t* description;
        int guideGold;
        std::vector<int> tiles; // Includes the starting cell.
    };
    const JourneyConvoyPlan& ConvoyPlan(JourneyConvoyRoute);
    enum class JourneyResolution { None, EnemyBroken, ExitSecured, Delivered, Held, Withdrawn, ForceLost, ConvoyLost, Deadline, Captured, Unfought, JoinedMainForce };
    enum class YangrenCounter { None, ForestLure, Disrupted, Defeated };
    struct JourneyYangrenReview
    {
        bool tracked=false, wasBlocked=false;
        int blockers=0; // The two enemy slots observed at the last halt.
        int pendingOfficer=-1, roadOfficer=-1, cavalryOfficer=-1;
        YangrenCounter counter=YangrenCounter::None;

        int TrustGain(bool won) const
        {
            return tracked && won ? 2 + (roadOfficer>=0 ? 3:0) + (counter!=YangrenCounter::None ? 2:0) : 0;
        }
        bool operator==(const JourneyYangrenReview& other) const
        {
            return tracked==other.tracked && wasBlocked==other.wasBlocked && blockers==other.blockers &&
                pendingOfficer==other.pendingOfficer && roadOfficer==other.roadOfficer &&
                cavalryOfficer==other.cavalryOfficer && counter==other.counter;
        }
    };
    struct JourneyBattleReview
    {
        JourneyXuzhouRoles xuzhou;
        bool strategyConsequences=false;
        struct BattleMomentum {bool tracked=false;int broken=0,source=-1,actor=-1,turn=0,affected=0;} momentum;
        enum class CouncilAim { None, Rescue, Regroup, Pursuit };
        struct CampaignDecision
        {
            CouncilAim aim=CouncilAim::None;
            bool columnPacing=false,commanderEscaped=false;
            int gateOpenedOn=0,fastEntryOn=0,escortBy=-1,escortOn=0,columnMovedOn=0,guidedSteps=0;
        } campaign;
        JourneyGrandBattle grand;
        JourneyResolution resolution=JourneyResolution::None;
        int endedAt=0,enemyStops=0,trafficStops=0,tacticAttempts=0,tacticSteps=0,longestChain=0;
        int coordinatedOfficers=0;
        int confirmedDefenders=0,spentGuardFailures=0; // Positive per-officer local check facts, never timing or continuous defense.
        bool reliefTracked=false;
        std::vector<JourneyReliefRecord> relief;
        bool preparationTracked=false;
        int openingAmbushes=0,resupplyTurn=0,resupplyMorale=0,postSupplySteps=0;
        JourneyYangrenReview yangren;
        struct PortAssault
        {
            std::array<int,2> crossedBy{-1,-1};
            int clearedBy=-1,clearedOn=0,capturedBy=-1;
            bool JointCapture() const { return clearedBy>=0 && capturedBy>=0 && clearedBy!=capturedBy; }
            bool operator==(const PortAssault& other) const
            {
                return crossedBy==other.crossedBy && clearedBy==other.clearedBy &&
                    clearedOn==other.clearedOn && capturedBy==other.capturedBy;
            }
        } port;
        struct Guangzong
        {
            bool tracked=false;
            int alarmTurn=0, roadOfficer=-1;
            bool swift=false;
        } guangzong;
    };
}
