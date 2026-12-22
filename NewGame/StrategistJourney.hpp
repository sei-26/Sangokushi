#pragma once
#include "TacticChain.hpp"
#include "JourneyMission.hpp"
#include "JourneyEnemyPlan.hpp"
#include "JourneyOpening.hpp"
#include <optional>
#include "JourneyStory.hpp"
#include "JourneyAssignment.hpp"
#include "JourneyDifficulty.hpp"
#include "JourneyDefense.hpp"
#include "JourneyDefenseAdvice.hpp"

namespace frontline
{
    enum class JourneyMap;
	enum class JourneyStage
	{
		Encounter,
		Preparation,
		Battle,
		Debrief,
		Complete
	};
	struct JourneySupplies
	{
		int food, gold, cargo, escort;
		int TotalFood() const { return food + cargo; }
		int MinimumTroops() const { return 2800 + escort; }
	};
	enum class JourneyPromise { OpenRoad, EscortRefugees };
	struct JourneyResult
	{
		bool completed = false, won = false, withdrawn = false, rescued = false;
		int survivors = 0, casualties = 0;
        JourneyBattleReview review;
        JourneyConvoyRoute route=JourneyConvoyRoute::Road;
        JourneyBattleStory story;
        JourneyDifficulty difficulty=JourneyDifficulty::Standard;
        bool campaignFlow=false;
        std::array<JourneyAssignment,3> assignments{};
	};
	// One persistent campaign for the first playable historical-background slice.
	// Character conversations and these three local engagements are original fiction.
	class StrategistJourney
	{
	public:
		static constexpr int Columns = 16, Rows = 14, TurnLimit = 8;
		Campaign world;
		TacticChain chain;
		std::array<BattleIntelligence, 2> intelligence;
		JourneyStage stage = JourneyStage::Encounter;
		int mission = 0, turn = 1, enemyPolicy = 0, trust = 0, bestChain = 0;
        std::array<int,3> officerTrust{}; // Each officer's trust in the protagonist, separate from pair affinity.
		int preparation = 0, deployed = 0, casualties = 0, survivors = 0;
        int reserveFood=0; // Paid, unissued supply. Never reconstructed for a loaded battle.
		int goal = Campaign::At(12, 10);
		static constexpr int ConvoyArmy = 5;
        static constexpr int AlliedArmy = 5; // Yangren or the grand battle's allied main force.
		int heldTurns = 0, convoyStep = 0, convoyEscort = 0, recoveredCargo = 0;
		std::array<bool, 3> guarding{};
        std::array<JourneyDefenseRead,2> defenseChecks{}; // Transient local results, excluded from save/archive and rewards.
		bool won = false, reinforced = false;
		JourneyPromise promise = JourneyPromise::OpenRoad;
        JourneyConvoyRoute convoyRoute=JourneyConvoyRoute::Road;
        JourneyBattleReview battleReview;
        std::optional<JourneyReliefRecord> retryRelief; // Non-canonical lesson, never a settled battle or reward.
        std::optional<JourneyDefenseLesson> retryDefense; // Separate retry reference; never a confirmed battle result.
        JourneyDifficulty difficulty=JourneyDifficulty::Standard;
        bool campaignFlow=false;
        bool grandCampaign=false;
        bool grandStrategyCampaign=false;
        bool shortPrelude=false;
        bool yangrenStrategyCampaign=false;
        bool coalitionBattleCampaign=false;
        bool CanJoinMainForce() const;
        bool JoinMainForce();
        bool ContinuePrelude();
        std::u32string CampaignRoad() const;
        bool SelectDifficulty(JourneyDifficulty);
        bool ApplyPlanExample();
        bool RetryAtCouncil(const StrategistJourney& beforeBattle);
        std::array<JourneyAssignment,3> assignments{};
        std::u32string AssignmentProblem(int officer,int tile,JourneyDuty) const;
        bool AssignDuty(int officer,int tile,JourneyDuty);
        std::u32string AssignmentStatus(int officer) const;
		bool withdrawn = false;
		std::array<JourneyResult, ChibiMission+1> history{};
        CoalitionPlan coalitionPlan=CoalitionPlan::None;
        LuoyangPlan luoyangPlan=LuoyangPlan::None;
        bool depotInterception=false;
        bool legacyBattlefield=false;
		ChainResult lastChain;
		std::vector<Chronicle> reports;
		std::u32string message;
		void Reset();
        void ResetCampaign();
        bool UpgradeCampaignAtCouncil();
		void Meet();
		bool Reinforce();
		JourneySupplies PreparationCosts(int choice) const;
        std::array<int,3> PreparationPositions(int choice) const;
        int PreparationMorale(int choice,int officer) const;
        bool CanResupply() const;
        bool Resupply();
		bool CanPrepare(int choice) const;
		bool SelectPromise(JourneyPromise value);
        bool SelectConvoyRoute(JourneyConvoyRoute);
        const std::vector<int>& ConvoyPath() const;
        const char32_t* ResolutionName() const;
        std::u32string BattleReviewLesson() const;
		bool Withdraw();
		bool IsRescue() const { return mission == 0 && promise == JourneyPromise::EscortRefugees; }
		bool HasConvoy() const { return IsRescue() || Definition().kind == JourneyObjective::Escort; }
        bool HasSunJian() const { return mission==YangrenMission; }
        bool HasXuzhou() const { return campaignFlow && mission==XuzhouMission; }
        int chapterStart=0;
        bool StartAtChapter(int chapter);
        std::array<Patron,ChibiMission+1> patrons{};
        Patron PatronNow() const { return patrons[mission]; }
        int Affinity(Patron p) const;
        bool ChoosePatron(Patron p);
        const JourneyMission& PatronMission() const;
        bool SouthernCampaign() const { return campaignFlow && mission>=XiapiMission && mission<=ChibiMission; }
        bool CanMarchSouth() const { return campaignFlow && mission>=XuzhouMission && mission<ChibiMission &&
            stage==JourneyStage::Complete && history[mission].completed; }
        void MarchSouth();
        void DeploySouth();
        void CheckSouth();
        bool CanBeginXuzhou() const;
        bool BeginXuzhou();
        bool HasGrandBattle() const { return battleReview.grand.active; }
        bool HasGrandStrategy() const { return mission==YellowTurbanMission &&
            ((stage==JourneyStage::Preparation && grandCampaign && grandStrategyCampaign) || battleReview.grand.ordersEnabled); }
        bool CanChooseGrandApproach() const;
        bool ChooseGrandApproach(GrandApproach);
        int GrandMainTarget() const;
        bool GrandHeadquartersBroken() const;
        bool HasYangrenStrategy() const { return mission==YangrenMission &&
            (battleReview.grand.yangren.active || (stage==JourneyStage::Preparation && grandCampaign && yangrenStrategyCampaign)); }
        bool CanChooseYangrenApproach() const;
        bool ChooseYangrenApproach(YangrenApproach);
        bool YangrenFirstChargeBroken() const;
        bool YangrenCounterRepelled() const;
        void CheckYangrenCounter();
        void CheckGrandRelief();
        bool HasCoalitionBattle() const { return mission==CoalitionMission &&
            (battleReview.grand.coalition.active || (stage==JourneyStage::Preparation && grandCampaign && coalitionBattleCampaign)); }
        void PrepareCoalitionBattle();
        std::vector<JourneyEnemyPlan> PlanCoalitionAllies() const;
        // Read the same allied plan used by command resolution; enemy inputs are current contacts only.
        std::vector<JourneyEnemyPlan> PlanGrandAllies() const;
        void ApplyCoalitionEnemyRoles(const Campaign&,std::vector<JourneyEnemyPlan>&) const;
        void CheckCoalitionBattle();
        bool PlansGrandBattle() const { return grandCampaign && campaignFlow &&
            (mission==YellowTurbanMission || mission==YangrenMission || HasCoalitionBattle() || HasXuzhou() || SouthernCampaign()) && (stage==JourneyStage::Preparation || HasGrandBattle()); }
        int GrandRallyTile() const { return HasSunJian() ? YangrenRally:GrandRally; }
        bool IsPortAssault() const { return campaignFlow && mission==1; }
        int GuangzongCommandsLeft() const;
        const JourneyBattleReview::Guangzong& GuangzongSupport() const;
        static constexpr int PortOpeningCycles=2;
        bool SunJianAtRally() const;
        bool HasDepotInterception() const
        { return mission==LuoyangMission && luoyangPlan==LuoyangPlan::WesternDepot && (stage==JourneyStage::Preparation || depotInterception); }
        int DepotMovesIn() const { return 2-(turn-1)%2; }
        bool DepotGuardProtects(int columnTile,int guardTile,int guardTroops,bool disordered) const;
        int TurnBudget() const;
        bool HasPortSignal() const
        {
            const auto& port=history[1];
            const int mask=port.review.coordinatedOfficers;
            return campaignFlow && port.won && ((mask&(mask-1)) || port.review.port.JointCapture());
        }
        int RequiredHoldTurns() const { return mission==2 && HasPortSignal() ? 2:Definition().requiredProgress; }
        std::u32string ObjectiveBrief() const;
		bool Prepare(int choice, int policy);
		bool Move(int army, int tile);
		bool Ambush(int army);
		bool Strike(int army, int enemy);
		bool Hold(int army);
		const JourneyMission& Definition() const
		{
            if(HasCoalitionBattle()) return CoalitionGrandMission(coalitionPlan);
            if(SouthernCampaign() && PatronNow()!=Patron::Liu) return PatronMission();
            if(mission==LuoyangMission) return LuoyangMissionDefinition(luoyangPlan,HasDepotInterception());
			return campaignFlow ? CampaignMissionDefinition(mission,CurrentPledge()==JourneyPledge::Preserve,coalitionPlan,legacyBattlefield):MissionDefinition(mission);
		}
        JourneyMap Battlefield() const;
        Terrain PlanningTerrain(int tile) const;
		bool PositionSecured(int tile) const;
		std::u32string ObjectiveProgress() const;
		ChainResult Preview(const std::vector<ChainOrder>& orders) const;
		ChainResult Execute(const std::vector<ChainOrder>& orders);
		bool EndTurn();
		bool Continue();
        bool CanContinue() const;
        bool CanAcceptCampaignSetback() const;
        bool AcceptCampaignSetback();
        bool HasCoalitionGuide() const
        {
            const auto& h=history[CoalitionMission];const auto& c=h.review.grand.coalition;
            return h.won && (c.active ? c.rescuedOn>0 && c.reliefReturned>0:coalitionPlan==CoalitionPlan::Protect);
        }
        bool CanBeginYellowTurban() const;
        bool CanBeginYangren() const;
        bool CanChooseCoalitionPlan() const;
        bool ChooseCoalitionPlan(CoalitionPlan);
        int SunJianTrust() const;
        bool CanChooseLuoyangPlan(LuoyangPlan) const;
        bool ChooseLuoyangPlan(LuoyangPlan);
        bool NeedsStoryReply() const;
        bool ChooseStoryReply(JourneyPledge);
        JourneyPledge CurrentPledge() const;
        std::u32string PledgeProgress() const;
        int StoryMoraleBonus(int officer) const;
		void RefreshIntelligence();
        void RecordReliefOrder(int outgoing,int incoming,int source,int destination,bool realtime,bool coordinated=false);
        void ValidateReliefOrders(const class JourneyRealtime&);
		// Estimate from current player contacts, never private enemy orders.
		std::vector<JourneyEnemyPlan> ReadEnemyPlans() const;
		static bool OnMap(int tile);
		static const char32_t* EnemyName(int policy);
		const char32_t* MissionName() const;

	private:
        void PrepareXuzhou();
        void CheckXuzhou();
        std::vector<JourneyEnemyPlan> PlanXuzhouAllies() const;
        void PrepareGrandBattle();
        void CheckGrandBattle();
        friend class JourneyRealtime;
        std::vector<JourneyEnemyPlan> PlanEnemyTurn() const;
        void ApplyEnemyPlans(const std::vector<JourneyEnemyPlan>& plans);
        bool CompleteCommandCycle(std::size_t previousReports);
		void EnemyTurn();
		void AdvanceObjective();
        void AdvanceSunJian();
        bool CanCaptureDepotColumn() const;
        void AdvanceDepotColumn();
        struct YangrenEnemy { int tile=-1, troops=0; bool disordered=false; };
        using YangrenEnemies=std::array<YangrenEnemy,2>;
        YangrenEnemies ReadYangrenEnemies() const;
        int SunJianBlockers(const YangrenEnemies&) const;
        void RecordYangrenAction(int officer,int enemy,const YangrenEnemies& before,const YangrenEnemies& after,bool lure);
        void RecordYangrenChain(YangrenEnemies before,const ChainResult&);
        bool StrikeInBattle(int army,int enemy);
        void RecordDefenseChecks();
		void SetupBattlefield();
		void Evaluate();
        void CheckGuangzong();
        bool MusterCampaignSupport();
		void Finish(bool success, const char32_t* reason);
        void CompleteBattleReview(bool success);
        void CompleteBattleStory(bool success);
        void RecordCooperation(const ChainResult&);
        void RecordAssignment(int officer);
        void RecordReliefMove(int army,int from,int to);
        void RecordBattleMove(int army,int from,int to);
        int PortBlockers() const;
        void ExpirePortOpening();
        void RecordPortClearance(int officer,int enemy,int before,int after);
        void RecordPortChain(int blockers,const ChainResult&);
        void RecordPortCapture();
        void CheckReliefOutcome();
        void FinalizeRelief();
		void Report(const std::u32string& text);
	};
} // namespace frontline
