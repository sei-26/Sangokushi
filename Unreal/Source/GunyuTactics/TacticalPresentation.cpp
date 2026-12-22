#include "TacticalPresentation.h"
#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalOfficerReply.h"
#include "TacticalAmbushRead.h"
#include "JourneyBattlefield.hpp"
#include "JourneyCommitment.hpp"
#include "JourneyCampaignOverview.hpp"
#include <algorithm>
#include <memory>

using namespace frontline;

namespace
{
    FString CouncilDutyBadge(const StrategistJourney& Journey, int Officer)
    {
        const auto& Duty=Journey.assignments[Officer];
        if(Duty.duty==JourneyDuty::None) return TEXT("自由に指揮");
        if(Duty.duty==JourneyDuty::Ambush) return gunyuambush::Badge(Journey,Officer);
        if(Journey.Definition().kind==JourneyObjective::HoldPositions)
        {
            if(Duty.tile==Journey.goal) return TEXT("北の烽火を守る");
            if(Duty.tile==Journey.Definition().secondGoal) return TEXT("南の烽火を守る");
        }
        return TEXT("指定地点を守る");
    }
}

void ATacticalField::BuildPresentation()
{
    if (IsPlaying()) return; // Do not expose final soldiers or future outcomes during replay.
    const auto& J = State->Journey;
    auto& HUD = State->HUD;
    HUD = {};
    HUD.Mission=J.mission;
    HUD.bBattle = J.stage == JourneyStage::Battle;
    HUD.bGrandBattle=J.HasGrandBattle();
    HUD.bWon = J.won;
    HUD.bComplete = J.stage == JourneyStage::Complete;
    HUD.Selected = State->Selected;
    HUD.GoalTile = J.goal;
    HUD.SecondGoalTile = J.Definition().secondGoal;
    HUD.GoalLabel = J.SouthernCampaign() ? (J.mission==XiapiMission ? (J.PatronNow()==Patron::Cao ? TEXT("北の水門"):TEXT("西門")):
            J.mission==GuanduMission ? (J.PatronNow()==Patron::Yuan ? TEXT("烏巣"):TEXT("曹軍の糧道")):
            J.mission==RunanMission ? (J.PatronNow()==Patron::Yuan ? TEXT("北の谷"):TEXT("南の峠")):
            J.mission==BowangMission ? TEXT("林道の出口"):J.mission==ChangbanMission ? TEXT("当陽橋・西詰"):J.battleReview.grand.openedOn ? TEXT("曹軍の旗艦"):TEXT("火船の桟橋")):J.HasXuzhou() ? TEXT("徐州へ続く包囲の辻"):J.HasCoalitionBattle() ? (J.coalitionPlan==CoalitionPlan::Protect ? TEXT("西岸の帰還地点"):TEXT("曹操と合流する前陣")):
        J.depotInterception ? TEXT("東の撤収口"):
        J.mission==LuoyangMission ? (J.luoyangPlan==LuoyangPlan::WesternDepot ? TEXT("西の荷駄陣"):TEXT("洛陽の南門前")):
        J.HasSunJian() ? TEXT("陽人の辻"):J.mission==CoalitionMission && J.coalitionPlan==CoalitionPlan::Advance ? TEXT("董卓軍の前哨"):
        J.mission == YellowTurbanMission ? TEXT("黄巾の前陣"):J.mission == 0 ? TEXT("脱出地点") :
        J.Definition().kind==JourneyObjective::CaptureCamp ? TEXT("河港の指揮所"):J.mission == 1 ? TEXT("糧車の搬入先") : TEXT("北の烽火");
    HUD.SecondGoalLabel=J.HasSunJian() ? TEXT("孫堅と合流"):J.Definition().kind==JourneyObjective::HoldPositions ? TEXT("南の烽火"):HUD.GoalLabel;
    if(J.HasSunJian()) HUD.SecondGoalTile=YangrenRally;
    if(J.mission==YellowTurbanMission && J.battleReview.guangzong.tracked)
    {
        HUD.SecondGoalTile=GuangzongRoad;
        const auto& Review=J.battleReview.guangzong;
        HUD.SecondGoalLabel=Review.roadOfficer>=0 ? TEXT("民が避難した街道"):
            J.GuangzongCommandsLeft()>0 ? TEXT("街道を開く"):
            Review.alarmTurn ? TEXT("避難の機会を逸した街道"):TEXT("民の街道");
    }
    if(J.depotInterception && HUD.bBattle)
        if(const auto* Column=J.intelligence[0].Find(4);Column && Column->current)
        { HUD.SecondGoalTile=Column->observed.tile+1;HUD.SecondGoalLabel=TEXT("封鎖地点"); }
    if(J.SouthernCampaign())
    {
        HUD.SecondGoalTile=J.mission==ChibiMission && !J.battleReview.grand.openedOn ? J.Definition().secondGoal:-1;
        HUD.SecondGoalLabel=HUD.SecondGoalTile>=0 ? TEXT("曹軍の旗艦"):TEXT("");
    }
    else if(J.HasGrandBattle())
    {
        HUD.SecondGoalTile=J.HasXuzhou() ? XuzhouArrival:13+6*Width;
        HUD.SecondGoalLabel=J.HasXuzhou() ? TEXT("郯城への援軍到着点"):J.HasSunJian() ? TEXT("董卓軍の本陣"):TEXT("黄巾軍の本陣");
    }
    HUD.bHasResupplyPlan=J.campaignFlow && J.preparation==1;
    HUD.ResupplyLabel=J.CanResupply() ? TEXT("全軍へ補給  ／ 残り１回"):TEXT("予備糧なし ／ 補給できない");
    HUD.Difficulty=JourneyText(DifficultyName(J.difficulty));
    HUD.Title = FString::Printf(TEXT("%s  /  %s    更新 %d / %d"), *JourneyText(BattlefieldDefinition(J.Battlefield()).name), *JourneyText(J.MissionName()),FMath::Max(0,J.turn-1), J.TurnBudget());
    if(J.depotInterception)
        HUD.Title=FString::Printf(TEXT("洛陽西郊 ／ 荷駄隊を捕らえよ    更新 %d / %d"),FMath::Max(0,J.turn-1),J.TurnBudget());
    HUD.Objective = JourneyText(J.ObjectiveProgress());
    if(J.stage==JourneyStage::Battle && J.CurrentPledge()!=JourneyPledge::None)
    {
        const FString Main=J.HasConvoy() ? FString::Printf(TEXT("護送 %d/%d区間 / 護衛%d"),J.convoyStep,int(J.ConvoyPath().size())-1,J.world.armies[StrategistJourney::ConvoyArmy].troops)
            : J.Definition().kind==JourneyObjective::HoldPositions ? FString::Printf(TEXT("烽火の維持 %d/%d指揮"),J.heldTurns,J.RequiredHoldTurns())
            : JourneyText(J.ObjectiveProgress());
        HUD.Objective=Main+TEXT(" / ")+JourneyText(J.PledgeProgress());
    }
    HUD.Report = State->Report;
    BuildBattleWatchPresentation();
    HUD.WithdrawLabel = State->bConfirmWithdrawal ? TEXT("撤収を決める / 任務中止") : TEXT("深追いを止め、撤収する");
    HUD.NextLabel = HUD.bBattle ? (State->bConfirmEndTurn ? TEXT("予約を破棄して進める") : TEXT("次の指揮へ  /  Space"))
        : J.stage == JourneyStage::Debrief && J.won ? TEXT("戦果を引き継いで次へ") : TEXT("設定した任務から再開");
    BuildJourneyPresentation();
    BuildCampaignCouncil();
    HUD.bMomentumEnabled=State->Journey.battleReview.momentum.tracked;HUD.MomentumBroken=State->Journey.battleReview.momentum.broken;
    if(State->Journey.mission==CoalitionMission && HUD.Journey.bDebrief && State->Journey.CanContinue()) HUD.Journey.PrimaryLabel=TEXT("陽人の軍議へ ／ Enter");
    for(const auto& Chapter:ReadCampaignOverview(State->Journey))
    {
        FTacticalPresentation::FCampaignChapter P;P.Title=JourneyText(Chapter.title);P.Date=JourneyText(Chapter.date);P.Purpose=JourneyText(Chapter.purpose);
        P.Outcome=JourneyText(Chapter.outcome);P.Memory=JourneyText(Chapter.memory);P.bCurrent=Chapter.current;P.bCompleted=Chapter.completed;P.bWon=Chapter.won;HUD.CampaignChapters.Add(MoveTemp(P));
    }
    if (!HUD.bBattle)
    {
        HUD.Title = TEXT("群雄戦線  /  ") + JourneyText(J.MissionName());
        HUD.Objective = J.stage == JourneyStage::Debrief
            ? FString::Printf(TEXT("%s  帰還兵 %d / 損失 %d / 信頼 %d"), J.won ? TEXT("勝利") : J.withdrawn ? TEXT("任務中止・撤収") : TEXT("敗北"), J.survivors, J.casualties, J.trust)
            : J.stage == JourneyStage::Complete ? TEXT("突破・護送・防衛の３戦を完了") : JourneyText(J.ObjectiveBrief());
        if (HUD.bComplete && J.campaignFlow)
        {
            HUD.Title = J.SouthernCampaign() ? JourneyText(J.MissionName()):J.HasXuzhou() ? TEXT("徐州救援の記録"):J.mission==LuoyangMission ? TEXT("反董卓連合の記録"):J.HasSunJian() ? TEXT("陽人の戦いの記録"):J.mission==CoalitionMission ? (J.HasCoalitionBattle() ? TEXT("汴水の会戦の記録"):TEXT("酸棗の初戦の記録")):
                J.mission==YellowTurbanMission ? TEXT("黄巾の乱の記録"):TEXT("序章の記録");
            HUD.Objective = HUD.Journey.CampaignNext;
        }
        if (J.stage == JourneyStage::Encounter) HUD.Objective = TEXT("出会いから、任された一つの仕事へ");
        if (J.stage == JourneyStage::Preparation && J.IsRescue()) HUD.Objective = FString::Printf(TEXT("作戦の約束: 季安の避難車を東の出口へ護送 / 全軍更新%d回まで"),J.TurnBudget());
        State->Reachable.Reset();
        return;
    }
    const bool HasCouncilDuties=J.campaignFlow && std::any_of(J.assignments.begin(),J.assignments.end(),[](const auto& Duty) { return Duty.duty!=JourneyDuty::None; });
    for (int Id = 0; Id < 3; ++Id)
    {
        const auto& Unit = J.world.armies[Id];
        FOfficerPresentation Officer;
        Officer.Name = FString::Printf(TEXT("%d  %s"), Id + 1, *JourneyText(J.world.generals[Unit.general].name));
        Officer.Tactic = JourneyText(TacticChain::Name(State->SelectedTactics[Id]));
        Officer.bLiving = Unit.troops > 0;
        Officer.bSelected = Id == State->Selected;
        Officer.Tile = Unit.tile;
        Officer.Command=TEXT("命令待ち");
        if(bRealtimeCommand)
        {
            const auto Kind=State->Realtime.orders[Id].kind;
            Officer.Command=Kind==JourneyDirective::March ? TEXT("行軍指示") : Kind==JourneyDirective::Attack ? TEXT("攻撃指示") :
                Kind==JourneyDirective::Hold ? TEXT("固守指示") : Kind==JourneyDirective::Ambush ? TEXT("伏兵指示") : TEXT("命令待ち");
            if(State->OrderReads[Id].status==JourneyRouteStatus::NoRoute) Officer.Command=TEXT("進路待ち");
            if(State->OrderReads[Id].status==JourneyRouteStatus::LostTarget) Officer.Command=TEXT("再捕捉待ち");
        }
        Officer.Status = FString::Printf(TEXT("兵 %d  士気 %d\n%s / %s%s"), Unit.troops, Unit.morale,
            J.chain.moved[Id] ? TEXT("移動済") : TEXT("移動可"), J.chain.spent[Id] ? TEXT("行動済") : TEXT("行動可"), J.chain.concealed[Id] ? TEXT("\n潜伏中") : TEXT(""));
        for (const auto& Order : State->Orders)
            if (Order.army == Id)
            {
                Officer.Command=State->ChainSignal.Armed() ? TEXT("合図待ち") : TEXT("連鎖予約");
                Officer.Status += State->ChainSignal.Armed() ? (J.chain.concealed[Id] ? TEXT(" / 合図待ち") : TEXT("\n合図待ち")) :
                    J.chain.concealed[Id] ? TEXT(" / 予約済") : TEXT("\n戦法予約済");
                break;
            }
        if(J.assignments[Id].duty!=JourneyDuty::None)
        {
            Officer.Duty=J.assignments[Id].duty==JourneyDuty::Ambush ?
                gunyuambush::Advice(J,Id):JourneyText(J.AssignmentStatus(Id));
            if(J.assignments[Id].duty==JourneyDuty::Hold)
                Officer.Status+=J.assignments[Id].completed ? TEXT("\n守備○"):TEXT("\n守備未");
        }
        if(HasCouncilDuties)
        {
            Officer.DutyBadge=CouncilDutyBadge(J,Id);
            if(J.assignments[Id].duty!=JourneyDuty::None) Officer.DutyTile=J.assignments[Id].tile;
            Officer.Duty=Officer.Duty.IsEmpty() ? Officer.DutyBadge:Officer.DutyBadge+TEXT("\n")+Officer.Duty;
            Officer.Duty=J.assignments[Id].duty==JourneyDuty::Ambush ?
                TEXT("軍議の担当　伏兵配置\n現在　")+Officer.Duty:TEXT("軍議の担当　")+Officer.Duty;
            if(bRealtimeCommand) Officer.Duty+=TEXT("\n現在　")+Officer.Command;
        }
        if(HUD.bBattle)
        {
            const auto Commitment=ReadJourneyCommitment(J,Id);
            Officer.CurrentRole=JourneyText(Commitment.role);
            Officer.Duty+=TEXT("\n今の役目　")+JourneyText(Commitment.detail);
        }
        HUD.Officers.Add(MoveTemp(Officer));
    }
    BuildMarchPresentation();
    const auto* Contact = J.intelligence[0].Find(State->Target);
    HUD.Target = State->Target<0 ? TEXT("標的は未選択\n敵の札、または味方を支える戦法を選ぼう"):
        J.HasConvoy() ? TEXT("対象にできる敵なし\n護送路を空け、車を出口まで送ろう") : TEXT("対象にできる敵なし\n見えている敵を指定するか、周囲を確認しよう");
    if (Contact && Contact->current)
        HUD.Target = FString::Printf(TEXT("対象: %s\n兵 %d / 士気 %d / %s"), *JourneyText(J.world.generals[Contact->observed.general].name), Contact->observed.troops, Contact->observed.morale,
            Contact->observed.stance == battle::Stance::Guard ? TEXT("固守") : Contact->observed.scouting ? TEXT("索敵中") : TEXT("通常"));
    BuildTacticsPresentation();
    BuildEnemyPresentation();
    BuildMissionPresentation();
    BuildBattlePhases();
    BuildOpeningOrder();
    BuildDutyProgress();
    BuildBattleChoices();
    BuildFirstStrike();
    BuildMissionMarch();
    BuildCommandFocus();
    BuildSupportChoices();
    if (J.HasConvoy() && TacticChain::Living(J.world,StrategistJourney::ConvoyArmy))
    {
        HUD.ConvoyRoute.Add(J.world.armies[StrategistJourney::ConvoyArmy].tile);
        const auto& Path=J.ConvoyPath();
        for (int I=J.convoyStep+1;I<static_cast<int>(Path.size());++I) HUD.ConvoyRoute.Add(Path[I]);
    }
    const auto Preview = J.Preview(State->Orders);
    HUD.Predicted = Preview.completed;
    for (int Index = 0; Index < static_cast<int>(State->Orders.size()); ++Index)
    {
        const auto& Order = State->Orders[Index];
        FOrderPresentation Card;
        Card.Actor=Order.army;Card.Target=TacticChain::Definition(Order.tactic).targetsEnemy ? Order.enemy : -1;
        Card.ActorName=JourneyText(J.world.generals[J.world.armies[Order.army].general].name);
        Card.TacticName=JourneyText(TacticChain::Name(Order.tactic));
        Card.Title = FString::Printf(TEXT("%d  %s・%s"), Index + 1, *JourneyText(J.world.generals[Order.army].name), *JourneyText(TacticChain::Name(Order.tactic)));
        if (Index < static_cast<int>(Preview.events.size()))
        {
            const auto& Event = Preview.events[Index];
            Card.bEvaluated=true;
            Card.bSuccess = Event.success;
            if(Event.success && Card.Target>=0) { Card.EnemyFrom=Event.from;Card.EnemyTo=Event.to; }
            if(Event.success) Card.Combo=FString::Printf(TEXT("%dコンボ / %d％"),Event.combo,Event.comboPercent);
            const TCHAR* Effect = Order.tactic == ChainTactic::Feint ? TEXT("士気-12・隙")
                : Order.tactic == ChainTactic::Breakthrough ? (Event.from!=Event.to ? TEXT("押し返す"):TEXT("正面突撃"))
                : Order.tactic == ChainTactic::SerpentRoar ? TEXT("固守解除・混乱")
                : Order.tactic == ChainTactic::Disrupt ? (Event.setupPercent>100 ? TEXT("固守解除・混乱"):TEXT("固守解除"))
                : Order.tactic == ChainTactic::AzureDragon ? TEXT("固守解除・混乱") : Event.setupPercent>100 ? TEXT("混乱"):TEXT("隙");
            Card.Detail = !Event.success ? JourneyText(Event.reason)
                : Order.tactic == ChainTactic::Lure ? TEXT("成立 / 敵を誘導・囮の兵60を消耗")
                : Order.tactic == ChainTactic::Oath ? TEXT("成立 / 自隊・味方鼓舞 / 次撃+20％")
                : FString::Printf(TEXT("成立 / 敵兵 -%d・%s"), Event.damage, Effect);
            if(Event.success && Event.setupPercent>100) Card.Detail+=TEXT(" / 仕込み+25％");
            if (Event.success && Event.from != Event.to && StrategistJourney::OnMap(Event.from) && StrategistJourney::OnMap(Event.to))
                HUD.Routes.Add({Event.from, Event.to});
            if (Event.success && Order.tactic == ChainTactic::Lure)
                HUD.Routes.Add({J.world.armies[Order.army].tile, Order.destination});
        }
        else Card.Detail = TEXT("先行する戦法が停止するため保留。順序や配置を見直そう。");
        HUD.Orders.Add(MoveTemp(Card));
    }
    HUD.OfficerReply=gunyureply::Read(*State);
    if(HUD.OfficerReply.Speaker<0 && State->Input==ETacticalInput::Select)
    {
        HUD.AmbushCall=gunyuambush::Current(*State);
        if(HUD.AmbushCall==EAmbushCall::Ready)
            HUD.Report=TEXT("関羽が森に潜伏。伏兵の威力＋25％。\n")+HUD.Report;
    }
    BuildCommandGuide();
    State->Reachable.Reset();
    if (!HUD.bBattle || !TacticChain::Living(J.world, State->Selected)) return;
    if (State->Input == ETacticalInput::Select) return;
    if(State->Input==ETacticalInput::Position) { HUD.Hint=TEXT("番号のマスを比較。確定するまで移動・戦法は消費しません。");return; }
    if (bRealtimeCommand && State->Input==ETacticalInput::Move)
    {
        for (int Y=1;Y<StrategistJourney::Rows-1;++Y) for (int X=1;X<StrategistJourney::Columns-1;++X)
        {
            const int Tile=Campaign::At(X,Y);
            const auto T=J.world.tiles[Tile].terrain;
            if (T!=Terrain::River && T!=Terrain::Sea && J.world.CityAt(Tile)<0) State->Reachable.Add(Tile);
        }
        HUD.Hint=TEXT("指揮停止中。行軍の目的地をクリック。敵を右クリックすると攻撃を継続。");return;
    }
    // Strip hidden forces before calculating hints. Never expose true hidden occupancy.
    auto Observed = std::make_unique<Campaign>(J.world);
    for (auto& Unit : Observed->armies) if (Unit.faction != 0) Unit.troops = 0;
    for (const auto& Seen : J.intelligence[0].contacts)
        if (Seen.current && Seen.id >= 0 && Seen.id < static_cast<int>(Observed->armies.size())) Observed->armies[Seen.id] = Seen.observed;
    for (int Tile : J.world.MapNeighbors(J.world.armies[State->Selected].tile))
    {
        if (!StrategistJourney::OnMap(Tile) || !J.intelligence[0].visible[Tile]) continue;
        bool bAllowed = false;
        if (State->Input == ETacticalInput::Lure)
        {
            auto Orders = State->Orders;
            Orders.push_back({State->Selected, State->Target, State->SelectedTactics[State->Selected], Tile});
            bAllowed = J.Preview(Orders).completed == static_cast<int>(Orders.size());
        }
        else
        {
            auto Copy = std::make_unique<Campaign>(*Observed);
            auto Chain = J.chain;
            std::u32string Reason;
            bAllowed = Chain.Move(*Copy, J.intelligence[0], State->Selected, Tile, Reason);
        }
        if (bAllowed) State->Reachable.Add(Tile);
    }
    HUD.Hint = State->Reachable.IsEmpty() ? TEXT("候補なし。行動済み・敵の構え・隣接地形・先行予約を確認してください。Escで取消。")
        : State->Input == ETacticalInput::Lure ? TEXT("水色の後退候補をクリックして誘導を予約。Escで取消。") : TEXT("水色の移動候補をクリック。Escで取消。");
}
