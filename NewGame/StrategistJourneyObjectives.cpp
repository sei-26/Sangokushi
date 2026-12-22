#include "StrategistJourney.hpp"
#include "JourneyBattlefield.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyBattleMomentum.hpp"
#include "JourneyXuzhouRead.hpp"
#include <memory>

namespace frontline
{
	namespace
	{
		std::u32string Number(int value)
		{
			const auto text = std::to_string(value);
			return std::u32string(text.begin(), text.end());
		}
	} // namespace
	bool StrategistJourney::SelectPromise(JourneyPromise value)
	{
		if (stage != JourneyStage::Preparation || mission != 0 ||
		    (value != JourneyPromise::OpenRoad && value != JourneyPromise::EscortRefugees)) return false;
		promise = value;
        if (!IsRescue()) convoyRoute=JourneyConvoyRoute::Road;
        for(int i=0;i<3;++i) if(!AssignmentProblem(i,assignments[i].tile,assignments[i].duty).empty()) assignments[i]={};
		message = IsRescue() ? U"避難車まで送り届けると約束した。護衛600と、その兵糧900を出陣費用に加える。"
		                    : U"任務は退路を開くこと。先鋒を崩すか出口を確保し、民の通れる道を残す。";
		return true;
	}
	bool StrategistJourney::Withdraw()
	{
		if (stage != JourneyStage::Battle) return false;
		withdrawn = true;
		Finish(false, U"深追いを止め、任務を中止して撤収した。残った兵と携行糧を回収。約束は未達だが、失った兵を増やさず作戦を見直す。");
		return true;
	}
    JourneyMap StrategistJourney::Battlefield() const
    {
        if(HasCoalitionBattle()) return JourneyMap::CoalitionFronts;
        if(HasYangrenStrategy()) return JourneyMap::YangrenCounter;
        if(HasGrandStrategy()) return JourneyMap::GuangzongFronts;
        return SelectJourneyMap(mission,IsRescue(),convoyRoute,
            campaignFlow && CurrentPledge()==JourneyPledge::Preserve,coalitionPlan,legacyBattlefield,luoyangPlan);
    }
    Terrain StrategistJourney::PlanningTerrain(int tile) const
    { return BattlefieldTerrain(Battlefield(),tile%Width,tile/Width,IsRescue()); }
    bool StrategistJourney::SunJianAtRally() const
    {
        return HasSunJian() && TacticChain::Living(world,AlliedArmy) &&
            world.armies[AlliedArmy].tile==YangrenRally;
    }
    bool StrategistJourney::DepotGuardProtects(int columnTile,int guardTile,int guardTroops,bool disordered) const
    {
        return guardTroops>0 && !disordered && world.MapDistance(columnTile,guardTile)<=2;
    }
    bool StrategistJourney::CanCaptureDepotColumn() const
    {
        const auto& column=world.armies[4];
        const auto& guard=world.armies[3];
        if(column.troops<=0 || column.tile==goal ||
            DepotGuardProtects(column.tile,guard.tile,guard.troops,chain.disordered[3])) return false;
        for(int officer=0;officer<3;++officer)
        {
            const auto& unit=world.armies[officer];
            if(CanOccupyObjective(unit) && !chain.disordered[officer] && unit.tile==column.tile+1)
                return true;
        }
        return false;
    }
    void StrategistJourney::AdvanceDepotColumn()
    {
        if(DepotMovesIn()!=1 || !TacticChain::Living(world,4)) return;
        auto& column=world.armies[4];
        const int next=column.tile+1; // The published east road runs straight to the exit.
        if(column.tile==goal) return;
        if(!TacticChain::Free(world,next))
        {
            if(intelligence[0].visible[column.tile]) Report(U"荷駄隊が行く手を阻まれて止まった。護衛を崩せば捕らえられる。");
            return;
        }
        column.tile=column.target=next;
        ++world.revision;
        if(intelligence[0].visible[next]) Report(U"董卓軍の荷駄隊が東へ進んだ。撤収口までに捕らえよう。");
    }
    StrategistJourney::YangrenEnemies StrategistJourney::ReadYangrenEnemies() const
    {
        if(!battleReview.yangren.tracked) return {};
        return {{{world.armies[3].tile,world.armies[3].troops,chain.disordered[3]},
                 {world.armies[4].tile,world.armies[4].troops,chain.disordered[4]}}};
    }
    int StrategistJourney::SunJianBlockers(const YangrenEnemies& enemies) const
    {
        if(!TacticChain::Living(world,AlliedArmy) || SunJianAtRally()) return 0;
        int mask=0;
        for(int i=0;i<2;++i)
            if(enemies[i].troops>0 && world.MapDistance(enemies[i].tile,world.armies[AlliedArmy].tile)<=1)
                mask|=1<<i;
        return mask;
    }
    void StrategistJourney::RecordYangrenAction(int officer,int enemy,const YangrenEnemies& before,
        const YangrenEnemies& after,bool lure)
    {
        if(enemy<3 || enemy>4) return;
        auto& review=battleReview.yangren;
        const int remaining=SunJianBlockers(after);
        if(remaining) review.pendingOfficer=-1;
        else if(review.roadOfficer<0 && (review.blockers & SunJianBlockers(before) & (1<<(enemy-3))))
            review.pendingOfficer=officer;

        if(enemy!=3 || review.counter!=YangrenCounter::None || before[0].troops<=0) return;
        auto counter=YangrenCounter::None;
        if(after[0].troops<=0)
            counter=YangrenCounter::Defeated;
        else if(world.tiles[before[0].tile].terrain==Terrain::Plain)
        {
            if(lure && world.tiles[after[0].tile].terrain==Terrain::Forest)
                counter=YangrenCounter::ForestLure;
            else if(!before[0].disordered && after[0].disordered)
                counter=YangrenCounter::Disrupted;
        }
        if(counter!=YangrenCounter::None)
        {
            review.counter=counter;
            review.cavalryOfficer=officer;
        }
    }
    void StrategistJourney::RecordYangrenChain(YangrenEnemies before,const ChainResult& result)
    {
        for(const auto& event:result.events)
        {
            if(!event.success || event.enemy<3 || event.enemy>4) continue;
            auto after=before;
            for(const auto& unit:event.changes)
                if(unit.army>=3 && unit.army<=4)
                    after[unit.army-3]={unit.tile,unit.troops,unit.disordered};
            RecordYangrenAction(event.army,event.enemy,before,after,event.tactic==ChainTactic::Lure);
            before=after;
        }
    }
    bool StrategistJourney::StrikeInBattle(int army,int enemy)
    {
        const auto before=ReadYangrenEnemies();
        const int portBefore=PortBlockers();
        if(!chain.Strike(world,intelligence[0],army,enemy,message,campaignFlow)) return false;
        if(battleReview.yangren.tracked) RecordYangrenAction(army,enemy,before,ReadYangrenEnemies(),false);
        if(IsPortAssault()) RecordPortClearance(army,enemy,portBefore,PortBlockers());
        intelligence[0].RecordAttackResult(world,enemy);
        RecordBattleMomentumAttack(*this,army,enemy);
        if(HasYangrenStrategy() && battleReview.grand.yangren.counterOn) CheckYangrenCounter();
        return true;
    }
    void StrategistJourney::AdvanceSunJian()
    {
        if(!TacticChain::Living(world,AlliedArmy) || SunJianAtRally()) return;
        auto& ally=world.armies[AlliedArmy];
        // His own column advances on the southern road. An enemy in contact
        // must be fought before marching, and allies can free a blocked path.
        auto& review=battleReview.yangren;
        if(intelligence[0].EnemyNear(world,ally.tile,1))
        {
            if(review.tracked && review.roadOfficer<0)
            {
                // A living adjacent enemy is always in the allied column's sight.
                review.blockers=SunJianBlockers(ReadYangrenEnemies());
                review.wasBlocked=true;
                review.pendingOfficer=-1;
            }
            return;
        }
        if(chain.disordered[AlliedArmy]) return;
        auto observed=std::make_unique<Campaign>(world);
        for(auto& unit:observed->armies) if(unit.faction!=0) unit.troops=0;
        for(const auto& contact:intelligence[0].contacts)
            if(contact.current) observed->armies[contact.id]=contact.observed;
        const int next=JourneyAdvanceStep(*observed,ally.tile,YangrenRally,true,goal);
        if(next==ally.tile || !TacticChain::Free(world,next)) return;
        ally.tile=ally.target=next;
        ++world.revision;
        if(review.pendingOfficer>=0)
        {
            review.roadOfficer=review.pendingOfficer;
            review.pendingOfficer=-1;
            Report(U"孫堅「"+world.generals[review.roadOfficer].name+U"が道を空けた！ 全隊、俺に続け！」");
        }
        review.blockers=0;
        RefreshIntelligence();
        if(SunJianAtRally()) Report(U"孫堅「辻の南は押さえた！ 軍師、あとはお前たちの旗だ！」");
    }
	void StrategistJourney::SetupBattlefield()
	{
		for (auto& tile : world.tiles)
			tile = {Terrain::Sea, -1};
		for (int y = 1; y < Rows - 1; ++y)
			for (int x = 1; x < Columns - 1; ++x)
			{
                const int tile=Campaign::At(x,y);
                world.tiles[tile] = {PlanningTerrain(tile), x <= 9 ? 0 : 1};
			}
        world.cities[0].tile = mission == 2 ? Campaign::At(2, 6) : Campaign::At(2, 10);
	}
	bool StrategistJourney::Hold(int army)
	{
		if (stage != JourneyStage::Battle || army < 0 || army >= 3 || !TacticChain::Living(world, army) ||
		    chain.spent[army])
			return false;
		auto& unit = world.armies[army];
		chain.spent[army] = chain.moved[army] = guarding[army] = true;
		chain.concealed[army] = false;
		unit.stance = battle::Stance::Guard;
		++world.revision;
        RecordAssignment(army);
		Report(world.generals[army].name + U"隊が固守。今の攻撃を使い、次の交戦で被害を抑える。");
		RefreshIntelligence();
		return true;
	}
	bool StrategistJourney::PositionSecured(int tile) const
	{
		bool occupied = false;
		bool braced = false;
		for (int i = 0; i < 3; ++i)
			if (world.armies[i].tile == tile && CanOccupyObjective(world.armies[i]))
			{
				occupied = true;
				braced = guarding[i] && world.armies[i].troops >= 500 && world.armies[i].morale >= 40;
			}
		if (!occupied)
			return false;
		int adjacentEnemies = 0;
		for (const auto& army : world.armies)
            if (army.troops > 0 && (!(HasGrandStrategy() || HasYangrenStrategy() || HasCoalitionBattle() || HasXuzhou() || SouthernCampaign()) || CanOccupyObjective(army)) && world.Hostile(world.player, army.faction) &&
			    world.MapDistance(army.tile, tile) <= 1)
				++adjacentEnemies;
		return adjacentEnemies == 0 ||
		       (Definition().kind == JourneyObjective::HoldPositions && braced && adjacentEnemies == 1);
	}
	std::u32string StrategistJourney::ObjectiveProgress() const
	{
        if(SouthernCampaign()) {
            if(mission==ChibiMission && battleReview.grand.openedOn) return U"火計成功！ 北東の旗艦を確保する";
            if(mission==ChangbanMission && battleReview.grand.openedOn) return U"あと１指揮、西詰を守り切る";
            return Definition().objective;
        }
        if(HasXuzhou()) return stage==JourneyStage::Battle ? XuzhouReliefAdvice(*this):won ? U"田楷の援軍が郯城へ到着した":Definition().objective;
		if (IsRescue())
		{
			if (stage != JourneyStage::Battle) return history[0].rescued ? U"季安の避難車を送り届けた" : U"避難車の護送は未達";
			return std::u32string(ConvoyPlan(convoyRoute).name)+U" / 季安の避難車 " + Number(convoyStep) + U" / "+Number(static_cast<int>(ConvoyPath().size())-1)+U"区間・護衛兵 " + Number(world.armies[ConvoyArmy].troops) + U"。敵将を倒しても護送は続く";
		}
		if (Definition().kind == JourneyObjective::Escort)
		{
			if (stage != JourneyStage::Battle)
				return U"回収した積荷 " + Number(recoveredCargo);
			return U"糧車 " + Number(convoyStep) + U" / 6区間・積荷 " +
			       Number(world.armies[ConvoyArmy].cargoFood) + U" / 1,200";
		}
        if(HasSunJian())
        {
            const bool blocked=TacticChain::Living(world,AlliedArmy) &&
                intelligence[0].EnemyNear(world,world.armies[AlliedArmy].tile,1);
            return U"陽人の辻を確保 / 孫堅隊 "+std::u32string(SunJianAtRally() ? U"合流地点に到着":
                blocked ? U"南道で交戦中。隣接する敵を退けると進軍を再開":U"南から進軍中");
        }
        if(depotInterception && stage==JourneyStage::Battle)
            return U"荷駄隊を捕らえよ ／ "+Number(DepotMovesIn())+U"指揮後に次の移動";
        if(mission==LuoyangMission) return Definition().objective;
        if(mission==YellowTurbanMission) return Definition().objective;
        if(Definition().kind==JourneyObjective::CaptureCamp) return U"指揮所へ一隊を入れ、隣接する敵を退けて占領。護送・残敵掃討は不要";
		if (Definition().kind == JourneyObjective::HoldPositions)
			return U"二拠点の維持 " + Number(heldTurns) + U" / "+Number(RequiredHoldTurns())+U"指揮・Gで固守：隣接敵１隊まで維持";
		return U"先鋒の兵450以下・士気30以下、または出口を確保";
	}
	void StrategistJourney::AdvanceObjective()
	{
		RecordDefenseChecks();
		if (Definition().kind == JourneyObjective::HoldPositions)
		{
			const int before = heldTurns;
			heldTurns = PositionSecured(goal) && PositionSecured(Definition().secondGoal) ? heldTurns + 1 : 0;
			if (before != heldTurns)
				Report(heldTurns > 0 ? U"二つの烽火を維持した。連続して守り切ろう。"
				                     : U"烽火の守りが崩れた。両拠点を取り戻すまで維持は数え直し。");
		}
		if (!HasConvoy() || !TacticChain::Living(world, ConvoyArmy) ||
		    convoyStep+1 >= static_cast<int>(ConvoyPath().size()))
			return;
		auto& cart = world.armies[ConvoyArmy];
		const int next = ConvoyPath()[convoyStep+1];
		if (intelligence[0].EnemyNear(world, next, 1))
		{
            ++battleReview.enemyStops;
			Report(IsRescue() ? U"避難車が停止。前路に敵がいる。追う隊と車を守る隊を分けよう。" : U"糧車が停止。前路の敵を押し返すか、引きつけて道を空けよう。");
			return;
		}
		if (!TacticChain::Free(world, next))
		{
            ++battleReview.trafficStops;
			Report(IsRescue() ? U"避難車の道が塞がれている。味方も車道を空けよう。" : U"糧車の道が塞がれている。護衛の隊も進路を空ける必要がある。");
			return;
		}
		cart.tile = cart.target = next;
		++convoyStep;
		++world.revision;
		Report(IsRescue() ? U"季安の避難車が１区間進んだ。護送完了まで、前路と後ろを見届けよう。" : U"糧車が１区間進んだ。先鋒への追撃と護衛の配分を見直そう。");
	}
	void StrategistJourney::Evaluate()
	{
		if (stage != JourneyStage::Battle)
			return;
        if(IsPortAssault()) ExpirePortOpening();
        if(mission==YellowTurbanMission && battleReview.guangzong.tracked) CheckGuangzong();
        const int mainForce=world.armies[0].troops+world.armies[1].troops+world.armies[2].troops;
		if (mainForce<=0 || (mainForce<1800 && !(campaignFlow && grandCampaign)))
		{
			Finish(false,mainForce<=0 ? U"主力の旗がすべて崩れ、指揮を続けられなくなった。戻れた兵と物資を記録し、次の局面へ向かう。":
                U"主力の兵が1,800を下回った。任務を中止して撤退した。");
			return;
		}
		const auto kind = Definition().kind;
        if(HasSunJian() && !TacticChain::Living(world,AlliedArmy))
        {
            Finish(false,U"孫堅隊が崩れ、合流できなかった。南へ援護を回す時機を見直そう。");
            return;
        }
		if (HasConvoy())
		{
			const auto& cart = world.armies[ConvoyArmy];
			if (cart.troops <= 0 || (!IsRescue() && cart.cargoFood < Definition().requiredProgress))
			{
				Finish(false, IsRescue() ? U"避難車の護衛が壊滅し、送り届ける約束を果たせなかった。敵将への追撃と、車を守る配置を見直そう。"
				       : U"糧車の護衛または必要な積荷を失った。主力の追撃より護衛を優先する場面を見直そう。");
				return;
			}
			if (cart.tile == goal)
			{
				Finish(true, IsRescue() ? U"季安の避難車が東の出口へ到着。敵を倒すだけでなく、送り届ける約束を果たした。"
				                      : U"糧車が東端へ到着。守り抜いた実際の積荷と生存兵が次の軍議へ戻る。");
				return;
			}
		}
        else if(depotInterception)
        {
            if(CanCaptureDepotColumn())
            {
                Finish(true,U"護衛の列が割れた。荷駄隊を捕らえ、兵糧1,000を持ち帰った。");
                return;
            }
            if(!TacticChain::Living(world,4) || world.armies[4].tile==goal)
            {
                Finish(false,TacticChain::Living(world,4) ? U"荷駄隊が撤収口へ逃れた。東へ先回りする隊を残そう。":
                    U"交戦で荷駄隊が潰れ、兵糧を回収できなかった。次は車を攻撃せず、護衛を崩そう。");
                return;
            }
        }
        else if(HasLuoyangColumn(*this))
        {
            const bool opened=world.tiles[goal].owner==0;
            const int result=CheckLuoyangColumn(*this);
            if(!opened && world.tiles[goal].owner==0) Report(U"南門が開いた！ 孫堅「その旗を下ろすな、今から本隊を通す！」門前を保ち、入城列の前路を守ろう。");
            if(result<0) { Finish(false,U"孫堅の入城列が崩れた。門を開くだけでなく、本隊の前路を守る必要があった。");return; }
            else if(result>0) { Finish(true,U"南門を開き、門前を維持して孫堅本隊を都へ通した。敵の後衛が退き、義勇軍の旗に入城の合図が返る。");return; }
        }
        else if(kind==JourneyObjective::CaptureCamp)
        {
            if(HasGrandBattle())
            {
                CheckGrandBattle();
                if(stage!=JourneyStage::Battle) return;
            }
            else if(PositionSecured(goal) && (!HasSunJian() || SunJianAtRally()))
            {
                world.tiles[goal].owner=world.player;++world.revision;
                if(IsPortAssault()) RecordPortCapture();
                auto& guangzong=battleReview.guangzong;
                if(mission==YellowTurbanMission && guangzong.tracked)
                    guangzong.swift=GuangzongCommandsLeft()>0;
                Finish(true,HasSunJian() ? U"陽人の辻を確保し、南から来た孫堅と合流した。":
                    mission==LuoyangMission ? (luoyangPlan==LuoyangPlan::WesternDepot ?
                        U"荷駄陣を確保。兵糧1,000を持ち帰り、義勇軍の蓄えに加えた。":U"南門前を確保し、孫堅本隊へ入城の合図を送った。"):
                    mission==CoalitionMission ? U"董卓軍の前哨を占領。曹操の先行隊に渡河の合図を送った。":
                    mission==YellowTurbanMission ? (guangzong.swift ?
                        U"黄巾の南翼が戻る前に、前陣を取った。鄒靖の官軍が前へ出る。":
                        U"黄巾の前陣を占領。官軍が前へ出る道を開いた。"):
                    U"河港の指揮所を占領。敵の連絡路が断たれ、義勇軍は官軍の共同作戦へ合流する。残敵を追う必要はない。");
                return;
            }
        }
		else if (kind == JourneyObjective::HoldPositions)
		{
			if (heldTurns >= RequiredHoldTurns())
			{
				Finish(true, mission==CoalitionMission ? U"街道の烽火を二つとも維持。張邈の使者と住民が通れる道を守った。":
                    campaignFlow ? U"両翼の烽火を守り、本隊の包囲が完成。主人公の采配が決戦を動かし、義勇軍の正式な軍師として迎えられた。":U"二つの烽火を３指揮守り抜いた。守備と支援の配分で本隊の退路をつないだ。");
				return;
			}
		}
		else
		{
			if (world.armies[3].troops <= 450 || world.armies[3].morale <= 30)
			{
				Finish(true, U"敵の先鋒が崩れ、退路を確保した。生存兵と携行糧が野営地へ戻る。");
				return;
			}
			if (PositionSecured(goal))
			{
				Finish(true, U"別路から退路の出口を確保した。撃破だけに頼らず道を開いた。");
				return;
			}
		}
		if (turn > TurnBudget())
			Finish(false, U"任務の期限を超過。長い連鎖を待つか、目的へ急ぐかを見直そう。");
	}
} // namespace frontline
