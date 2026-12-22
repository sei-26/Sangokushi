#include "JourneyArchive.hpp"

namespace frontline
{
    void JourneyArchive::IO(ArmyContact& v)
    { (*this)(v.id,v.seenDay,v.current,v.observed); }
    void JourneyArchive::IO(BattleIntelligence& v)
    { (*this)(v.visible,v.owners,v.contacts); }
    void JourneyArchive::IO(TacticChain& v)
    { (*this)(v.concealed,v.moved,v.spent,v.disordered,v.pressured,v.inspired,v.signatureUsed); }
    void JourneyArchive::IO(ChainOrder& v)
    { (*this)(v.army,v.enemy,v.tactic,v.destination); }
    void JourneyArchive::IO(ChainUnitChange& v)
    { (*this)(v.army,v.tile,v.troops,v.morale,v.concealed,v.disordered,v.pressured,v.inspired); }
    void JourneyArchive::IO(ChainEvent& v)
    {
        (*this)(v.army,v.enemy,v.from,v.to,v.damage,v.tactic,v.success,v.reason,v.changes);
        if(version>=2) (*this)(v.combo,v.comboPercent,v.setupPercent);
        else if(reading) { v.combo=0;v.comboPercent=v.setupPercent=100; }
    }
    void JourneyArchive::IO(ChainResult& v)
    { (*this)(v.events,v.completed,v.prediction); }
    void JourneyArchive::IO(JourneyReliefRecord& v)
    { (*this)(v.outgoing,v.incoming,v.source,v.destination,v.issuedTurn,v.departedTurn,v.arrivedTurn,v.checkedTurn,v.gapCycles,v.realtime,v.allSecured,v.outcome);
      if(version>=32) IO(v.coordinated);else if(reading) v.coordinated=false; }
    void JourneyArchive::IO(JourneyDefenseLesson& v)
    { (*this)(v.mission,v.failedGuards,v.endedAt,v.resolution); }
    void JourneyArchive::IO(JourneyBattleReview& v)
    { (*this)(v.resolution,v.endedAt,v.enemyStops,v.trafficStops,v.tacticAttempts,v.tacticSteps,v.longestChain);
      if(version>=3) IO(v.coordinatedOfficers);else if(reading) v.coordinatedOfficers=0;
      if(version>=8) (*this)(v.preparationTracked,v.openingAmbushes,v.resupplyTurn,v.resupplyMorale,v.postSupplySteps);
      if(version>=9) (*this)(v.reliefTracked,v.relief);else if(reading) { v.reliefTracked=false;v.relief.clear(); }
      if(version>=11) (*this)(v.confirmedDefenders,v.spentGuardFailures);else if(reading) { v.confirmedDefenders=v.spentGuardFailures=0; }
      auto& y=v.yangren;
      if(version>=17) (*this)(y.tracked,y.wasBlocked,y.blockers,y.pendingOfficer,y.roadOfficer,y.cavalryOfficer,y.counter);
      else if(reading) y={};
      auto& p=v.port;
      if(version>=20) (*this)(p.crossedBy,p.clearedBy,p.clearedOn,p.capturedBy);
      else if(reading) p={};
      auto& g=v.guangzong;
      if(version>=21) (*this)(g.tracked,g.alarmTurn,g.roadOfficer,g.swift);
      else if(reading) g={};
      auto& grand=v.grand;
      if(version>=23) (*this)(grand.active,grand.openedBy,grand.openedOn,grand.ralliedOn,grand.alliedStarted,grand.alliedLosses);
      else if(reading) grand={};
      if(version>=24) (*this)(grand.ordersEnabled,grand.approach,grand.chosenOn,grand.relievedOn,grand.reliefOfficer,grand.leftReturned,grand.forcedSteps);
      else if(reading) { grand.ordersEnabled=false;grand.approach=GrandApproach::None;grand.chosenOn=grand.relievedOn=grand.leftReturned=grand.forcedSteps=0;grand.reliefOfficer=-1; }
      auto& yangren=grand.yangren;
      if(version>=25) (*this)(yangren.active,yangren.approach,yangren.orderedOn,yangren.counterOn,yangren.repelledOn,yangren.mainReturned);
      else if(reading) yangren={};
      auto& coalition=grand.coalition;
      if(version>=26) (*this)(coalition.active,coalition.rescuedBy,coalition.rescuedOn,coalition.returnedOn,coalition.caoReturned,coalition.reliefReturned);
      else if(reading) coalition={};
      auto& decision=v.campaign;
      if(version>=27) (*this)(decision.aim,decision.columnPacing,decision.commanderEscaped,decision.gateOpenedOn,decision.fastEntryOn,
          decision.escortBy,decision.escortOn,decision.columnMovedOn,decision.guidedSteps);
      else if(reading) decision={};
      auto& momentum=v.momentum;
      if(version>=28) (*this)(momentum.tracked,momentum.broken,momentum.source,momentum.actor,momentum.turn,momentum.affected);
      else if(reading) momentum={};
      if(version>=29) IO(v.strategyConsequences);else if(reading) v.strategyConsequences=false;
      if(version>=31) (*this)(v.xuzhou.tracked,v.xuzhou.crossedBy,v.xuzhou.crossedOn,v.xuzhou.flagBy);
      else if(reading) v.xuzhou={}; }
    void JourneyArchive::IO(JourneyAssignment& v)
    { (*this)(v.duty,v.tile,v.completed); }
    void JourneyArchive::IO(JourneyResult& v)
    { (*this)(v.completed,v.won,v.withdrawn,v.rescued,v.survivors,v.casualties,v.review,v.route);
      if(version>=3) IO(v.story);else if(reading) v.story={};
      if(version>=4) IO(v.assignments);else if(reading) v.assignments={};
      if(version>=5) IO(v.difficulty);else if(reading) v.difficulty=JourneyDifficulty::Standard;
      if(version>=6) IO(v.campaignFlow);else if(reading) v.campaignFlow=false; }
    void JourneyArchive::IO(JourneyBattleStory& v)
    { (*this)(v.recorded,v.protectedPeople,v.lowLoss,v.costly,v.pledgeKept,v.coordinatedOfficers,v.loss,v.pledge,v.reply,v.trustDelta); }
    void JourneyArchive::IO(StrategistJourney& v)
    { (*this)(v.world,v.chain,v.intelligence,v.stage,v.mission,v.turn,v.enemyPolicy,v.trust,v.bestChain,v.preparation,v.deployed,v.casualties,v.survivors,v.goal,v.heldTurns,v.convoyStep,v.convoyEscort,v.recoveredCargo,v.guarding,v.won,v.reinforced,v.promise,v.convoyRoute,v.battleReview,v.withdrawn);
      for(int m=0;m<YellowTurbanMission;++m) IO(v.history[m]);
      (*this)(v.lastChain,v.reports,v.message);
      if(version>=3) IO(v.officerTrust);else if(reading) v.officerTrust={};
      if(version>=4) IO(v.assignments);else if(reading) v.assignments={};
      if(version>=5) IO(v.difficulty);else if(reading) v.difficulty=JourneyDifficulty::Standard;
      if(version>=6) IO(v.campaignFlow);else if(reading) v.campaignFlow=false;
      if(version>=7) IO(v.reserveFood);else if(reading) v.reserveFood=0;
      if(version>=10) IO(v.retryRelief);else if(reading) v.retryRelief.reset();
      if(version>=12) IO(v.retryDefense);else if(reading) v.retryDefense.reset();
      if(version>=13) IO(v.history[YellowTurbanMission]);else if(reading) v.history[YellowTurbanMission]={};
      if(version>=14) (*this)(v.coalitionPlan,v.history[CoalitionMission]);
      else if(reading) { v.coalitionPlan=CoalitionPlan::None;v.history[CoalitionMission]={}; }
      if(version>=15) IO(v.legacyBattlefield);
      else if(reading) v.legacyBattlefield=v.stage!=JourneyStage::Encounter;
      if(version>=16) IO(v.history[YangrenMission]);else if(reading) v.history[YangrenMission]={};
      if(version>=18) (*this)(v.luoyangPlan,v.history[LuoyangMission]);
      else if(reading) { v.luoyangPlan=LuoyangPlan::None;v.history[LuoyangMission]={}; }
      if(version>=19) IO(v.depotInterception);else if(reading) v.depotInterception=false;
      if(version>=23) IO(v.grandCampaign);else if(reading) v.grandCampaign=false;
      if(version>=24) IO(v.grandStrategyCampaign);else if(reading) v.grandStrategyCampaign=false;
      if(version>=25) (*this)(v.shortPrelude,v.yangrenStrategyCampaign);else if(reading) v.shortPrelude=v.yangrenStrategyCampaign=false;
      if(version>=26) IO(v.coalitionBattleCampaign);else if(reading) v.coalitionBattleCampaign=false;
      if(version>=35) IO(v.chapterStart);else if(reading) v.chapterStart=0;
      if(version>=34)
      {
          IO(v.patrons);
          for(int m=XiapiMission;m<=RunanMission;++m) IO(v.history[m]);
      }
      else if(reading && version==33 && v.mission>=8 && v.mission<=10) v.mission+=3;
      for(int m=BowangMission;m<=ChibiMission;++m)
      {
          if(version>=33) IO(v.history[m]);else if(reading) v.history[m]={};
      }
      if(version>=30) IO(v.history[XuzhouMission]);else if(reading) v.history[XuzhouMission]={};
      if(reading && version<24)
          v.world.bonds.erase(std::remove_if(v.world.bonds.begin(),v.world.bonds.end(),[&](const auto& bond)
              { return bond.a>=int(v.world.generals.size()) || bond.b>=int(v.world.generals.size()); }),v.world.bonds.end());
      if(reading && version<17 && v.HasSunJian() && v.stage==JourneyStage::Battle)
          v.battleReview.yangren.tracked=true; }
}
