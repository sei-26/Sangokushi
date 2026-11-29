#include "StrategistJourney.hpp"
#include "TacticBattlefield.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyStrategicResponse.hpp"
#include "JourneyCampaignSupport.hpp"
#include <memory>

namespace frontline
{
    void AdvanceGrandForcedMarch(StrategistJourney&);
    namespace
    {
        JourneyEnemyContext Context(const StrategistJourney& journey)
        {
            return {journey.Definition().kind, journey.goal, journey.Definition().secondGoal,
                    journey.enemyPolicy, journey.HasConvoy(),journey.campaignFlow,journey.HasSunJian(),journey.depotInterception,
                    journey.mission==YellowTurbanMission && journey.battleReview.guangzong.tracked,
                    journey.GuangzongCommandsLeft()>0 ? GuangzongRoad:GuangzongReserve};
        }
        std::unique_ptr<Campaign> EnemyView(const Campaign& world, const BattleIntelligence& known)
        {
            auto view = std::make_unique<Campaign>(world);
            for (auto& unit : view->armies) if (unit.faction != 1) unit.troops = 0;
            for (const auto& contact : known.contacts)
                if (contact.current && contact.id >= 0 && contact.id < static_cast<int>(view->armies.size()))
                    view->armies[contact.id] = contact.observed;
            return view;
        }
        void LuoyangWithdrawal(const Campaign& seen,const TacticChain& chain,std::vector<JourneyEnemyPlan>& plans)
        {
            for(auto& p:plans)
            {
                if(p.army<3 || p.army>4 || chain.disordered[p.army] || p.intent==JourneyEnemyIntent::Recover) continue;
                bool engaged=false;
                for(const auto& a:seen.armies) if(a.faction==0 && a.troops>0 && seen.MapDistance(a.tile,p.from)<=1) engaged=true;
                if(engaged) continue;
                const int next=JourneyAdvanceStep(seen,p.from,Campaign::At(14,5),true);
                bool reserved=false;for(const auto& q:plans) if(q.army!=p.army && q.next!=q.from && q.next==next) reserved=true;
                p.next=reserved ? p.from:next;p.target=Campaign::At(14,5);p.targetArmy=-1;p.occupyTarget=true;
                p.intent=JourneyEnemyIntent::Reserve;p.role=JourneyEnemyRole::Reserve;p.danger.clear();
            }
        }
        std::vector<JourneyEnemyPlan> AdaptivePlans(const Campaign& observed,const TacticChain& chain,const JourneyEnemyContext& context,bool campaign)
        {
            auto plans=PlanJourneyEnemies(observed,chain,context);
            if(!campaign || context.policy!=1) return plans;
            for(auto& plan:plans)
            {
                if(plan.intent!=JourneyEnemyIntent::Guard ||
                   (context.objective==JourneyObjective::CaptureCamp && plan.from==context.goal)) continue;
                int attacker=-1;
                for(int a=0;a<int(observed.armies.size());++a)
                    if(observed.armies[a].troops>0 && observed.Hostile(observed.armies[a].faction,observed.armies[plan.army].faction)) { attacker=a;break; }
                if(attacker<0) continue;
                // The supplied world already contains only this side's contacts.
                // Do not re-hide a concealed officer who has actually been spotted.
                const int pressure=ReadTacticBattlefield(observed,{},attacker,plan.army).directions;
                if(pressure<2) continue;
                auto Exposure=[&](const Campaign& position)
                {
                    int risk=0;
                    for(int a=0;a<int(position.armies.size());++a)
                    {
                        const auto& opponent=position.armies[a];
                        if(opponent.troops<=0 || opponent.arm==Arm::Transport || !position.Hostile(opponent.faction,position.armies[plan.army].faction) ||
                           !position.CanStrike(a,position.armies[plan.army].tile)) continue;
                        risk+=ReadTacticBattlefield(position,{},a,plan.army).Damage(100+opponent.troops/12);
                    }
                    return risk;
                };
                const int currentRisk=Exposure(observed);
                auto trial=std::make_unique<Campaign>(observed);int best=10000000,chosen=plan.from;
                // Include the cost of losing the brace, not only the number of fronts.
                trial->armies[plan.army].stance=battle::Stance::Balanced;
                for(int tile:observed.MapNeighbors(plan.from))
                {
                    if(!StrategistJourney::OnMap(tile) || tile%Width<1 || tile/Width<1 ||
                       observed.CityAt(tile)>=0 || !TacticChain::Free(observed,tile)) continue;
                    bool reserved=false;
                    for(const auto& other:plans) if(other.army!=plan.army && (other.from==tile || other.next==tile)) reserved=true;
                    if(reserved) continue;
                    trial->armies[plan.army].tile=tile;
                    const int nextPressure=ReadTacticBattlefield(*trial,{},attacker,plan.army).directions;
                    if(nextPressure>=pressure) continue;
                    const int risk=Exposure(*trial);
                    if(risk>=currentRisk) continue;
                    const int score=risk*100+observed.MapDistance(tile,context.goal);
                    if(score<best) { best=score;chosen=tile; }
                }
                if(chosen==plan.from) continue;
                plan.next=chosen;plan.danger.clear();trial->armies[plan.army].tile=chosen;
                for(int y=1;y<13;++y) for(int x=1;x<15;++x)
                {
                    const int tile=Campaign::At(x,y);
                    if(tile!=chosen && trial->tiles[tile].terrain!=Terrain::Sea && trial->CanStrike(plan.army,tile)) plan.danger.push_back(tile);
                }
            }
            return plans;
        }
        void ApplyGrandEnemyRoles(const Campaign& observed,std::vector<JourneyEnemyPlan>& plans)
        {
            for(auto& plan:plans)
            {
                if(plan.intent==JourneyEnemyIntent::Recover) continue;
                if(plan.army==GrandCommander)
                {
                    plan.next=plan.target=plan.from;plan.targetArmy=-1;
                    plan.intent=JourneyEnemyIntent::HoldCamp;plan.role=JourneyEnemyRole::Anchor;
                }
                else if(plan.army>=8)
                {
                    if(plan.targetArmy>=0 && observed.MapDistance(plan.from,observed.armies[plan.targetArmy].tile)<=1) continue;
                    const int opponent=plan.army==8 ? 6:7;
                    plan.targetArmy=observed.armies[opponent].troops>0 ? opponent:-1;
                    plan.target=plan.targetArmy>=0 ? observed.armies[opponent].tile:Campaign::At(5,plan.army==8 ? 3:12);
                    plan.next=JourneyAdvanceStep(observed,plan.from,plan.target,false);
                    plan.intent=JourneyEnemyIntent::MainAttack;plan.role=JourneyEnemyRole::MainAttack;
                }
                else continue;
                auto next=std::make_unique<Campaign>(observed);
                next->armies[plan.army].tile=plan.next;plan.danger.clear();
                for(int y=1;y<13;++y) for(int x=1;x<15;++x)
                {
                    const int tile=Campaign::At(x,y);
                    if(tile!=plan.next && next->tiles[tile].terrain!=Terrain::Sea && next->CanStrike(plan.army,tile)) plan.danger.push_back(tile);
                }
            }
        }
    }
    std::vector<JourneyEnemyPlan> StrategistJourney::ReadEnemyPlans() const
    {
        if (stage != JourneyStage::Battle) return {};
        // Remove unseen enemy allies before estimating their observation and paths.
        auto observed = std::make_unique<Campaign>(world);
        for (auto& unit : observed->armies) if (unit.faction != 0) unit.troops = 0;
        for (const auto& contact : intelligence[0].contacts)
            if (contact.current && contact.id >= 0 && contact.id < static_cast<int>(observed->armies.size()))
                observed->armies[contact.id] = contact.observed;
        // The estimate derives sight from seen troops. Do not infer additional
        // enemy sight from the true, potentially unknown city garrisons.
        for (auto& city : observed->cities) city.troops = 0;
        for (int id = 0; id < 3 && id < static_cast<int>(observed->armies.size()); ++id)
        {
            if (!chain.concealed[id]) continue;
            bool exposed = false;
            for (const auto& enemy : observed->armies)
                if (enemy.faction == 1 && enemy.troops > 0 &&
                    observed->MapDistance(enemy.tile, observed->armies[id].tile) <= (enemy.scouting ? 3 : 1) &&
                    observed->ClearShot(enemy.tile, observed->armies[id].tile)) exposed = true;
            if (!exposed) observed->armies[id].troops = 0;
        }
        BattleIntelligence assumed;
        assumed.Reset(*observed); assumed.Observe(*observed, 1);
        auto view = EnemyView(*observed, assumed);
        auto plans=AdaptivePlans(*view,chain,Context(*this),campaignFlow);
        if(HasGrandBattle()) ApplyGrandEnemyRoles(*view,plans);
        if(HasGrandStrategy()) ApplyGuangzongFlankResponse(*view,chain,goal,plans);
        if(HasCoalitionBattle()) ApplyCoalitionEnemyRoles(*view,plans);
        if(HasYangrenStrategy()) ApplyYangrenCounterResponse(*view,chain,battleReview.grand.yangren.counterOn>0,plans);
        if(HasLuoyangColumn(*this) && world.tiles[goal].owner==0) LuoyangWithdrawal(*view,chain,plans);
        return plans;
    }
    std::vector<JourneyEnemyPlan> StrategistJourney::PlanEnemyTurn() const
    {
        auto observed=EnemyView(world,intelligence[1]);
        auto plans=AdaptivePlans(*observed,chain,Context(*this),campaignFlow);
        if(HasGrandBattle()) ApplyGrandEnemyRoles(*observed,plans);
        if(HasGrandStrategy()) ApplyGuangzongFlankResponse(*observed,chain,goal,plans);
        if(HasCoalitionBattle()) ApplyCoalitionEnemyRoles(*observed,plans);
        if(HasYangrenStrategy()) ApplyYangrenCounterResponse(*observed,chain,battleReview.grand.yangren.counterOn>0,plans);
        if(HasLuoyangColumn(*this) && world.tiles[goal].owner==0) LuoyangWithdrawal(*observed,chain,plans);
        auto allies=PlanGrandAllies();
        plans.insert(plans.end(),allies.begin(),allies.end());
        return plans;
    }
    void StrategistJourney::ApplyEnemyPlans(const std::vector<JourneyEnemyPlan>& plans)
    {
        bool mainMoved=false,flankMoved=false;
        for (const auto& plan : plans)
            if (plan.next!=plan.from && TacticChain::Free(world,plan.next))
            {
                world.armies[plan.army].tile=world.armies[plan.army].target=plan.next;
                if(HasGrandStrategy() && plan.army==4 && plan.role==JourneyEnemyRole::Counterattack && plan.from==GuangzongReserve)
                { const auto* seen=intelligence[0].Find(4);flankMoved=seen && seen->current; }
                if(plan.army==5) mainMoved=true;
                // Re-forming costs the guard's brace. A blocked move above never pays this cost.
                if(campaignFlow && world.armies[plan.army].stance==battle::Stance::Guard) world.armies[plan.army].stance=battle::Stance::Balanced;
                ++world.revision;
            }
        if(mainMoved) AdvanceGrandForcedMarch(*this);
        if(IsPortAssault()) ExpirePortOpening();
        if(HasGrandBattle() && TacticChain::Living(world,AlliedArmy))
            for(int officer=0;officer<3;++officer)
                if(TacticChain::Living(world,officer) && world.armies[officer].morale<45 &&
                   world.MapDistance(world.armies[officer].tile,world.armies[AlliedArmy].tile)<=2 &&
                   world.ActivateTactic(AlliedArmy,true))
                { Report(U"味方本隊が鼓舞を発動。太鼓に応え、周囲の兵が顔を上げた。");break; }
        QueueGuangzongVeteranSupport(*this);
        UpdateBianshuiSupport(*this);
        RefreshIntelligence();
        if(flankMoved)
            if(const auto* seen=intelligence[0].Find(4);seen && seen->current)
                Report(U"黄巾の南翼が、中央の集中を見て北へ動いた。関羽「別隊が北へ回る。中央を押し切るか、一隊を返すか――軍師、旗を見て決めろ。」");
    }
    void StrategistJourney::EnemyTurn()
    {
        RefreshIntelligence();
        ApplyEnemyPlans(PlanEnemyTurn());
    }
    bool StrategistJourney::EndTurn()
    {
        if (stage!=JourneyStage::Battle) return false;
        const auto previousReports=reports.size();
        EnemyTurn();
        return CompleteCommandCycle(previousReports);
    }
    bool StrategistJourney::CompleteCommandCycle(std::size_t previousReports)
    {
        if(depotInterception)
        {
            Evaluate(); // A queued attack or approach can expose the column before it moves.
            if(stage!=JourneyStage::Battle) return true;
            AdvanceDepotColumn();
        }
        if(HasSunJian())
        {
            RefreshIntelligence(); // Queued attacks may have cleared Sun Jian's path this cycle.
            if((!HasGrandBattle() || !battleReview.grand.ralliedOn) &&
                (!HasYangrenStrategy() || battleReview.grand.yangren.approach!=YangrenApproach::Forest || YangrenFirstChargeBroken()))
            {
                const int before=world.armies[5].tile;AdvanceSunJian();
                auto& main=world.armies[5];
                if(HasYangrenStrategy() && battleReview.grand.yangren.approach==YangrenApproach::Advance && main.tile!=before &&
                    main.food>=100 && main.morale>=40 && !SunJianAtRally())
                {
                    const int after=main.tile;AdvanceSunJian();
                    if(main.tile!=after) { main.food-=100;main.morale-=3; }
                }
            }
            const auto& cavalry=world.armies[3];
            if(!chain.disordered[3] && world.tiles[cavalry.tile].terrain==Terrain::Plain &&
               intelligence[1].EnemyNear(world,cavalry.tile,1))
                world.ActivateTactic(3,true);
            if(HasYangrenStrategy() && battleReview.grand.yangren.counterOn && TacticChain::Living(world,8) && !chain.disordered[8] &&
                world.tiles[world.armies[8].tile].terrain==Terrain::Plain && intelligence[1].EnemyNear(world,world.armies[8].tile,1))
                world.ActivateTactic(8,true);
        }
        if(campaignFlow && mission==YellowTurbanMission && world.generals[3].tactic==Tactic::Rally &&
           !chain.disordered[3] && world.armies[3].morale<=85 &&
           intelligence[1].EnemyNear(world,world.armies[3].tile,1))
            world.ActivateTactic(3,true);
        // Shared combat remains authoritative. Ambushers halve ordinary offense.
        for (int i = 0; i < 3; ++i) world.armies[i].scouting = chain.concealed[i];
        world.AdvanceBattleDay();
        for(const auto& event:world.tacticEvents)
        {
            if(HasGuangzongVeterans(*this) && event.general==world.armies[7].general && event.tactic==Tactic::Rally)
                Report(U"広宗の義兵が「鼓舞」を発動。兵たち「今度は俺たちが支える！ 」"+world.generals[GuangzongVeteranOfficer(*this)].name+U"隊の近くへ、あの日救った旗が並んだ。");
            if(HasBianshuiSupport(*this) && event.general==world.armies[7].general && event.tactic==Tactic::Rally)
                Report(U"汴水の援護隊が「鼓舞」を発動。援護隊「今度はこちらが旗を支えます！」あの橋を帰った兵が、戦線へ合図を送った。");
            const auto* enemy=intelligence[0].Find(3);
            if(event.general==3 && event.tactic==Tactic::Rally && enemy && enemy->current)
                Report(U"張梁が「鼓舞」を発動。近くの黄巾兵の士気が上がった。");
            if(event.general==3 && event.tactic==Tactic::MountedCharge && enemy && enemy->current)
                Report(U"呂布が騎兵突撃。平地を離れ、森で受け止めよう！");
            const auto* reserve=intelligence[0].Find(8);
            if(HasYangrenStrategy() && event.general==8 && event.tactic==Tactic::MountedCharge && reserve && reserve->current)
                Report(U"呂布の親衛騎兵が突撃！ 森で受け止め、孫堅の隣に味方を残そう。");
        }
        AdvanceLuoyangColumn(*this);
        for (int i = 0; i < 3; ++i) world.armies[i].scouting = false;
        ++turn;
        RefreshIntelligence();
        AdvanceObjective();
        CheckReliefOutcome();
        RefreshIntelligence();
        Evaluate();
        if (stage == JourneyStage::Battle)
        {
            chain.BeginTurn(world);
            for (int i = 0; i < 3; ++i)
                if (guarding[i]) world.armies[i].stance = battle::Stance::Balanced;
            guarding = {};
            if (reports.size() == previousReports)
                Report(U"敵が動き、接近部隊が交戦した。新しい配置から次の一手を考えよう。");
        }
        return true;
    }
}
