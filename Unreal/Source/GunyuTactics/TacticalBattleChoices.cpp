#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalAmbushRead.h"
#include "TacticalTeamProposal.h"
#include "TacticalSettledTarget.h"
#include "JourneyStrategicResponse.hpp"
#include "JourneyChoiceTradeoff.hpp"
#include "JourneyMissionImpact.hpp"
using namespace frontline;
void ATacticalField::BuildBattleChoices()
{
    auto& H=State->HUD;const auto& J=State->Journey;
    State->bSupportBattleChoices=false;
    if(IsPlaying() || J.stage!=JourneyStage::Battle) return;
    if(State->bAutoBattle)
    {
        H.BattleChoiceReason=H.bDecisionPaused ? TEXT("自動指揮は停止中。采配を引き取るか、武将に任せて再開できる。"):
            RealtimePaused() ? TEXT("自動指揮は停止中。再開すれば武将たちが動く。"):
            TEXT("武将たちが進軍中。いつでも指揮を引き取れる。");
        return;
    }
    if(State->bRealtimeStepping || State->bRealtimeChainRequested)
    { H.BattleChoiceReason=TEXT("命令を実行待ち。完了してから次の一手を選ぼう。");return; }
    if(!State->Orders.empty() || State->ChainSignal.Armed())
    { H.BattleChoiceReason=State->ChainSignal.Armed() ? TEXT("連鎖は合図待ち。\n変更は詳しい采配へ。"):
        TEXT("「今発動」で実行。\n順番は詳しい采配で変更。");return; }
    if(BuildSupportActionChoices()) return;
    const auto* Seen=J.intelligence[0].Find(State->Target);
    if(J.depotInterception && State->Target==4)
    { H.BattleChoicePrompt=TEXT("荷駄隊を捕らえる");H.BattleChoiceReason=TEXT("攻める相手は護衛。車は東から止めよう。");return; }
    if(!Seen || !Seen->current || Seen->observed.troops<=0)
    {
        const auto& Contacts=J.intelligence[0].contacts;
        const bool HasEnemy=std::any_of(Contacts.begin(),Contacts.end(),[&](const auto& C)
            { return C.current && C.observed.troops>0 && J.world.Hostile(J.world.player,C.observed.faction); });
        if(HasEnemy)
        { H.BattleChoiceReason=TEXT("敵の札を選ぶと、単独と連鎖の策を比べられる。");return; }

        H.BattleChoicePrompt=TEXT("敵が見えないときは");
        H.BattleChoiceReason=TEXT("「目標を見る」で行き先を確認しよう。");
        if(gunyuambush::Hidden(J,1))
        {
            for(int Id:{0,2})
            {
                if(!TacticChain::Living(J.world,Id) || J.chain.spent[Id] || J.chain.moved[Id] || J.guarding[Id] ||
                    J.assignments[Id].duty!=JourneyDuty::None || State->Realtime.orders[Id].kind!=JourneyDirective::None) continue;
                const FString Name=JourneyText(J.world.generals[J.world.armies[Id].general].name);
                H.BattleChoiceReason=TEXT("関羽は森に残そう。")+Name+TEXT("を選び、少し前へ出して敵を探せる。");
                break;
            }
        }
        return;
    }
    const FString Settled=gunyucommand::SettledTargetReason(J,State->Target);
    if(!Settled.IsEmpty())
    { H.BattleChoicePrompt=TEXT("この敵への対処は完了");H.BattleChoiceReason=Settled;return; }
    H.BattleChoiceTarget=JourneyText(J.world.generals[Seen->observed.general].name);
    const auto Key=BattleChoiceContext(J,State->Target);
    if(Key!=State->BattleChoiceKey)
    { State->BattleChoiceKey=Key;State->BattleChoices=ReadJourneyBattleChoices(J,State->Target);++State->BattleChoiceVersion; }
    H.BattleChoiceVersion=State->BattleChoiceVersion;
    for(const auto& Plan:State->BattleChoices)
    {
        const auto Tradeoff=ReadJourneyChoiceTradeoff(J,Plan.orders);
        const auto Impact=ReadJourneyMissionImpact(J,Plan.orders);
        FTacticalPresentation::FBattleChoice Choice;Choice.Actor=Plan.orders.front().army;
        Choice.Target=Plan.target;Choice.MomentumTargets=Plan.shakenEnemies;
        const FString Name=JourneyText(J.world.generals[J.world.armies[Choice.Actor].general].name);
        FString Tactics,TacticDetail;
        Choice.Outcome=Plan.damage>=Seen->observed.troops ? TEXT("この敵を撃破できる見込み"):FString::Printf(TEXT("敵兵%dを減らす見込み"),Plan.damage);
        if(!Impact.summary.empty()) Choice.Outcome=JourneyText(Impact.summary)+FString::Printf(TEXT("（兵−%d）"),Plan.damage);
        if(Plan.disordered && !J.chain.disordered[Plan.target]) Choice.Outcome+=TEXT("・混乱");
        else if(Plan.pressured && !J.chain.pressured[Plan.target]) Choice.Outcome+=TEXT("・隙を作る");
        if(Plan.opensDepotColumn) Choice.Outcome=TEXT("護衛を崩す見込み");
        if(Plan.friendlyLoss>0) Choice.Outcome+=FString::Printf(TEXT(" / 味方損耗%d"),Plan.friendlyLoss);
        if(Plan.shakenEnemies)
        {
            int Count=0;for(int A=3;A<11;++A) if(Plan.shakenEnemies&(1<<A)) ++Count;
            Choice.Outcome+=FString::Printf(TEXT("\n指揮を崩し、捕捉中の敵%d隊へ動揺の見込み"),Count);
            Choice.Detail=TEXT("指揮崩しの波及先（見込み）：");
            for(int A=3;A<11;++A) if(Plan.shakenEnemies&(1<<A))
            {
                const auto* Contact=J.intelligence[0].Find(A);
                if(Contact && Contact->current) Choice.Detail+=JourneyText(J.world.generals[Contact->observed.general].name)+TEXT(" ／ ");
            }
            Choice.Detail+=TEXT("\nカードに触れると琥珀色の点線で波及先を表示。未知の敵は含めない。\n");
        }
        else if(Plan.brokenFlags) Choice.Outcome+=TEXT("\n指揮を崩す見込み ／ 捕捉中の波及先なし");
        if(!Impact.next.empty()) Choice.Detail+=TEXT("\n任務へのつながり：")+JourneyText(Impact.next)+TEXT("\n");
        if(Plan.orders.size()>1 && !State->BattleChoices.empty())
        {
            const auto& Solo=State->BattleChoices[0];
            Choice.Outcome+=FString::Printf(TEXT("\n単独比：兵%+d／士気%+d"),Plan.damage-Solo.damage,Plan.moraleCost-Solo.moraleCost);
            if(Plan.brokenFlags&~Solo.brokenFlags) Choice.Outcome+=TEXT(" ／ 旗崩しが成立");
            else if(Plan.disordered && !Solo.disordered) Choice.Outcome+=TEXT(" ／ 混乱が成立");
            if(Plan.friendlyLoss!=Solo.friendlyLoss) Choice.Detail+=FString::Printf(TEXT("単独との差：味方損耗%+d\n"),Plan.friendlyLoss-Solo.friendlyLoss);
        }
        FString Payments;bool Signature=false;
        FString DisplayTactics;
        bool PreparedAmbush=false;
        Choice.bCanDraft=State->Input==ETacticalInput::Select && !State->bConfirmWithdrawal && !State->bConfirmEndTurn;
        const auto Preview=J.Preview(Plan.orders);
        for(const auto& Event:Preview.events)
            if(Event.success && Event.enemy==Plan.target) Choice.EnemySteps.Emplace(Event.from,Event.to);
        for(const auto& Order:Plan.orders)
        {
            if(!Tactics.IsEmpty()) { Tactics+=TEXT(" → ");DisplayTactics+=TEXT("→"); }
            Tactics+=JourneyText(TacticChain::Name(Order.tactic));
            DisplayTactics+=JourneyText(TacticChain::Name(Order.tactic));
            if(Order.tactic==ChainTactic::Ambush)
            {
                // Compare the actual step in the public preview, including the
                // preceding lure. Setup and consecutive-hit bonuses are distinct.
                const int Step=Choice.Attackers.Num();
                if(Step<int(Preview.events.size()) && Preview.events[Step].success)
                {
                    const auto& StepRead=Preview.events[Step];
                    const bool Prepared=StepRead.setupPercent>100;
                    PreparedAmbush=Prepared;
                    if(Plan.orders.size()>1) DisplayTactics+=Prepared ? TEXT("＋25％"):TEXT("(通常)");
                    Choice.Detail+=Prepared ? TEXT("森から伏兵。連鎖とは別に伏兵の威力が25％上がり、敵が混乱します。\n"):
                        TEXT("潜伏していないため通常の急襲。敵に隙を作ります。\n");
                    if(Plan.orders.size()==1) Choice.Effect=Prepared ? TEXT("伏兵＋25％"):TEXT("潜伏なし");
                }
            }
            if(!TacticDetail.IsEmpty()) TacticDetail+=TEXT(" → ");
            const auto Officer=JourneyText(J.world.generals[J.world.armies[Order.army].general].name);
            Choice.Attackers.Add(Order.army);
            if(!Choice.Officers.IsEmpty()) Choice.Officers+=TEXT("→");
            Choice.Officers+=Officer;
            TacticDetail+=Officer+TEXT("「")+JourneyText(TacticChain::Name(Order.tactic))+TEXT("」");
            if(!Payments.IsEmpty()) Payments+=TEXT("・");
            Payments+=FString::Printf(TEXT("%s%d"),*Officer,TacticChain::Definition(Order.tactic).moraleCost);
            if(Tradeoff.valid) TacticDetail+=FString::Printf(TEXT("（士気%d消費→残%d）"),Tradeoff.moraleCost[Order.army],Tradeoff.moraleAfter[Order.army]);
            if(TacticChain::Definition(Order.tactic).unique)
            { Signature=true;TacticDetail+=TEXT("（一戦一度）"); }
            if(Order.tactic==ChainTactic::Lure) TacticDetail+=FString::Printf(TEXT("（%d,%dへ後退）"),Order.destination%Width,Order.destination/Width);
        }
        Choice.Detail+=TacticDetail;
        Choice.Title=Plan.orders.size()==1 ? Name+TEXT("「")+Tactics+TEXT("」"):
            FString::Printf(TEXT("連鎖%d手："),int(Plan.orders.size()))+Tactics;
        FString ReadyNames;
        for(int A=0;A<3;++A) if(Tradeoff.readyReserves&(1<<A))
        { if(!ReadyNames.IsEmpty()) ReadyNames+=TEXT("・");ReadyNames+=JourneyText(J.world.generals[J.world.armies[A].general].name); }
        Choice.Cost=TEXT("消費士気：")+Payments+(Signature ? TEXT(" ／ 固有・一戦一度"):TEXT(""));
        const auto Remaining=RemainingOfficers(J,Plan.orders);
        Choice.Cost+=TEXT("\n温存：")+JourneyText(Remaining);
        if(ReadyNames.IsEmpty() && Remaining!=U"なし") Choice.Cost+=TEXT("（戦法候補なし）");
        Choice.Techniques=DisplayTactics;
        Choice.Damage=FString::Printf(TEXT("敵兵 −%d"),Plan.damage);
        Choice.Payment=FString::Printf(TEXT("士気計 −%d"),Plan.moraleCost);
        Choice.Remaining=Remaining==U"なし" ? TEXT("行動を使い切る"):TEXT("行動を残す　")+JourneyText(Remaining);
        auto Effect=[&Choice](const FString& Text)
        {
            if(!Choice.Effect.IsEmpty()) Choice.Effect+=TEXT("・");
            Choice.Effect+=Text;
        };
        if(Plan.orders.size()>1 && Plan.damage!=State->BattleChoices.front().damage)
            Effect(FString::Printf(TEXT("単独より%+d"),Plan.damage-State->BattleChoices.front().damage));
        if(Plan.opensDepotColumn) Effect(TEXT("護衛を崩す"));
        if(Plan.damage>=Seen->observed.troops) Effect(TEXT("撃破"));
        else if(Plan.disordered && !J.chain.disordered[Plan.target]) Effect(TEXT("混乱"));
        else if(Plan.pressured && !J.chain.pressured[Plan.target]) Effect(TEXT("隙を作る"));
        if(Plan.shakenEnemies) Effect(TEXT("周囲も動揺"));
        else if(Plan.brokenFlags) Effect(TEXT("指揮崩し"));
        if(Signature) Effect(TEXT("一戦一度"));
        if(Plan.friendlyLoss>0) Effect(FString::Printf(TEXT("味方兵 −%d"),Plan.friendlyLoss));
        Choice.Detail+=TEXT("\n次に戦法を使える武将　")+(ReadyNames.IsEmpty() ? FString(TEXT("なし")):ReadyNames);
        for(int A=0;A<3;++A) if(!(Tradeoff.participants&(1<<A)) && TacticChain::Living(J.world,A))
            Choice.Detail+=TEXT("\n不参加：")+JourneyText(J.world.generals[J.world.armies[A].general].name)+TEXT(" ／ ")+JourneyText(Tradeoff.reserveReason[A]);
        if(!Plan.reserveWork.empty())
        {
            if(Plan.orders.size()==1) Choice.Cost+=TEXT("\n")+JourneyText(Plan.reserveWork.front());
            for(const auto& Work:Plan.reserveWork) Choice.Detail+=TEXT("\n残す隊の使い道：")+JourneyText(Work);
        }
        Choice.Detail=Choice.Outcome+TEXT("\n")+Choice.Detail;
        Choice.Detail+=TEXT("\nクリックで発動。見えている敵からの予測です。状況によって途中で止まることがあります。");
        if(Plan.orders.size()>1 && H.BattleChoices.Num()==1 && State->Input==ETacticalInput::Select &&
            !State->bConfirmWithdrawal && !State->bConfirmEndTurn)
        {
            for(int Step=0;Step<int(Plan.orders.size());++Step)
            {
                const auto& O=Plan.orders[Step];
                const FString Line=gunyuteam::Line(Plan.orders,Step,PreparedAmbush);
                if(!H.Officers.IsValidIndex(O.army) || Line.IsEmpty() || O.enemy!=State->Target)
                { H.TeamProposal.Reset();break; }
                const auto Speaker=JourneyText(J.world.generals[J.world.armies[O.army].general].name);
                FString StepLabel=FString::Printf(TEXT("第%d手　%s　／　%s"),Step+1,*Speaker,*JourneyText(TacticChain::Name(O.tactic)));
                if(O.tactic==ChainTactic::Ambush) StepLabel+=PreparedAmbush ? TEXT("＋25％"):TEXT("（通常）");
                H.TeamProposal.Add({O.army,MoveTemp(StepLabel),Line});
            }
        }
        H.BattleChoices.Add(MoveTemp(Choice));
    }
    if(H.BattleChoices.IsEmpty())
    {
        bool Unspent=false,Ready=false;
        for(int A=0;A<3;++A) if(TacticChain::Living(J.world,A) && !J.chain.spent[A])
        { Unspent=true;Ready=Ready || (J.world.armies[A].troops>=150 && J.world.armies[A].morale>=15); }
        H.BattleChoiceReason=!Unspent ? TEXT("今の攻撃は使い切った。次の指揮へ進もう。"):!Ready ? TEXT("兵・士気が足りない。次の指揮や補給を考えよう。"):
            TEXT("今の位置から届く策はない。部隊を寄せるか、皆に任せて進めよう。");
        if(J.Definition().kind==JourneyObjective::HoldPositions && Unspent && Ready)
            H.BattleChoiceReason=TEXT("烽火の守備役は残す。別の隊で援護するか、守備を固めよう。");
        if(J.depotInterception && Unspent && Ready)
            H.BattleChoiceReason=TEXT("護衛に一隊を寄せ、別の隊で車の先を塞ごう。");
    }
}
bool ATacticalField::UseBattleChoice(int Index,int ExpectedVersion)
{
    if(!State->bSupportBattleChoices && !gunyucommand::SettledTargetReason(State->Journey,State->Target).IsEmpty())
    { Refresh();return false; }
    if(IsPlaying() || State->Journey.stage!=JourneyStage::Battle || State->bAutoBattle || State->bRealtimeStepping || State->bRealtimeChainRequested || !State->Orders.empty() || State->ChainSignal.Armed()) return false;
    auto Key=State->bSupportBattleChoices ? JourneySupportActionContext(State->Journey,State->Realtime,State->Selected):BattleChoiceContext(State->Journey,State->Target);
    if(State->bSupportBattleChoices) Key.push_back(bRealtimeCommand);
    const auto& ShownKey=State->bSupportBattleChoices ? State->SupportActionKey:State->BattleChoiceKey;
    if(ExpectedVersion!=State->BattleChoiceVersion || Index<0 || Index>=int(State->BattleChoices.size()) || Key!=ShownKey)
    { State->Report=TEXT("戦況が変わった。今の提案を確認してから、もう一度選ぼう。");Refresh();return false; }
    const auto Plan=State->BattleChoices[Index];
    const auto Support=State->bSupportBattleChoices ? State->SupportActions[Index]:JourneySupportAction{};
    const auto Check=State->Journey.Preview(Plan.orders);
    if(Check.completed!=int(Plan.orders.size())) { Refresh();return false; }
    State->Selected=Plan.orders.front().army;State->Orders=Plan.orders;
    State->Target=Plan.target;
    State->Input=ETacticalInput::Select;State->bConfirmEndTurn=State->bConfirmWithdrawal=false;
    // A direct decision plays immediately even when the planning clock is paused.
    // Preserve standing movement and all normal action budgets; finish paused again.
    const bool WasPaused=bRealtimeCommand && State->Realtime.paused;
    if(WasPaused) { State->bRealtimeStepping=true;State->bRealtimePauseAfterPlayback=true; }
    const int Attempts=State->Journey.battleReview.tacticAttempts;
    const auto MissionRole=ReadJourneyMissionImpact(State->Journey,Plan.orders);
    DispatchQueuedChain();
    if(!MissionRole.summary.empty() && State->Journey.battleReview.tacticAttempts>Attempts && State->Journey.lastChain.completed>0) MarkPlaytest(TEXT("role_proposal_used"));
    if(Support.goal>=0) for(auto& Beat:State->Beats)
    { Beat.SupportGoal=Support.goal;Beat.SupportGuard=Support.guard;Beat.SupportNorth=Support.goal==State->Journey.goal; }
    if(Support.goal>=0 && Plan.orders.size()==1 && !Support.guardActs && !Support.followup && State->Beats.Num()==1)
        RememberRetryDefenseAid(State->Beats[0]);
    if(!IsPlaying() && WasPaused) { State->bRealtimeStepping=false;State->bRealtimePauseAfterPlayback=false;State->Realtime.paused=true; }
    Refresh();return true;
}
