#include "StrategistJourney.hpp"
#include "JourneyEpisode.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyCouncil.hpp"
#include "JourneyBattleMomentum.hpp"
#include <memory>

namespace frontline
{
	bool StrategistJourney::OnMap(int tile)
	{
		return Campaign::Valid(tile) && tile % Width < Columns && tile / Width < Rows;
	}
	const char32_t* StrategistJourney::EnemyName(int policy)
	{
		const char32_t* names[] = {U"追撃を好む敵", U"誘いに乗らない敵", U"森林を探る敵"};
		return names[std::clamp(policy, 0, 2)];
	}
	const char32_t* StrategistJourney::MissionName() const
	{
        if(HasXuzhou() || SouthernCampaign()) return Definition().title;
        if(HasCoalitionBattle()) return coalitionPlan==CoalitionPlan::Protect ? U"曹操と援軍を西岸へ連れ帰れ":U"曹操と渡河し、徐栄軍を崩せ";
		if(HasYangrenStrategy()) return U"孫堅を守り、騎兵の反撃を退けろ";
		if(PlansGrandBattle()) return HasSunJian() ? U"陽人大決戦 ／ 孫堅本隊と敵本陣を突け":U"広宗大決戦 ／ 官軍全軍の総攻撃";
		return Definition().title;
	}
	void StrategistJourney::Report(const std::u32string& text)
	{
		reports.push_back({world.day, text});
		message = text;
	}
	void StrategistJourney::Reset()
	{
		world = Campaign{};
		world.hexMap = true;
		world.tileRegion.fill(-1);
		for (auto& tile : world.tiles)
			tile = {Terrain::Sea, -1};
		for (int y = 1; y < Rows - 1; ++y)
			for (int x = 1; x < Columns - 1; ++x)
			{
				auto& tile = world.tiles[Campaign::At(x, y)];
				tile = {Terrain::Plain, x <= 9 ? 0 : 1};
				if (y >= 5 && y <= 9 && x >= 5 && x <= 10)
					tile.terrain = Terrain::Forest;
				if (y == 2 && x >= 8)
					tile.terrain = Terrain::Mountain;
			}
		world.cities = {{U"義勇軍の野営地", Campaign::At(2, 10), 0, 6000, 18000, 900},
		                {U"敵の集結地", Campaign::At(14, 3), 1, 2000, 30000, 1000}};
		world.cities[0].logistics = world.cities[1].logistics = 80;
		const char32_t* names[] = {U"劉備", U"関羽", U"張飛", U"黄巾の先鋒", U"黄巾の別働隊"};
		for (int i = 0; i < 5; ++i)
		{
			General general;
			general.name = names[i];
			general.faction = i < 3 ? 0 : 1;
			general.home = i < 3 ? 0 : 1;
			general.leadership = i == 0 ? 75 : i == 1 ? 90 : i == 2 ? 92 : 65;
			general.trait = i == 0 ? Trait::Guardian : Trait::Valiant;
			general.tactic = i == 0 ? Tactic::Rally : i == 1 ? Tactic::Ambush : Tactic::Charge;
			world.generals.push_back(general);
		}
		world.bonds = {{0, 1, 40}, {0, 2, 40}, {1, 2, 40}};
		stage = JourneyStage::Encounter;
		mission = trust = bestChain = preparation = deployed = casualties = survivors = 0;
        officerTrust={};assignments={};difficulty=JourneyDifficulty::Standard;campaignFlow=grandCampaign=grandStrategyCampaign=shortPrelude=yangrenStrategyCampaign=coalitionBattleCampaign=false;reserveFood=0;
		turn = 1;
		heldTurns = convoyStep = convoyEscort = recoveredCargo = 0;
		guarding = {};
		defenseChecks = {};
		enemyPolicy = 0;
		won = reinforced = false;
		withdrawn = false; promise = JourneyPromise::OpenRoad; history = {}; patrons = {}; chapterStart=0;
        coalitionPlan=CoalitionPlan::None;
        luoyangPlan=LuoyangPlan::None;
        depotInterception=false;
        legacyBattlefield=false;
        convoyRoute=JourneyConvoyRoute::Road;battleReview={};retryRelief.reset();retryDefense.reset();
		goal = Campaign::At(12, 10);
		lastChain = {};
		reports.clear();
		for (auto& known : intelligence)
			known.Reset(world);
		chain.Reset(world);
		Report(U"184年、黄巾の乱。名もなき軍師は、逃げる民と義勇軍に出会う。局地戦と会話は創作。");
	}
	void StrategistJourney::Meet()
	{
		if (stage != JourneyStage::Encounter)
			return;
		stage = JourneyStage::Preparation;
		Report(U"劉備から退路の確保を任された。兵を集め、伏兵と突破の段取りを決めよう。");
	}
	bool StrategistJourney::Reinforce()
	{
		auto& camp = world.cities[0];
		if (stage != JourneyStage::Preparation || reinforced || camp.gold < 250 || camp.food < 500)
			return false;
		camp.gold -= 250;
		camp.food -= 500;
		camp.troops += 1200;
		reinforced = true;
		Report(U"軍資金250・兵糧500を使い、義勇兵1,200を集めた。今回はこれ以上募れない。");
		return true;
	}
	bool StrategistJourney::CanPrepare(int choice) const
	{
		if (stage != JourneyStage::Preparation || choice < 0 || choice > 1 || world.cities.empty())
			return false;
		for(int i=0;i<3;++i) if(!AssignmentProblem(i,assignments[i].tile,assignments[i].duty).empty()) return false;
		const auto cost = PreparationCosts(choice);
		const auto& camp = world.cities[0];
		return camp.food >= cost.TotalFood() && camp.gold >= cost.gold && camp.troops >= cost.MinimumTroops();
	}
	bool StrategistJourney::Prepare(int choice, int policy)
	{
		if (stage != JourneyStage::Preparation || choice < 0 || choice > 1 || policy < 0 || policy > 2)
			return false;
		auto& camp = world.cities[0];
		const bool escort = HasConvoy();
		const auto cost = PreparationCosts(choice);
		const int food = cost.food, gold = cost.gold, cargo = cost.cargo;
		if (!CanPrepare(choice))
		{
			message = U"兵・兵糧・軍資金が不足。募兵か準備方針を見直そう。";
			return false;
		}
        world.generals.resize(5);
        world.bonds.erase(std::remove_if(world.bonds.begin(),world.bonds.end(),[](const auto& bond)
            { return bond.a>=5 || bond.b>=5; }),world.bonds.end());
		convoyEscort = cost.escort;
        depotInterception=HasDepotInterception();
		SetupBattlefield();
		camp.food -= food + cargo;
		camp.gold -= gold;
		deployed = std::min(4200, camp.troops - 1000 - convoyEscort);
		camp.troops -= deployed + convoyEscort;
		preparation = choice;
		enemyPolicy = policy;
		turn = 1;
		won = false;
		withdrawn = false;
		survivors = casualties = 0;
		lastChain = {};
		heldTurns = convoyStep = recoveredCargo = 0;
        const auto councilAim=battleReview.campaign.aim;
        battleReview={};battleReview.campaign.aim=councilAim;battleReview.preparationTracked=campaignFlow;battleReview.reliefTracked=campaignFlow;retryRelief.reset();retryDefense.reset();
        battleReview.yangren.tracked=HasSunJian();
        battleReview.guangzong.tracked=campaignFlow && mission==YellowTurbanMission;
        for(auto& a:assignments) a.completed=false;
		guarding = {};
		defenseChecks = {};
		goal = IsRescue() ? Campaign::At(12, 11) : Definition().goal;
        reserveFood=campaignFlow && choice==1 ? 1800:0;
        const auto starts=PreparationPositions(choice);
		world.armies.clear();
		if(campaignFlow)
        {
            const char32_t* fronts[]={U"黄巾の先鋒",U"河港の守備隊",U"黄巾の牽制隊",U"黄巾の前陣守備隊",U"董卓軍の前衛"};
            const char32_t* reserves[]={U"黄巾の後詰",U"河港の反撃隊",U"黄巾の主攻隊",U"黄巾の南翼",U"董卓軍の別働隊"};
            world.generals[3].name=fronts[std::clamp(mission,0,CoalitionMission)];
            world.generals[4].name=reserves[std::clamp(mission,0,CoalitionMission)];
            auto& commander=world.generals[3];
            commander.trait=Trait::Valiant;
            commander.tactic=Tactic::Charge;
            commander.leadership=65;
            if(mission==LuoyangMission)
            {
                commander.name=luoyangPlan==LuoyangPlan::WesternDepot ? U"董卓軍の荷駄守備":U"董卓軍の南門後衛";
                world.generals[4].name=depotInterception ? U"董卓軍の荷駄隊":U"董卓軍の退却隊";
            }
            if(mission==YellowTurbanMission)
            {
                commander.name=EpisodeSpeakerName(ZhangLiang);
                commander.trait=Trait::Resolute;
                commander.tactic=Tactic::Rally;
            }
            if(HasSunJian())
            {
                commander.name=EpisodeSpeakerName(LuBu);
                commander.trait=Trait::CavalryExpert;
                commander.tactic=Tactic::MountedCharge;
                commander.leadership=88;
                world.generals[4].name=U"胡軫の別働隊";
            }
        }
		for (int i = 0; i < 5; ++i)
		{
			Army army;
			army.general = i;
			army.faction = i < 3 ? 0 : 1;
			army.tile = army.target = i<3 ? starts[i]:Definition().positions[i];
            if(i==4 && battleReview.guangzong.tracked) army.tile=army.target=GuangzongReserve;
			if (i == 4 && policy == 2 && mission < 2)
				army.tile = army.target = mission == 1 ? Campaign::At(12, 8) : Campaign::At(7, 11);
			army.troops = i < 3 ? deployed / 3 + (i < deployed % 3 ? 1 : 0) : i == 3 ? 1800 : 1300;
            if(i==3 && battleReview.guangzong.tracked) army.troops=1450;
			if(i>=3) army.troops=army.troops*CombatSettings(difficulty).enemyPercent/100;
			army.food = i < 3 ? (food - (escort ? 900 : 0) - reserveFood) / 3 : 3000;
			army.morale = i<3 ? PreparationMorale(choice,i):90;
			army.stance = i >= 3 && policy == 1 ? battle::Stance::Guard : battle::Stance::Balanced;
			army.scouting = i == 4 && policy == 2;
            if(HasSunJian() && i==3)
            {
                army.arm=Arm::Cavalry;
                army.stance=battle::Stance::Balanced;
                army.troops=1500*CombatSettings(difficulty).enemyPercent/100;
            }
            if(depotInterception && i==4)
            {
                army.arm=Arm::Transport;
                army.stance=battle::Stance::Balanced;
                army.troops=850;
            }
			world.armies.push_back(army);
		}
		if (escort)
		{
			if (world.generals.size() < 6)
			{
				General carrier;
				carrier.name = U"糧秣係";
				carrier.faction = 0;
				carrier.home = 0;
				carrier.trait = Trait::Quartermaster;
				world.generals.push_back(carrier);
			}
			world.generals[ConvoyArmy].name = IsRescue() ? U"季安の避難車" : history[0].rescued ? U"季安の糧車" : U"糧秣係";
			Army cart;
			cart.general = ConvoyArmy;
			cart.faction = 0;
			cart.arm = Arm::Transport;
			cart.tile = cart.target = Campaign::At(6, 11);
			cart.troops = convoyEscort;
			cart.food = 900;
			cart.cargoFood = cargo;
			world.armies.push_back(cart);
		}
        if(HasSunJian())
        {
            General general;
            general.name=EpisodeSpeakerName(SunJian);
            general.leadership=88;
            general.trait=Trait::Valiant;
            if(world.generals.size()==AlliedArmy) world.generals.push_back(general);
            else world.generals[AlliedArmy]=general;
            Army ally;
            ally.general=AlliedArmy;
            ally.tile=ally.target=SunJianStart(HasCoalitionGuide());
            ally.troops=1300;ally.food=3000;
            world.armies.push_back(ally);
        }
		PrepareGrandBattle();
        PrepareLuoyangColumn(*this);
        ApplyCouncilDeployment(*this);
        PrepareBattleMomentum(*this);
        battleReview.strategyConsequences=campaignFlow && mission==YellowTurbanMission && battleReview.grand.ordersEnabled;
		stage = JourneyStage::Battle;
		chain.Reset(world);
		if (choice == 0)
        {
            const bool armed=chain.ArmAmbush(world,1,message);
            if(campaignFlow && armed) chain.moved[1]=false; // Paid preparation happened before the first command.
        }
		for (auto& known : intelligence)
			known.Reset(world);
		RefreshIntelligence();
        for(int i=0;i<3;++i) RecordAssignment(i);
		Report(mission > 0 ? Definition().briefing
		       : choice == 0
		           ? (chain.concealed[1]
		                  ? U"関羽隊が森林で伏兵を準備。劉備の誘導 → 関羽の伏兵 → 張飛の突破を狙える。"
		                  : U"敵の斥候が接近し、伏兵を見破った。斥候を退けるか、別の森林へ配置し直そう。")
		           : U"多めの兵糧で出陣。関羽を選び「伏兵準備」をすれば連鎖を組める。");
        if(campaignFlow) Report(choice==0 ? (chain.concealed[1] ? U"先遣伏兵：関羽は指定した近距離の森林で準備済み。初手の移動・戦法は残る。動けば隠蔽は解除。":U"先遣伏兵が露見。敵の接近・斥候への対処を優先しよう。追加の予備糧はない。") : U"陣中補給：予備糧1,800を確保。戦闘中の「全軍へ補給」で主力の糧と士気を一度だけ回復。戦法を使った後の立て直しにも使える。");
		if (IsRescue())
			Report(U"季安の避難車を東の出口へ護送する。先鋒を崩すだけでは終わらない。車の道を空け、追撃と護衛を分担しよう。");
		return true;
	}
	void StrategistJourney::RefreshIntelligence()
	{
		intelligence[0].Observe(world, 0);
		auto view = std::make_unique<Campaign>(world);
		// Concealment changes what the opponent sees, not physical collision or damage.
		for (int i = 0; i < 3 && i < static_cast<int>(view->armies.size()); ++i)
		{
			if (!chain.concealed[i])
				continue;
			bool exposed = false;
			for (int enemy = 3; enemy < static_cast<int>(world.armies.size()); ++enemy)
				if (TacticChain::Living(world, enemy) &&
				    world.Hostile(world.armies[i].faction, world.armies[enemy].faction) &&
				    world.MapDistance(world.armies[i].tile, world.armies[enemy].tile) <=
				        (world.armies[enemy].scouting ? 3 : 1) &&
				    world.ClearShot(world.armies[enemy].tile, world.armies[i].tile))
					exposed = true;
			if (!exposed)
				view->armies[i].troops = 0;
		}
		intelligence[1].Observe(*view, 1);
		for (int i = 0; i < 3 && i < static_cast<int>(world.armies.size()); ++i)
		{
			const auto* contact = intelligence[1].Find(i);
			if (chain.concealed[i] && contact && contact->current)
			{
				chain.concealed[i] = false;
				Report(world.generals[i].name + U"隊の伏兵が見破られた。敵の接近と索敵に注意。");
			}
		}
	}
	bool StrategistJourney::Move(int army, int tile)
	{
		if (stage != JourneyStage::Battle || !OnMap(tile))
			return false;
		const int from=TacticChain::Living(world,army) ? world.armies[army].tile:-1;
		const bool result = chain.Move(world, intelligence[0], army, tile, message);
		if (result)
		{
            RecordBattleMove(army,from,tile);
			RefreshIntelligence();
			Evaluate();
		}
		return result;
	}
	bool StrategistJourney::Ambush(int army)
	{
		if (stage != JourneyStage::Battle)
			return false;
		const bool result = chain.ArmAmbush(world, army, message);
		if (result)
        { RecordAssignment(army);RefreshIntelligence(); }
		return result;
	}
	bool StrategistJourney::Strike(int army, int enemy)
	{
		if (stage != JourneyStage::Battle)
			return false;
		const bool result = StrikeInBattle(army, enemy);
		if (result)
		{
			RefreshIntelligence();
			Evaluate();
		}
		return result;
	}
	ChainResult StrategistJourney::Preview(const std::vector<ChainOrder>& orders) const
	{
		return chain.Preview(world, intelligence[0], orders, campaignFlow);
	}
	ChainResult StrategistJourney::Execute(const std::vector<ChainOrder>& orders)
	{
		if (stage != JourneyStage::Battle)
			return {};
        std::array<int,3> before{};for(int i=0;i<3;++i) before[i]=world.armies[i].tile;
        const auto yangrenBefore=ReadYangrenEnemies();
        const int portBefore=PortBlockers();
		lastChain = chain.Execute(world, intelligence[0], orders, campaignFlow);
        if(battleReview.yangren.tracked) RecordYangrenChain(yangrenBefore,lastChain);
        if(IsPortAssault()) RecordPortChain(portBefore,lastChain);
        for(int i=0;i<3;++i) if(world.armies[i].tile!=before[i]) RecordBattleMove(i,before[i],world.armies[i].tile);
        RecordCooperation(lastChain);
        if(battleReview.preparationTracked)
        {
            if(battleReview.resupplyTurn>0) battleReview.postSupplySteps+=lastChain.completed;
            for(const auto& e:lastChain.events) if(preparation==0 && turn==1 && e.success && e.army==1 && e.tactic==ChainTactic::Ambush && e.setupPercent==125) ++battleReview.openingAmbushes;
        }
        ++battleReview.tacticAttempts;battleReview.tacticSteps+=lastChain.completed;
        battleReview.longestChain=std::max(battleReview.longestChain,lastChain.completed);
		bestChain = std::max(bestChain, lastChain.completed);
		for (const auto& event : lastChain.events)
			Report(event.reason);
		if (lastChain.events.empty())
			message = U"担当・戦法・対象を予約してから発動する。最大３手。";
        intelligence[0].RecordTacticResult(world,lastChain);
        RecordBattleMomentum(*this,lastChain);
		RefreshIntelligence();
		Evaluate();
		return lastChain;
	}
	void StrategistJourney::Finish(bool success, const char32_t* reason)
	{
        RecordCampaignDecision(*this,success);
        if(HasGrandBattle())
        {
            int remaining=0;
            for(int army=5;army<int(world.armies.size());++army)
                if(world.armies[army].faction==world.player) remaining+=world.armies[army].troops;
            battleReview.grand.alliedLosses=std::max(0,battleReview.grand.alliedStarted-remaining);
            if(HasCoalitionBattle())
            {
                battleReview.grand.coalition.caoReturned=world.armies[5].troops;
                battleReview.grand.coalition.reliefReturned=world.armies[6].troops;
            }
            if(battleReview.grand.ordersEnabled) battleReview.grand.leftReturned=world.armies[6].troops;
            if(battleReview.grand.yangren.active) battleReview.grand.yangren.mainReturned=world.armies[5].troops;
        }
		won = success;
		stage = JourneyStage::Debrief;
		survivors = 0;
		for (int i = 0; i < 3; ++i)
		{
			survivors += world.armies[i].troops;
			if (world.armies[i].troops > 0)
				world.cities[0].food += world.armies[i].food;
			world.armies[i].food = 0;
		}
		world.cities[0].troops += survivors;
		if (HasConvoy() && TacticChain::Living(world, ConvoyArmy))
		{
			auto& cart = world.armies[ConvoyArmy];
			recoveredCargo = cart.cargoFood;
			survivors += cart.troops;
			world.cities[0].troops += cart.troops;
			world.cities[0].food += cart.food + cart.cargoFood;
			cart.food = cart.cargoFood = 0;
		}
        world.cities[0].food+=reserveFood;reserveFood=0; // Unissued reserve remains ours, including withdrawal.
        if(success && mission==LuoyangMission && luoyangPlan==LuoyangPlan::WesternDepot)
            world.cities[0].food+=WesternDepotFood;
		casualties = deployed + convoyEscort - survivors;
        FinalizeRelief();
        if(IsPortAssault() && !success)
        {
            battleReview.port.clearedBy=-1;
            battleReview.port.clearedOn=0;
        }
        CompleteBattleReview(success);
		history[mission] = {true, success, withdrawn, success && IsRescue(), survivors, casualties};
        history[mission].review=battleReview;history[mission].route=convoyRoute;history[mission].assignments=assignments;history[mission].difficulty=difficulty;history[mission].campaignFlow=campaignFlow;
        CompleteBattleStory(success);
		if (success)
		{
			trust += 10;
			for (int i = 0; i < 3; ++i)
				for (int j = i + 1; j < 3; ++j)
					if (world.armies[i].troops > 0 && world.armies[j].troops > 0)
						world.ChangeBond(i, j, 3);
		}
		Report(reason);
	}
    bool StrategistJourney::CanBeginYellowTurban() const
    {
        return campaignFlow && stage==JourneyStage::Complete && mission==YellowTurbanMission-1 &&
            history[mission].completed;
    }
    bool StrategistJourney::CanBeginYangren() const
    {
        return campaignFlow && stage==JourneyStage::Complete && mission==CoalitionMission &&
            history[mission].completed;
    }
	bool StrategistJourney::Continue()
	{
		if(CanMarchSouth()) { MarchSouth();return true; }
        if(CanBeginXuzhou()) return BeginXuzhou();
		if(shortPrelude && CanJoinMainForce()) return JoinMainForce();
		if (!CanContinue())
			return false;
        retryDefense.reset();
        const bool beginYellowTurban=CanBeginYellowTurban();
        const bool beginYangren=CanBeginYangren();
		if (!beginYellowTurban && !beginYangren && mission>=YellowTurbanMission-1)
		{
			stage = JourneyStage::Complete;
            if(mission==CoalitionMission)
                Report(HasCoalitionBattle() ? U"汴水での采配と帰った兵を記録した。次は陽人へ向かい、孫堅軍に合流する。":U"酸棗で引き受けた任務を果たした。次は陽人へ向かい、孫堅軍に合流する。");
            else if(mission==YangrenMission)
                Report(U"陽人で孫堅と合流した。次は焼けた洛陽で引き受ける役目を決める。");
            else if(mission==LuoyangMission)
                Report(U"第二章 完。孫堅は焼け跡の残る洛陽へ入った。連合はほどけ、劉備は北へ。その先で、徐州から救援の使者が来る。");
            else if(mission==XuzhouMission)
                Report(U"第三章 完。徐州で選んだ戦い方を記録した。曹操は兗州の急変を受けて軍を返し、劉備には徐州に残る道が開ける。だが、次に守るべき土地は遠い。");
            else if(SouthernCampaign())
                Report(mission==XiapiMission ? U"下邳ののち劉備は曹操と決裂。離れた仲間を追い、袁紹の陣へ。":
                    mission==GuanduMission ? U"官渡で袁紹は敗れた。南に残った仲間を迎えに、汝南へ。":
                    mission==RunanMission ? U"汝南から荊州へ。劉表のもとで新野を守る日々が始まった。":mission==BowangMission ? U"博望坡の煙が消え、六年。荊州へ南下する曹操を前に、今度は民を連れて逃げる。":
                    mission==ChangbanMission ? U"長坂を越え、劉備は江夏へ。諸葛亮が孫権のもとへ渡る。次の戦場は、長江。":
                    U"赤壁の夜が明けた。曹操は北へ退き、孫権と劉備はそれぞれの明日へ。ここまでの采配を戦記に残した。");
            else if(mission==YellowTurbanMission)
                Report(U"第一章 完。広宗での役目を果たし、黄巾の戦いを終えた。");
            else Report(campaignFlow ? U"序章 完。退路、河港、決戦の両翼――三つの采配を経て、義勇軍の正式な軍師となった。":U"突破・護送・防衛の３戦を完了。仕官の選択と、その先の歴史戦役は今後つなぐ。");
		}
		else
		{
			++mission;turn=1;
            battleReview={};
            legacyBattlefield=false;
            if(campaignFlow) world.day+=beginYangren ? 365:mission==1 ? 7:21; // Montage without income or replenishment.
            convoyRoute=JourneyConvoyRoute::Road;assignments={};retryRelief.reset();retryDefense.reset();
			stage = JourneyStage::Preparation;
			reinforced = false;
			enemyPolicy = 1;
            if(beginYellowTurban)
            {
                goal=Definition().goal;
                Report(MusterCampaignSupport() ? U"第一章「黄巾の乱」。鄒靖の軍から最低限の兵と兵糧が届き、広宗の軍議を開いた。":
                    U"第一章「黄巾の乱」。劉備は鄒靖の軍に従い、義勇軍は広宗の前陣を攻める軍議を開いた。");
            }
            else if(beginYangren)
            {
                goal=Definition().goal;
                const bool supplied=MusterCampaignSupport();
                Report(std::u32string(U"陽人の山麓へ。南から進む孫堅と合流し、呂布の騎兵を峠で食い止める。")+
                    (supplied ? U" 孫堅軍の兵站役から、基本の出陣に必要な兵と糧が届いた。":U""));
            }
            else Report(campaignFlow ? U"戦役が次の局面へ進む。前戦の生存兵・糧・人物の信頼を持って、新しい役目へ。":U"前の戦果を受けて、新たな退路の確保を任された。残った兵・兵糧・信頼で次の軍議へ。");
		}
		return true;
	}
} // namespace frontline
