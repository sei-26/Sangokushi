#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalAmbushRead.h"
using namespace frontline;

// This is a view of the current command state. It never advances a cycle,
// picks a target, replaces a reservation, or predicts unseen enemies.
void ATacticalField::BuildCommandGuide()
{
    auto& H=State->HUD;const auto& J=State->Journey;
    if(J.stage!=JourneyStage::Battle || IsPlaying()) return;
    auto& Text=H.CommandGuide;
    if(State->bAutoBattle)
    {
        Text=H.bDecisionPaused ? TEXT("節目で停止中。自分で指揮するか、Spaceで武将たちに任せて再開。"):
            RealtimePaused() ? TEXT("武将たちに任せたまま停止中。Spaceで再開できる。"):
            TEXT("武将たちが指揮中。いつでも「自分で指揮する」で采配を引き取れる。");return;
    }
    if(State->Input==ETacticalInput::Move)
    { Text=bRealtimeCommand ? TEXT("地図で行軍先を選ぶ → Spaceで進める。Escで取消。"):
        TEXT("水色の隣接マスを選ぶ。Escで移動先の指定を取消。");return; }
    if(State->Input==ETacticalInput::Lure)
    { Text=TEXT("水色の後退先を選んで誘導を予約 → Cで発動。Escで取消。");return; }
    if(State->Input==ETacticalInput::Position)
    { Text=TEXT("番号のマスを比較し、採用する位置を確定。比較だけでは動かない。");return; }
    if(State->ChainSignal.Armed())
    { Text=TEXT("連鎖は合図待ち。変更・解除は「詳しい采配」から。");return; }
    if(!State->Orders.empty())
    { Text=State->Orders.size()==1 ? TEXT("一隊の戦法も発動できる。Cで実行、取消なら予約を解除。"):
        TEXT("戦法を予約中。Cで連鎖を実行、順番は「詳しい采配」で確認。");return; }
    if(State->bRealtimeStepping || State->bRealtimeChainRequested)
    { Text=TEXT("命令を実行中。完了を待って、次の一手を選ぼう。");return; }
    if(H.AmbushCall==EAmbushCall::Ready)
    {
        Text=gunyuambush::OfferedInChain(*State) ? TEXT("右の「連鎖」で関羽の伏兵を活かせる。"):
            TEXT("関羽を動かすと潜伏が解ける。敵を森へ誘い込もう。");
        return;
    }
    if(H.AmbushCall==EAmbushCall::Waiting)
    { Text=TEXT("関羽は敵が離れたら潜伏する。指示はそのままで大丈夫。");return; }
    if(H.OpeningOrder.Action==EOpeningOrderAction::Solo)
    {
        Text=gunyuambush::OfferedInChain(*State) ?
            TEXT("「連鎖」で森の伏兵まで一気に。「単独」なら仲間の行動を残せる。"):
            TEXT("迷ったら右の「託す」で一隊から。策に触れると参加する隊が分かる。");
        return;
    }
    if(H.bGuardOrder)
    { Text=TEXT("固守中。戦法を使うには「固守解除」から。行動済みなら周期を進めよう。");return; }
    if(H.OfficerReply.Speaker>=0)
    {
        const auto& Card=H.BattleChoices[0];
        if(State->BattleChoices[0].orders.front().tactic==ChainTactic::Ambush && !gunyuambush::Hidden(J,Card.Actor))
        {
            Text=TEXT("未行動の")+Card.Officers+TEXT("は潜伏していない。右の「単独」で隙を作れる。");
            return;
        }
        Text=TEXT("未行動の")+Card.Officers+TEXT("が「")+Card.Techniques+TEXT("」を提案。右の「単独」で任せよう。");
        return;
    }
    if(State->SoloReplyTurn==J.turn && J.lastChain.completed==1 && !H.BattleChoices.IsEmpty())
    {
        bool Ready=false;for(int I=0;I<3;++I) Ready|=TacticChain::Living(J.world,I) && !J.chain.spent[I];
        if(Ready) { Text=TEXT("未行動の仲間が残っている。右の策を見て、次の一手を選ぼう。");return; }
    }
    if(TacticChain::Living(J.world,State->Selected) && J.chain.spent[State->Selected])
    {
        bool Ready=false;for(int I=0;I<3;++I) Ready|=TacticChain::Living(J.world,I) && !J.chain.spent[I];
        Text=Ready ? TEXT("この武将の戦法は行動済み。下の未行動の仲間を選んで指揮できる。"):
            bRealtimeCommand ? TEXT("全員の戦法が行動済み。「1周期進める / .」で双方の進行と次の行動へ。"):
            TEXT("全員の戦法が行動済み。Spaceで指揮を終え、次の行動へ。");return;
    }
    if(!H.BattleChoices.IsEmpty())
    {
        if(H.BattleChoices[0].Attackers.IsEmpty()) { Text=TEXT("右の策を選ぶと、烽火を守るための戦法を発動する。");return; }
        if(H.BattleChoices.Num()==1) { Text=TEXT("今の提案は単独。右の策に触れて参加する隊を確認し、クリックで発動。");return; }
        if(bRealtimeCommand && !H.TeamProposal.IsEmpty())
        {
            const auto& History=State->BattleWatch.History();
            const bool Contact=std::any_of(History.begin(),History.end(),[&](const auto& Notice)
                { return Notice.kind==JourneyNoticeKind::Contact && Notice.army==State->Target && Notice.turn==J.turn; });
            if(Contact)
            {
                const auto& First=H.TeamProposal[0];
                const auto Name=JourneyText(J.world.generals[J.world.armies[First.Actor].general].name);
                Text=Name+TEXT("「")+First.Line+TEXT("」　「連鎖」に触れて続きを聞く。");
                return;
            }
        }
        Text=J.HasGrandStrategy() && !J.battleReview.grand.relievedOn && TacticChain::Living(J.world,6) ?
            TEXT("北へ回す仲間を残すか、今の敵に連鎖を使うか。右の策は選ぶと発動。"):
            TEXT("右の「連鎖」にカーソルを合わせて仲間の策を聞く。クリックで発動。");return;
    }
    if(H.MissionMarch.bVisible)
    {
        if(H.MissionMarch.bCanRelief)
        { Text=TEXT("守りを続けるなら別の隊を選ぼう。交代するなら右で後任を選ぼう。");return; }
        if(H.MissionMarch.bCanIssue)
        { Text=TEXT("右の「")+H.MissionMarch.Label+TEXT("」で行軍を指示。Spaceで再開。");return; }
        if(!H.MarchPoints.IsEmpty())
        { Text=TEXT("行軍計画（V）で行き先と到着後の指示を確認できます。");return; }
        Text=TEXT("右上の「目標を見る」（U）で場所を確認。下の武将で隊を切替。");return;
    }
    Text=bRealtimeCommand ? TEXT("下で武将を選び、地図で相手を選ぶ。Spaceで戦いを進められる。"):
        TEXT("下で武将を選び、地図で相手を選ぶ。Spaceで指揮を終える。");
}
