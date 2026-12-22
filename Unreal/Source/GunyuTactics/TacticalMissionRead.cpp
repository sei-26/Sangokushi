#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyDefense.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyXuzhouRead.hpp"
#include "JourneyXuzhouOpportunity.hpp"
using namespace frontline;
void ATacticalField::BuildMissionPresentation()
{
    auto& H=State->HUD;const auto& J=State->Journey;
    if(J.stage!=JourneyStage::Battle) return;
    H.MissionFocusTile=J.goal;H.bConvoyMission=J.HasConvoy();
    H.MissionDetail=H.Objective;
    auto EnemiesNear=[&](int Tile)
    {
        int Count=0;
        for(const auto& Seen:J.intelligence[0].contacts)
            if(Seen.current && Seen.observed.troops>0 && J.world.Hostile(0,Seen.observed.faction) && J.world.MapDistance(Seen.observed.tile,Tile)<=1) ++Count;
        return Count;
    };
    if(HasLuoyangColumn(J))
    {
        const auto& Main=J.world.armies[5];const bool Open=J.world.tiles[J.goal].owner==0;
        H.GoalLabel=TEXT("本隊へ開く南門");H.SecondGoalTile=LuoyangEntry;H.SecondGoalLabel=TEXT("孫堅の入城点");
        H.MissionAdvice=Open ? TEXT("門前を保ち、孫堅本隊を通せ"):TEXT("南門を開き、本隊へ合図を");
        H.MissionStep=FString::Printf(TEXT("南門：%s ｜ 孫堅 %d兵 ｜ 入城まで%dマス"),Open ? TEXT("開門"):TEXT("敵が守備"),Main.troops,J.world.MapDistance(Main.tile,LuoyangEntry));
        H.MissionFocusTile=Open ? Main.tile:J.goal;
        const auto Column=ReadLuoyangColumn(J);
        H.ColumnDetail=JourneyText(LuoyangColumnReason(J));H.MissionAdvice=H.ColumnDetail;
        const TCHAR* States[]={TEXT("本隊：未出陣"),TEXT("開門を待つ"),TEXT("旗の守備を待つ"),TEXT("門前が交戦中"),TEXT("混乱・立て直しを"),TEXT("接敵・前路を開け"),TEXT("味方の退避を待つ"),TEXT("前路を確認"),TEXT("入城点へ到着"),TEXT("入城へ進軍可能")};
        H.ColumnStatus=States[int(Column.reason)];
        if(Column.reason!=ColumnStop::Ready && Column.reason!=ColumnStop::Arrived) H.MissionFocusTile=Column.tile;
        H.MissionDetail=TEXT("南門前に主力を入れ、周囲の敵を退けると開門。本隊は通常の更新で一歩ずつ入城点へ進む。門前の旗が離れるか接敵・混乱すると止まる。旗を保つ隊と本隊の前路を空ける隊を分けよう。門前の確保と本隊の到着で決着。本隊が壊滅すれば敗北。");
        if(J.battleReview.campaign.columnPacing)
        {
            const auto Entry=ReadLuoyangEntry(J);
            if(Open && Entry.safe)
            {
                H.MissionAdvice=TEXT("入城路を確認。次の合図で本隊を通そう");
                H.MissionStep=FString::Printf(TEXT("南門：開門 ｜ 孫堅 %d兵 ｜ 入城路の安全を確認"),Main.troops);
            }
            H.MissionDetail+=TEXT("\n道とその周囲を捕捉し、敵の脅威がなければ短い入城で決着。未確認・危険が残る時は護衛を続ける。2マス内の未行動隊は、行動・士気8で露払いを指示できる。");
        }
    }
    else if(J.HasCoalitionBattle()) { BuildCoalitionBattlePresentation(); }
    else if(J.SouthernCampaign())
    {
        H.MissionFocusTile=J.goal;
        H.MissionAdvice=JourneyText(J.ObjectiveProgress());
        H.MissionStep=J.mission<=RunanMission ? JourneyText(PatronName(J.PatronNow()))+TEXT("陣営で指揮"):J.mission==ChangbanMission ? (J.battleReview.grand.openedOn ? TEXT("橋の守備　1 / 2"):TEXT("橋の守備　0 / 2")):
            J.mission==ChibiMission ? (J.battleReview.grand.openedOn ? TEXT("火計成功　曹軍の士気 −30"):TEXT("黄蓋の火船が待機中")):TEXT("前衛撃破 または 林道確保");
        H.MissionDetail=JourneyText(J.Definition().briefing)+TEXT("\n目標に一隊を置き、隣接する敵を退ける。");
    }
    else if(J.HasXuzhou())
    {
        const auto& G=J.battleReview.grand;const auto& Main=J.world.armies[5];
        const auto R=ReadXuzhouRelief(J);
        H.MissionFocusTile=R.focus;H.MissionAdvice=JourneyText(XuzhouReliefAdvice(J));
        const TCHAR* Flag=!G.openedOn ? TEXT("未突破"):!R.flagHeld ? TEXT("旗が不在"):R.reason==XuzhouStop::FlagThreat ? TEXT("交戦中"):TEXT("保持");
        H.MissionStep=FString::Printf(TEXT("辻：%s ｜ 田楷 %d兵 ｜ 郯城まで%dマス"),Flag,Main.troops,J.world.MapDistance(Main.tile,XuzhouArrival));
        H.ColumnDetail=H.MissionAdvice;
        H.MissionDetail=H.MissionAdvice+TEXT("\n北の林橋と南の渡しで敵を分け、兵150・士気25以上の主力で辻を確保。旗が不在・交戦中なら本隊は待つ。接敵と混乱を解消し、東の入口を空ける。青い線は現在の捕捉から読む進路の見込みで、未確認の敵への安全保証ではない。曹操本陣の撃破は不要。");
        const auto& Roles=J.battleReview.xuzhou;
        const auto Opportunity=ReadXuzhouOpportunity(J);
        if(Opportunity.active)
        {
            H.MissionAdvice=JourneyText(XuzhouOpportunityAdvice(Opportunity));
            if(Opportunity.preferred>=0) H.MissionFocusTile=Opportunity.bridges[Opportunity.preferred].tile;
        }
        H.MissionDetail+=TEXT("\n")+JourneyText(XuzhouBridgeCaption(Opportunity,0))+TEXT(" ／ ")+JourneyText(XuzhouBridgeCaption(Opportunity,1))+
            TEXT("\n橋と東の出口の周囲2マスにいる捕捉中の敵を数える。捕捉敵なしは安全保証ではない。橋札は渡河後に功績の名前へ変わる。");
        for(int I=0;I<2;++I)
        {
            H.Crossings[I].Tile=Campaign::At(8,I==0 ? 5:9);
            H.Crossings[I].Caption=Roles.tracked && Roles.crossedBy[I]>=0 ?
                FString(I==0 ? TEXT("北橋渡河 ／ "):TEXT("南渡河 ／ "))+JourneyText(EpisodeSpeakerName(Roles.crossedBy[I])):
                JourneyText(XuzhouBridgeCaption(Opportunity,I));
        }
        if(Roles.tracked) H.MissionDetail+=TEXT("\n")+JourneyText(XuzhouRoleSummary(Roles))+TEXT("\n渡河の一番手と入城時の旗が、実際の勝利で仲間の信頼に残る。どちらか一方の橋でも任務は果たせる。");
        if(R.reason==XuzhouStop::Ready) for(int Tile:R.route) H.GrandAdvanceRoute.Add(Tile);
    }
    else if(J.HasGrandBattle())
    {
        const auto& Grand=J.battleReview.grand;
        const auto& Main=J.world.armies[StrategistJourney::AlliedArmy];
        const auto* Commander=J.intelligence[0].Find(GrandCommander);
        H.MissionFocusTile=Grand.openedOn ? J.GrandRallyTile():J.goal;
        if(Grand.openedOn && Commander && Commander->current) H.MissionFocusTile=Commander->observed.tile;
        H.MissionAdvice=Grand.openedOn ? TEXT("本隊とともに、本陣を落とせ"):TEXT("前陣を突破し、全軍へ合図を送れ");
        H.MissionStep=FString::Printf(TEXT("%s ｜ 本隊 %d兵 ｜ 左翼 %d兵・右翼 %d兵"),Grand.openedOn ? TEXT("全軍総攻撃"):TEXT("両翼が交戦中"),
            Main.troops,J.world.armies[6].troops,J.world.armies[7].troops);
        H.MissionDetail=JourneyText(J.ObjectiveBrief())+TEXT("\n味方本隊と両翼は自律して移動・交戦する。前陣の占領は総攻撃の合図。本隊を生かし、前陣を保持しながら敵本陣を落とす。");
        if(Commander && Commander->current) H.MissionDetail+=FString::Printf(TEXT("\n敵本陣 %d兵。味方本隊の損失も戦後へ記録する。"),Commander->observed.troops);
        BuildGrandStrategyPresentation();
    }
    else if(J.depotInterception)
    {
        const auto* Column=J.intelligence[0].Find(4);
        const auto* Guard=J.intelligence[0].Find(3);
        const bool Visible=Column && Column->current;
        const int RouteTile=Visible ? Column->observed.tile+1:-1;
        int Blocker=-1;
        for(int Officer=0;Visible && Officer<3;++Officer)
            if(TacticChain::Living(J.world,Officer) && J.world.armies[Officer].tile==RouteTile) Blocker=Officer;
        const bool Ready=Blocker>=0 && CanOccupyObjective(J.world.armies[Blocker]) && !J.chain.disordered[Blocker];
        H.MissionFocusTile=Visible && Ready && Guard && Guard->current ? Guard->observed.tile:Visible ? RouteTile:J.goal;
        H.MissionAdvice=Ready ? TEXT("いまだ、護衛を崩そう"):Blocker>=0 ? TEXT("封鎖役を立て直そう"):TEXT("車の１マス東を塞ごう");
        const auto* GuardStatus=Guard && Guard->current && Visible ?
            (J.DepotGuardProtects(Column->observed.tile,Guard->observed.tile,Guard->observed.troops,J.chain.disordered[3]) ?
                TEXT("護衛が近い"):TEXT("護衛が離れたか混乱中")):TEXT("護衛の位置を確認");
        const FString Timing=Ready ? JourneyText(J.world.generals[J.world.armies[Blocker].general].name)+TEXT("が道を塞いだ"):
            Blocker>=0 ? FString(TEXT("封鎖役の兵・士気を確認")):FString::Printf(TEXT("次の移動まで%d指揮"),J.DepotMovesIn());
        H.MissionStep=Visible ? FString::Printf(TEXT("出口まで%dマス ｜ %s ｜ %s"),
            J.world.MapDistance(Column->observed.tile,J.goal),*Timing,GuardStatus):
            TEXT("荷駄隊は視界外 ｜ 目標へ / U で東の撤収口を確認");
        H.MissionDetail=TEXT("荷駄隊は２指揮ごとに東へ進む。１マス東に兵150・士気25以上で混乱していない隊を置く。護衛を混乱させるか３マス以上引き離せば捕獲。荷駄隊を潰すと失敗。");
    }
    else if(J.HasSunJian())
    {
        const auto& Ally=J.world.armies[StrategistJourney::AlliedArmy];
        const bool Joined=J.SunJianAtRally();
        const bool Contested=EnemiesNear(Ally.tile)>0;
        H.MissionFocusTile=Joined ? J.goal:Contested ? Ally.tile:YangrenRally;
        H.MissionAdvice=Joined ? TEXT("辻を押さえよう"):Contested ? TEXT("孫堅の前を開こう"):TEXT("辻と南道を見よう");
        H.MissionStep=Joined ? TEXT("孫堅隊が到着 ｜ 敵を退け、辻に一隊を入れよう。"):
            Contested ? TEXT("孫堅隊が交戦中 ｜ 南道を開き、合流を助けよう。"):
            TEXT("孫堅隊が南から進軍中 ｜ 辻を確保し、合流を待とう。");
        H.MissionDetail+=TEXT("\n孫堅隊は毎指揮進む。接敵すると止まるので、南道から敵を引き離そう。");
    }
    else if(J.HasConvoy() && TacticChain::Living(J.world,StrategistJourney::ConvoyArmy))
    {
        const auto& Path=J.ConvoyPath();const int Next=Path[FMath::Min(J.convoyStep+1,int(Path.size())-1)];
        H.MissionFocusTile=Next;
        const FString Progress=FString::Printf(TEXT("護送 %d/%d ｜ "),J.convoyStep,int(Path.size())-1);
        if(EnemiesNear(Next)>0)
        {
            H.MissionAdvice=TEXT("まず、車道を空けよう");
            H.MissionStep=Progress+TEXT("前路の敵を退け、車の通る道をつくろう。");
        }
        else
        {
            int Blocker=-1;
            for(int A=0;A<3;++A) if(TacticChain::Living(J.world,A) && J.world.armies[A].tile==Next) { Blocker=A;break; }
            if(Blocker>=0)
            {
                H.MissionAdvice=TEXT("味方も、車道の脇へ");
                H.MissionStep=Progress+JourneyText(J.world.generals[J.world.armies[Blocker].general].name)+TEXT("隊が進路上。脇へ移して車を通そう。");
            }
            else if(!J.intelligence[0].visible[Next])
            {
                H.MissionAdvice=TEXT("前路を確かめよう");
                H.MissionStep=Progress+TEXT("次の道は未確認。視界を広げ、車を守ろう。");
            }
            else
            {
                H.MissionAdvice=TEXT("車を出口へ届けよう");
                H.MissionStep=Progress+TEXT("見えている前路は空いた。次の指揮で車を進めよう。");
            }
        }
        H.MissionDetail+=TEXT("\n目標へ / U：車の次の区間を見る。道を空けて指揮を進めるか、護送を武将たちに任せる。視界外の敵は不明。");
    }
    else if(J.Definition().kind==JourneyObjective::HoldPositions)
    {
        BuildDefensePresentation();
        const bool North=ReadJourneyDefense(J,J.goal).secured,South=ReadJourneyDefense(J,J.Definition().secondGoal).secured;
        H.MissionFocusTile=!North ? J.goal:!South ? J.Definition().secondGoal:J.goal;
        H.MissionAdvice=North && South ? TEXT("両翼を守り抜こう"):!North ? TEXT("北の守備を整えよう"):TEXT("南の守備を整えよう");
        H.MissionStep=FString::Printf(TEXT("烽火 %d/%d ｜ %s"),J.heldTurns,J.RequiredHoldTurns(),North && South ?
            TEXT("両翼を守る配置。次の指揮でも維持しよう。"):!North ? TEXT("北の守備を整えよう。占位・兵・士気と近くの敵を確認。"):TEXT("南の守備を整えよう。占位・兵・士気と近くの敵を確認。"));
        H.MissionDetail+=TEXT("\n目標へ / U：守備を整えたい烽火を見る。判定の案内は現在の捕捉に基づき、視界外の敵は不明。");
    }
    else if(J.mission==YellowTurbanMission && J.battleReview.guangzong.tracked)
    {
        const auto& Review=J.battleReview.guangzong;
        const int Left=J.GuangzongCommandsLeft();
        if(Left>0 && Review.roadOfficer<0) H.MissionFocusTile=GuangzongRoad;
        H.MissionAdvice=Left>0 && Review.roadOfficer<0 ? TEXT("前陣か、民の街道か"):TEXT("前陣を押さえよう");
        H.MissionStep=Left>0 ? (Review.roadOfficer>=0 ?
            FString::Printf(TEXT("民は退いた ｜ あと%d指揮で前陣を取れば官軍が先行"),Left):
            FString::Printf(TEXT("黄巾の南翼が転進 ｜ あと%d指揮・街道へ回すなら今"),Left)):
            !Review.alarmTurn ? TEXT("前陣に圧力をかけ、黄巾の南翼を動かそう"):
            Review.roadOfficer>=0 ? TEXT("民は避難済み ｜ 前陣を取れば決着"):TEXT("南翼が戻り始めた ｜ 前陣を取れば決着");
        H.MissionDetail=TEXT("前陣を取れば決着。南翼が転進している間に前陣を取ると、次戦で張飛が前から出陣する。間に街道へ一隊を入れ、近くの敵を退ければ民が避難し、次戦で関羽が脇道から出陣する。両方達成できる。");
    }
    else if(J.Definition().kind==JourneyObjective::CaptureCamp)
    {
        const bool Luoyang=J.mission==LuoyangMission;
        H.MissionAdvice=Luoyang ? H.GoalLabel+TEXT("を押さえよう"):J.mission==CoalitionMission ? TEXT("前哨を押さえよう"):
            J.mission==YellowTurbanMission ? TEXT("前陣を押さえよう"):TEXT("指揮所を押さえよう");
        H.MissionStep=(Luoyang ? H.GoalLabel:FString(J.mission==CoalitionMission ? TEXT("前哨占領"):
            J.mission==YellowTurbanMission ? TEXT("前陣占領"):TEXT("河港占領")))+
            (EnemiesNear(J.goal)>0 ? TEXT(" ｜ 付近の敵を離し、占領する隊を通そう。"):
                TEXT(" ｜ 一隊を入れよう。見えていない周囲は確認を。"));
        H.MissionDetail+=TEXT("\n目標へ / U：")+H.GoalLabel+TEXT("を見る。周囲を確保して一隊を入れる。");
        if(J.IsPortAssault()) BuildPortAssaultPresentation();
    }
    else
    {
        const auto* Front=J.intelligence[0].Find(3);
        if(Front && Front->current && Front->observed.troops>0) H.MissionFocusTile=Front->observed.tile;
        H.MissionAdvice=J.preparation==0 && J.chain.concealed[1] ? TEXT("関羽の伏兵を一撃へ"):TEXT("先鋒を崩し、退路を開こう");
        H.MissionStep=TEXT("退路確保 ｜ 先鋒を崩すか、東の出口へ一隊を通そう。");
        H.MissionDetail+=TEXT("\n目標へ / U：捕捉中の先鋒を見る。先鋒が見えなければ、公開された出口を見る。");
    }
    if(J.preparation==0)
        H.MissionDetail+=J.chain.concealed[1] ? TEXT("\n軍議の先遣伏兵：関羽が潜伏中。動けば潜伏が解ける。"):TEXT("\n軍議の先遣伏兵：関羽は今は潜伏していない。現在の位置から打てる策を比べよう。");
    else H.MissionDetail+=J.CanResupply() ? TEXT("\n軍議の予備糧：一度の補給を使える。詳細の采配から配る時を選ぼう。"):TEXT("\n軍議の予備糧：今は補給を使えない。使用済みか残兵を確認しよう。");
    if(State->DecisionPaused.Kind!=gunyudecision::EKind::None)
    {
        H.bDecisionPaused=true;
        H.MissionFocusTile=State->DecisionPaused.Tile;
        H.MissionStep=State->DecisionPaused.Message;
        if(State->DecisionPaused.Kind==gunyudecision::EKind::GuangzongSplit)
            H.MissionStep+=FString::Printf(TEXT(" ／ あと%d指揮"),J.GuangzongCommandsLeft());
        if(State->DecisionPaused.Kind==gunyudecision::EKind::PortOpening)
        {
            const int Left=StrategistJourney::PortOpeningCycles-(J.turn-J.battleReview.port.clearedOn);
            H.MissionStep+=Left>0 ? FString::Printf(TEXT(" ／ あと%d指揮"),Left):FString(TEXT(" ／ この指揮まで"));
        }
        H.MissionDetail=H.MissionStep+TEXT("\n指揮を引き取るか、Spaceで武将に任せたまま再開できます。\n")+H.MissionDetail;
    }
    if(J.battleReview.momentum.tracked) H.MissionDetail+=TEXT("\n指揮の旗を持つ前陣・北陣・南陣を戦法や攻撃で崩すと、一度だけ3マス以内の敵が士気12を失い隙が生まれる。どこから崩すかで、周りの戦線も変わる。");
    BuildDecisionBrief();
}
