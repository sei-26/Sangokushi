#include "JourneyArchive.hpp"
#include "JourneyBattlefield.hpp"
#include "JourneyLuoyangGate.hpp"
#include <cmath>

namespace frontline
{
    namespace
    {
        bool Range(int v,int low,int high) { return v>=low && v<=high; }
        template<class T> bool Enum(T v,int high) { return Range(static_cast<int>(v),0,high); }
        bool Cell(int tile) { return StrategistJourney::OnMap(tile); }
        bool Order(const JourneyStandingOrder& o)
        {
            if(!Enum(o.kind,4) || !Enum(o.arrival,2) || o.waypoints.size()>3) return false;
            if(o.kind==JourneyDirective::March && !Cell(o.destination)) return false;
            if(o.kind==JourneyDirective::Attack && !Range(o.target,3,GrandBattleArmyCount-1)) return false;
            for(int p:o.waypoints) if(!Cell(p)) return false;
            return true;
        }
        bool ChainOrders(const std::vector<ChainOrder>& orders)
        {
            if(orders.size()>3) return false;
            std::array<bool,3> used{};
            for(const auto& o:orders)
            {
                if(!Range(o.army,0,2) || used[o.army] || !Enum(o.tactic,7) ||
                   !Range(o.enemy,-1,GrandBattleArmyCount-1) || (o.destination!=-1 && !Cell(o.destination))) return false;
                used[o.army]=true;
            }
            return true;
        }
        bool ArmyValid(const Army& a,int generals)
        {
            for(int cell:a.path) if(!Cell(cell)) return false;
            return Range(a.faction,0,1) && Range(a.general,0,generals-1) && Cell(a.tile) && Cell(a.target) &&
                Range(a.troops,0,100000) && Range(a.food,0,1000000) && Range(a.cargoFood,0,1000000) &&
                Range(a.morale,0,100) && Enum(a.arm,4) && Enum(a.stance,2) && a.path.size()<=224;
        }
        bool ReliefReview(const JourneyBattleReview& r)
        {
            if(r.relief.size()>32 || (!r.reliefTracked && !r.relief.empty())) return false;
            for(std::size_t i=0;i<r.relief.size();++i)
            {
                const auto& v=r.relief[i];
                if(!Range(v.outgoing,0,2) || !Range(v.incoming,0,2) || v.outgoing==v.incoming ||
                    !Cell(v.source) || !Cell(v.destination) || hexgrid::Distance(v.source%Width,v.source/Width,v.destination%Width,v.destination/Width)!=1 ||
                    !Range(v.issuedTurn,1,64) || !Range(v.departedTurn,0,64) || !Range(v.arrivedTurn,0,64) || !Range(v.checkedTurn,0,64) || !Range(v.gapCycles,0,64) || !Enum(v.outcome,6) || (v.coordinated && !v.realtime)) return false;
                if((v.departedTurn && v.departedTurn<v.issuedTurn) || (v.arrivedTurn && (!v.departedTurn || v.arrivedTurn<v.departedTurn)) ||
                    (v.checkedTurn && (!v.arrivedTurn || v.checkedTurn<v.arrivedTurn)) || (!v.departedTurn && v.gapCycles)) return false;
                using O=JourneyReliefOutcome;
                if(v.outcome==O::Ordered && (v.departedTurn || v.arrivedTurn || v.checkedTurn)) return false;
                if(v.outcome==O::Departed && (!v.departedTurn || v.arrivedTurn || v.checkedTurn)) return false;
                if(v.outcome==O::Arrived && (!v.arrivedTurn || v.checkedTurn)) return false;
                const bool checked=v.outcome==O::Held || v.outcome==O::Recovered || v.outcome==O::Lost;
                if(checked!=bool(v.checkedTurn) || (v.outcome==O::Held && v.gapCycles) || (v.outcome==O::Recovered && !v.gapCycles) ||
                    (v.allSecured && v.outcome!=O::Held && v.outcome!=O::Recovered)) return false;
                for(std::size_t k=0;k<i;++k) if(ReliefPending(v) && ReliefPending(r.relief[k]) && v.source==r.relief[k].source) return false;
            }
            return true;
        }
        bool YangrenReview(const JourneyYangrenReview& y,int mission,bool inBattle)
        {
            if(!y.tracked) return y==JourneyYangrenReview{};
            return mission==YangrenMission && Range(y.blockers,0,3) &&
                Range(y.pendingOfficer,-1,2) && Range(y.roadOfficer,-1,2) && Range(y.cavalryOfficer,-1,2) &&
                Enum(y.counter,3) && ((y.counter==YangrenCounter::None)==(y.cavalryOfficer<0)) &&
                (y.wasBlocked || (!y.blockers && y.roadOfficer<0)) &&
                (y.pendingOfficer<0 || (y.blockers && y.roadOfficer<0)) &&
                (inBattle || (!y.blockers && y.pendingOfficer<0));
        }
        bool PortReview(const JourneyBattleReview& r,bool allowed,bool inBattle,int turn)
        {
            const auto& p=r.port;
            if(!allowed) return p==JourneyBattleReview::PortAssault{};
            if(!Range(p.crossedBy[0],-1,2) || !Range(p.crossedBy[1],-1,2) ||
                !Range(p.clearedBy,-1,2) || !Range(p.clearedOn,0,turn) || !Range(p.capturedBy,-1,2) ||
                (p.clearedBy<0)!=(p.clearedOn==0)) return false;
            if(p.capturedBy>=0 && (inBattle || r.resolution!=JourneyResolution::Captured)) return false;
            return p.clearedBy<0 || ((inBattle || p.capturedBy>=0) && turn-p.clearedOn<=StrategistJourney::PortOpeningCycles);
        }
        bool Review(const JourneyBattleReview& r)
        {
            if(!ReliefReview(r)) return false;
            const auto& x=r.xuzhou;
            if(!Range(x.flagBy,-1,2) || (!x.tracked && (x.crossedBy!=std::array<int,2>{-1,-1} || x.crossedOn!=std::array<int,2>{} || x.flagBy!=-1))) return false;
            for(int side=0;side<2;++side)
                if(!Range(x.crossedBy[side],-1,2) || !Range(x.crossedOn[side],0,64) || (x.crossedBy[side]<0)!=(x.crossedOn[side]==0)) return false;
            if(x.tracked && (!r.grand.active || (r.resolution==JourneyResolution::Captured ? x.flagBy<0:x.flagBy!=-1))) return false;
            const auto& m=r.momentum;
            if((m.broken & ~((1<<3)|(1<<8)|(1<<9))) || !Range(m.source,-1,10) || !Range(m.actor,-1,2) ||
                !Range(m.turn,0,64) || !Range(m.affected,0,2047) ||
                (m.source>=0 && (!(m.broken&(1<<m.source)) || m.actor<0 || !m.turn)) ||
                (m.source<0 && (m.broken || m.actor!=-1 || m.turn || m.affected)) ||
                (!m.tracked && (m.broken || m.source!=-1 || m.actor!=-1 || m.turn || m.affected))) return false;
            const auto& d=r.campaign;
            if(!Enum(d.aim,3) || !Range(d.gateOpenedOn,0,64) || !Range(d.fastEntryOn,0,64) ||
                !Range(d.escortBy,-1,2) || !Range(d.escortOn,0,64) || ((d.escortBy<0)!=(d.escortOn==0)) ||
                !Range(d.columnMovedOn,0,64) || !Range(d.guidedSteps,0,64) ||
                (d.fastEntryOn && (!d.columnPacing || !d.gateOpenedOn || d.fastEntryOn<d.gateOpenedOn)) ||
                (d.guidedSteps && !d.escortOn)) return false;
            const auto& g=r.grand;
            if(r.strategyConsequences && (!g.active || !g.ordersEnabled)) return false;
            const auto& c=g.coalition;
            if(!Range(c.rescuedBy,-1,2) || !Range(c.rescuedOn,0,64) || ((c.rescuedBy<0)!=(c.rescuedOn==0)) ||
                !Range(c.returnedOn,0,64) || (c.returnedOn && (!c.rescuedOn || c.returnedOn<c.rescuedOn)) ||
                !Range(c.caoReturned,0,5000) || !Range(c.reliefReturned,0,2200) ||
                (c.active ? !g.active:(c.rescuedBy!=-1 || c.rescuedOn || c.returnedOn || c.caoReturned || c.reliefReturned))) return false;
            const auto& y=g.yangren;
            if(!Enum(y.approach,2) || !Range(y.orderedOn,0,1) ||
                ((y.approach==YangrenApproach::None)!=(y.orderedOn==0)) || !Range(y.counterOn,0,64) ||
                !Range(y.repelledOn,0,64) || (y.repelledOn && (!y.counterOn || y.repelledOn<y.counterOn)) || !Range(y.mainReturned,0,7000)) return false;
            if(y.active ? !g.active : (y.approach!=YangrenApproach::None || y.orderedOn || y.counterOn || y.repelledOn || y.mainReturned)) return false;
            if(!Enum(g.approach,2) || !Range(g.chosenOn,0,1) ||
                ((g.approach==GrandApproach::None)!=(g.chosenOn==0)) || !Range(g.relievedOn,0,64) ||
                !Range(g.reliefOfficer,-1,2) || ((g.relievedOn==0)!=(g.reliefOfficer<0)) || !Range(g.leftReturned,0,2600)) return false;
            if(!Range(g.forcedSteps,0,64) || (g.forcedSteps && g.approach!=GrandApproach::CentralAssault)) return false;
            if(g.ordersEnabled ? !g.active : (g.approach!=GrandApproach::None || g.chosenOn || g.relievedOn || g.reliefOfficer!=-1 || g.leftReturned || g.forcedSteps)) return false;
            if(g.active)
            {
                if(!Range(g.openedBy,-1,2) || !Range(g.openedOn,0,64) || !Range(g.ralliedOn,0,64) ||
                   (g.ralliedOn && !g.yangren.active && (!g.openedOn || g.ralliedOn<g.openedOn)) ||
                   (g.openedOn==0)!=(g.openedBy<0) || !Range(g.alliedStarted,1,50000) || !Range(g.alliedLosses,0,g.alliedStarted)) return false;
            }
            else if(g.openedBy!=-1 || g.openedOn || g.ralliedOn || g.alliedStarted || g.alliedLosses) return false;
            return Range(r.openingAmbushes,0,1) && Range(r.resupplyTurn,0,64) && Range(r.resupplyMorale,0,60) && Range(r.postSupplySteps,0,r.tacticSteps) &&
                (r.preparationTracked || (!r.openingAmbushes && !r.resupplyTurn && !r.resupplyMorale && !r.postSupplySteps)) &&
                (r.resupplyTurn || (!r.resupplyMorale && !r.postSupplySteps)) && Enum(r.resolution,11) && Range(r.endedAt,0,100) && Range(r.enemyStops,0,100) &&
                Range(r.trafficStops,0,100) && Range(r.tacticAttempts,0,1000) &&
                Range(r.tacticSteps,0,3000) && Range(r.longestChain,0,4) && Range(r.coordinatedOfficers,0,7) &&
                Range(r.confirmedDefenders,0,7) && Range(r.spentGuardFailures,0,7);
        }
        bool GuangzongReview(const JourneyBattleReview::Guangzong& g,bool allowed,int turn,bool won,const JourneyGrandBattle& grand={})
        {
            if(!g.tracked) return !g.alarmTurn && g.roadOfficer==-1 && !g.swift;
            return allowed && Range(g.alarmTurn,0,turn) && Range(g.roadOfficer,-1,2) &&
                (g.alarmTurn || (g.roadOfficer<0 && !g.swift)) &&
                (!g.swift || ((won || grand.active) && (grand.active ? grand.openedOn:turn)-g.alarmTurn<GuangzongWindow));
        }
        bool ChainRecord(const ChainResult& r)
        {
            if(r.prediction || r.events.size()>4) return false;
            int completed=0;
            for(std::size_t i=0;i<r.events.size();++i)
            {
                const auto& e=r.events[i];
                if(i==3 && (e.tactic!=ChainTactic::Feint || (e.success && e.combo!=4) ||
                   e.enemy!=r.events[2].enemy || e.enemy!=r.events[0].enemy || e.enemy!=r.events[1].enemy ||
                   r.events[2].tactic!=ChainTactic::Breakthrough ||
                   (r.events[2].from==r.events[2].to && (r.events[2].setupPercent!=125 || r.events[2].combo!=3 ||
                    !Campaign::Valid(r.events[2].from))) ||
                   (e.army!=r.events[0].army && e.army!=r.events[1].army))) return false;
                if(!Enum(e.tactic,7) || !Range(e.damage,0,100000) || !Range(e.combo,0,4) ||
                   (e.setupPercent!=100 && e.setupPercent!=125)) return false;
                if(e.success)
                {
                    ++completed;
                    if(e.combo!=0 && (e.combo!=completed || e.comboPercent!=TacticChain::ComboPercent(e.combo))) return false;
                    if(e.combo==0 && (e.comboPercent!=100 || e.setupPercent!=100)) return false;
                }
                else if(i+1!=r.events.size() || e.combo!=0 || e.damage!=0 || e.comboPercent!=100) return false;
            }
            return r.completed==completed;
        }
        bool Story(const JourneyBattleStory& s)
        {
            if(!Enum(s.pledge,2) || !Enum(s.reply,2) || !Range(s.coordinatedOfficers,0,7) || !Range(s.loss,0,100000)) return false;
            for(int d:s.trustDelta) if(!Range(d,-120,120)) return false;
            if(!s.recorded && (s.reply!=JourneyPledge::None || s.pledge!=JourneyPledge::None)) return false;
            return true;
        }
        bool Assignments(const std::array<JourneyAssignment,3>& assignments,int mission,JourneyMap map,bool rescue,bool preparation=false)
        {
            for(int i=0;i<3;++i)
            {
                const auto& a=assignments[i];if(!Enum(a.duty,2)) return false;
                if(a.duty==JourneyDuty::None) { if(a.tile!=-1 || a.completed) return false; }
                else if(!Cell(a.tile) || (a.duty==JourneyDuty::Ambush && i!=1)) return false;
                if(a.duty!=JourneyDuty::None)
                {
                    const auto terrain=BattlefieldTerrain(map,a.tile%Width,a.tile/Width,rescue);
                    if(terrain==Terrain::Sea || terrain==Terrain::River || (a.duty==JourneyDuty::Ambush && terrain!=Terrain::Forest) ||
                       a.tile==Campaign::At(14,3) || a.tile==Campaign::At(2,mission==2 ? 6:10) || (preparation && a.completed)) return false;
                }
                for(int k=0;k<i;++k) if(a.duty!=JourneyDuty::None && assignments[k].duty!=JourneyDuty::None && a.tile==assignments[k].tile) return false;
            }
            return true;
        }
        bool Journey(const StrategistJourney& j)
        {
            const auto& w=j.world;const auto n=w.armies.size();
            if(j.battleReview.xuzhou.tracked && (!j.HasXuzhou() || j.stage==JourneyStage::Preparation ||
                j.battleReview.xuzhou.crossedOn[0]>j.turn || j.battleReview.xuzhou.crossedOn[1]>j.turn)) return false;
            if(j.HasXuzhou() && (j.stage==JourneyStage::Debrief || j.stage==JourneyStage::Complete) &&
                !(j.battleReview.xuzhou==j.history[XuzhouMission].review.xuzhou)) return false;
            if(j.battleReview.strategyConsequences && j.mission!=YellowTurbanMission) return false;
            if(j.battleReview.momentum.tracked && (!j.HasGrandBattle() || j.battleReview.momentum.turn>j.turn)) return false;
            const auto& decision=j.battleReview.campaign;
            if((decision.aim!=JourneyBattleReview::CouncilAim::None && j.mission!=LuoyangMission) ||
                (decision.columnPacing && (!HasLuoyangColumn(j) || j.mission!=LuoyangMission)) ||
                (decision.commanderEscaped && j.mission!=CoalitionMission) ||
                decision.gateOpenedOn>j.turn || decision.fastEntryOn>j.turn || decision.escortOn>j.turn || decision.columnMovedOn>j.turn ||
                (decision.aim==JourneyBattleReview::CouncilAim::Pursuit && j.luoyangPlan!=LuoyangPlan::WesternDepot) ||
                ((decision.aim==JourneyBattleReview::CouncilAim::Rescue || decision.aim==JourneyBattleReview::CouncilAim::Regroup) && j.luoyangPlan!=LuoyangPlan::SouthGate)) return false;
            if(j.battleReview.resolution==JourneyResolution::JoinedMainForce) return false;
            if(j.HasGrandBattle())
            {
                if(!j.PlansGrandBattle() || j.stage==JourneyStage::Preparation || n!=GrandBattleArmyCount) return false;
                if(j.battleReview.grand.ordersEnabled && (j.mission!=YellowTurbanMission || !j.grandStrategyCampaign)) return false;
                if(j.battleReview.grand.yangren.active && (j.mission!=YangrenMission || !j.yangrenStrategyCampaign)) return false;
                if(j.battleReview.grand.coalition.active && (j.mission!=CoalitionMission || !j.coalitionBattleCampaign)) return false;
                for(int army=5;army<GrandBattleArmyCount;++army)
                    if(w.armies[army].faction!=(army<8 ? 0:1) || w.armies[army].general!=army ||
                       w.armies[army].arm==Arm::Transport) return false;
            }
            if(!Range(j.mission,0,j.campaignFlow ? ChibiMission:YellowTurbanMission-1) || !Enum(j.coalitionPlan,2) || !Enum(j.luoyangPlan,2) ||
                (j.mission>=LuoyangMission)!=(j.luoyangPlan!=LuoyangPlan::None) ||
                (j.luoyangPlan==LuoyangPlan::WesternDepot && j.SunJianTrust()<SunJianFlankTrust) ||
                (j.depotInterception && j.luoyangPlan!=LuoyangPlan::WesternDepot) ||
                (j.mission>=CoalitionMission)!=(j.coalitionPlan!=CoalitionPlan::None) ||
                (j.mission<CoalitionMission && j.history[CoalitionMission].completed) ||
                (j.mission<YangrenMission && j.history[YangrenMission].completed) ||
                (j.mission<LuoyangMission && j.history[LuoyangMission].completed) ||
                (j.mission<XuzhouMission && j.history[XuzhouMission].completed) ||
                ((j.HasXuzhou() || j.SouthernCampaign()) && (!j.grandCampaign || j.depotInterception ||
                    ((j.stage==JourneyStage::Battle || j.stage==JourneyStage::Debrief) && !j.HasGrandBattle())))) return false;
            if(j.chapterStart!=0 && (!j.campaignFlow || !j.grandCampaign || j.chapterStart>j.mission ||
                (j.chapterStart!=YellowTurbanMission && j.chapterStart!=CoalitionMission &&
                 !Range(j.chapterStart,XuzhouMission,ChibiMission)))) return false;
            for(int m=0;m<=ChibiMission;++m)
            {
                if(m<j.chapterStart && (j.history[m].completed || j.history[m].won || j.patrons[m]!=Patron::Liu)) return false;
                if(j.patrons[m]!=Patron::Liu && (m>j.mission || j.patrons[m]!=Invitation(m))) return false;
                if(m>=XiapiMission && m>j.mission && j.history[m].completed) return false;
            }
            if(j.mission>=YellowTurbanMission)
            {
                // v33 went straight from Xuzhou to Bowang. Never invent results for skipped battles.
                const bool oldBowang=j.mission==BowangMission && !j.history[XiapiMission].completed &&
                    !j.history[GuanduMission].completed && !j.history[RunanMission].completed;
                const auto& previous=j.history[oldBowang ? XuzhouMission:j.mission-1];
                const auto& battle=j.history[j.mission];
                if((j.chapterStart!=j.mission && (!previous.completed || (!previous.won && !previous.campaignFlow))) || j.stage==JourneyStage::Encounter ||
                    (j.stage==JourneyStage::Complete && (!battle.completed || battle.won!=j.won))) return false;
            }
            if(j.retryDefense)
            {
                const auto& lesson=*j.retryDefense;
                const bool failed=lesson.resolution==JourneyResolution::Withdrawn || lesson.resolution==JourneyResolution::ForceLost || lesson.resolution==JourneyResolution::Deadline;
                if(!j.campaignFlow || j.stage!=JourneyStage::Preparation || !Range(j.mission,0,2) || j.Definition().kind!=JourneyObjective::HoldPositions ||
                    lesson.mission!=j.mission || !Range(lesson.failedGuards,1,7) || !Range(lesson.endedAt,1,16) || !failed) return false;
            }
            if(j.retryRelief)
            {
                JourneyBattleReview lesson;lesson.reliefTracked=true;lesson.relief={*j.retryRelief};
                if(!j.campaignFlow || j.stage!=JourneyStage::Preparation || !ReliefReview(lesson) || !j.retryRelief->checkedTurn || ReliefPending(*j.retryRelief)) return false;
            }
            if((j.reserveFood!=0 && j.reserveFood!=1800) || (j.reserveFood &&
                (!j.campaignFlow || j.preparation!=1 || j.stage!=JourneyStage::Battle))) return false;
            if(!YangrenReview(j.battleReview.yangren,j.mission,j.stage==JourneyStage::Battle) ||
                (j.battleReview.yangren.tracked && j.stage==JourneyStage::Preparation)) return false;
            const bool portRun=j.IsPortAssault() && (j.stage==JourneyStage::Battle || j.stage==JourneyStage::Debrief);
            if(!PortReview(j.battleReview,portRun,j.stage==JourneyStage::Battle,j.turn) ||
                (portRun && j.stage==JourneyStage::Debrief &&
                 !(j.battleReview.port==j.history[1].review.port))) return false;
            if(!GuangzongReview(j.battleReview.guangzong,j.mission==YellowTurbanMission && j.campaignFlow &&
                j.stage!=JourneyStage::Preparation,j.turn,j.won,j.battleReview.grand)) return false;
            if(!Enum(j.stage,4) || !Enum(j.difficulty,1) || !Range(j.turn,1,j.TurnBudget()+1) || !Range(j.enemyPolicy,0,2) ||
               !ChainRecord(j.lastChain) || !Enum(j.promise,1) || !Enum(j.convoyRoute,1) || !Cell(j.goal) || !Range(j.preparation,0,1) ||
               !Range(j.convoyStep,0,7) || !Range(j.heldTurns,0,12) || !Review(j.battleReview) || !Assignments(j.assignments,j.mission,j.Battlefield(),j.IsRescue(),j.stage==JourneyStage::Preparation) ||
               w.cities.size()!=2 || w.generals.size()<5 || w.generals.size()>GrandBattleArmyCount || n>GrandBattleArmyCount ||
               ((j.stage==JourneyStage::Battle || j.stage==JourneyStage::Debrief) && n!=(j.HasGrandBattle() ? GrandBattleArmyCount:((j.HasConvoy() || j.HasSunJian() || HasLuoyangColumn(j))?6u:5u))) ||
               !w.hexMap || w.player!=0 || !Range(w.day,0,10000)) return false;
            for(const auto& c:w.cities) if(!Cell(c.tile) || !Range(c.owner,0,1) || !Range(c.troops,0,1000000) ||
                !Range(c.food,0,10000000) || !Range(c.gold,0,10000000)) return false;
            for(const auto& g:w.generals) if(!Range(g.home,0,1) || !Range(g.faction,0,1) ||
                !Enum(g.trait,15) || !Enum(g.tactic,8) || !Enum(g.specialty,3) ||
                !Range(g.leadership,0,100) || !Range(g.intelligence,0,100) || !Range(g.politics,0,100) || !Range(g.charm,0,100)) return false;
            for(const auto& a:w.armies) if(!ArmyValid(a,static_cast<int>(w.generals.size()))) return false;
            if(j.depotInterception && j.stage!=JourneyStage::Preparation &&
                (n!=5 || w.armies[4].faction!=1 || w.armies[4].arm!=Arm::Transport || w.armies[4].general!=4 ||
                 !IsDepotRoadTile(w.armies[4].tile) || j.goal!=DepotEscape)) return false;
            if(j.battleReview.resolution==JourneyResolution::Unfought &&
                (!j.campaignFlow || j.stage!=JourneyStage::Complete || j.won || n!=0 ||
                 j.history[j.mission].review.resolution!=JourneyResolution::Unfought)) return false;
            if(j.HasSunJian() && j.stage!=JourneyStage::Preparation && j.battleReview.resolution!=JourneyResolution::Unfought &&
                (n!=(j.HasGrandBattle() ? GrandBattleArmyCount:6u) || w.armies[5].faction!=0 || w.armies[5].arm!=Arm::Spear || w.armies[5].general!=5 ||
                    w.armies[3].faction!=1 || w.armies[3].arm!=Arm::Cavalry)) return false;
            if(HasLuoyangColumn(j) && (w.armies[5].faction!=0 || w.armies[5].arm!=Arm::Spear ||
                j.goal!=11+5*Width || (j.won && j.stage!=JourneyStage::Preparation && w.armies[5].tile!=LuoyangEntry))) return false;
            for(const auto& t:w.tiles) if(!Enum(t.terrain,5) || !Range(t.owner,-1,1)) return false;
            for(const auto& b:w.bonds) if(!Range(b.a,0,int(w.generals.size())-1) || !Range(b.b,0,int(w.generals.size())-1) || !Range(b.value,0,100)) return false;
            for(const auto* bits:{&j.chain.concealed,&j.chain.moved,&j.chain.spent,&j.chain.disordered,
                &j.chain.pressured,&j.chain.inspired,&j.chain.signatureUsed}) if(bits->size()!=n) return false;
            for(const auto& known:j.intelligence)
            {
                if(known.contacts.size()>GrandBattleArmyCount) return false;
                for(const auto& c:known.contacts) if(!Range(c.id,0,static_cast<int>(n)-1) ||
                    !ArmyValid(c.observed,static_cast<int>(w.generals.size()))) return false;
            }
            for(int t:j.officerTrust) if(!Range(t,-20,100)) return false;
            for(int m=0;m<int(j.history.size());++m)
            {
                const auto& h=j.history[m];
                if(h.review.xuzhou.tracked && (m!=XuzhouMission || !h.completed || !h.campaignFlow ||
                    (h.won ? h.review.xuzhou.flagBy<0:h.review.xuzhou.flagBy!=-1) ||
                    h.review.xuzhou.crossedOn[0]>h.review.endedAt || h.review.xuzhou.crossedOn[1]>h.review.endedAt)) return false;
                if(h.review.grand.yangren.active && (m!=YangrenMission || !h.completed || !h.campaignFlow)) return false;
                if(h.review.grand.coalition.active && (m!=CoalitionMission || !h.completed || !h.campaignFlow)) return false;
                if(h.review.resolution==JourneyResolution::JoinedMainForce &&
                    (m<1 || m>2 || !h.completed || !h.campaignFlow || h.won || h.withdrawn || h.rescued || h.casualties || h.survivors || h.story.recorded)) return false;
                if(h.review.grand.ordersEnabled && (m!=YellowTurbanMission || !h.completed || !h.campaignFlow)) return false;
                const bool north=m==1 && h.campaignFlow && j.history[0].story.reply==JourneyPledge::Preserve;
                const auto map=h.review.grand.coalition.active ? JourneyMap::CoalitionFronts:h.review.grand.ordersEnabled ? JourneyMap::GuangzongFronts:h.review.grand.yangren.active ? JourneyMap::YangrenCounter:SelectJourneyMap(m,m==0,h.route,north,j.coalitionPlan,false,j.luoyangPlan);
                const auto legacy=SelectJourneyMap(m,false,h.route,false,j.coalitionPlan,true,j.luoyangPlan);
                // Old histories and failed escorts may predate the individual route layouts.
                const bool validAssignments=Assignments(h.assignments,m,map,m==0) || Assignments(h.assignments,m,legacy,m==0);
                if(h.review.resolution==JourneyResolution::Unfought &&
                    (!h.completed || !h.campaignFlow || h.won || h.rescued || h.withdrawn || h.casualties || h.survivors || h.story.recorded)) return false;
                if(!Enum(h.difficulty,1) || !validAssignments || !Review(h.review) || !Enum(h.route,1) || !Story(h.story) ||
                   !PortReview(h.review,m==1 && h.campaignFlow && h.completed,false,h.review.endedAt) ||
                   !GuangzongReview(h.review.guangzong,m==YellowTurbanMission && h.campaignFlow && h.completed,h.review.endedAt,h.won,h.review.grand) ||
                   !YangrenReview(h.review.yangren,m,false) || (h.review.yangren.tracked && !h.completed) ||
                   (h.story.recorded && !h.completed) || (!h.won && h.story.reply!=JourneyPledge::None)) return false;
            }
            if(j.HasSunJian() && (j.stage==JourneyStage::Debrief || j.stage==JourneyStage::Complete) &&
                !(j.history[YangrenMission].review.yangren==j.battleReview.yangren)) return false;
            return true;
        }
    }
    bool JourneyArchive::SessionValid(const JourneySaveData& s)
    {
        if(!Journey(s.journey) || (s.beforeBattle && (s.beforeBattle->chapterStart!=s.journey.chapterStart || !Journey(*s.beforeBattle) || s.beforeBattle->stage!=JourneyStage::Preparation)) ||
           !Range(s.selected,0,2) || !Range(s.target,-1,GrandBattleArmyCount-1) || !Range(s.dialogue,0,3) ||
           !Range(s.preparation,0,1) || !Range(s.interlocutor,0,2) || !ChainOrders(s.orders) || !ChainOrders(s.signal.sequence)) return false;
        if((s.journey.stage==JourneyStage::Battle || s.journey.stage==JourneyStage::Debrief) &&
            (!s.beforeBattle || s.beforeBattle->mission!=s.journey.mission || s.beforeBattle->coalitionPlan!=s.journey.coalitionPlan ||
                s.beforeBattle->luoyangPlan!=s.journey.luoyangPlan ||
                s.beforeBattle->legacyBattlefield!=s.journey.legacyBattlefield)) return false;
        const auto& r=s.realtime;
        if(!std::isfinite(r.elapsed) || r.elapsed<0 || r.elapsed>JourneyRealtime::Period ||
            !std::isfinite(r.activeSeconds) || r.activeSeconds<0 || r.activeSeconds>1000000 ||
            (r.speed!=.5 && r.speed!=1 && r.speed!=2 && r.speed!=3 && r.speed!=4 && r.speed!=5) || !Range(r.pulses,0,10000)) return false;
        for(auto t:s.tactics) if(!Enum(t,7)) return false;
        for(const auto& o:r.orders) if(!Order(o)) return false;
        for(const auto& o:s.watch.lastOrders) if(!Order(o)) return false;
        for(int count:s.watch.stalled) if(!Range(count,0,10000)) return false;
        if(s.watch.history.size()>JourneyBattleWatch::HistoryLimit) return false;
        for(const auto& h:s.watch.history) if(!Enum(h.kind,5) || !Range(h.army,0,GrandBattleArmyCount-1) || !Cell(h.tile) || !Range(h.turn,0,64)) return false;
        return true;
    }
    bool ValidJourneySave(const JourneySaveData& s) { return JourneyArchive::SessionValid(s); }
}
