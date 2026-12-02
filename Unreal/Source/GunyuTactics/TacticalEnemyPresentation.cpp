#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyEnemyDoctrine.hpp"
#include "JourneyEpisode.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyBattleMomentum.hpp"
#include "JourneyTacticRead.hpp"

void ATacticalField::ToggleThreatOverlay()
{
    if (IsPlaying() || State->Journey.stage != frontline::JourneyStage::Battle) return;
    State->bThreatOverlay = !State->bThreatOverlay;
    Refresh();
}

void ATacticalField::BuildEnemyPresentation()
{
    const auto& J = State->Journey;
    auto& H = State->HUD;
    H.bThreatOverlay = State->bThreatOverlay;
    H.EnemyPlanHint.Reset();
    H.NpcTacticNotice=JourneyText(frontline::ReadNpcTacticNotice(J));
    H.EnemyCounter = TEXT("敵の札を選ぶと、対処のヒントと推定攻撃圏を表示。");
    for (const auto& Plan : J.ReadEnemyPlans())
    {
        const auto* Seen = J.intelligence[0].Find(Plan.army);
        if (!Seen || !Seen->current) continue;
        FEnemyReadPresentation Read;
        Read.Tile = Seen->observed.tile;
        Read.Name = JourneyText(J.world.generals[Seen->observed.general].name);
        Read.Intent = JourneyText(frontline::EnemyIntentName(Plan.intent));
        Read.Counter = JourneyText(frontline::EnemyIntentCounter(Plan.intent));
        const frontline::JourneyEnemyContext Context{J.Definition().kind,J.goal,J.Definition().secondGoal,J.enemyPolicy,J.HasConvoy(),J.campaignFlow,J.HasSunJian(),J.depotInterception};
        const FString DoctrineHint=JourneyText(frontline::EnemyDoctrineHint(Plan,Context));
        if(!DoctrineHint.IsEmpty()) Read.Counter=DoctrineHint;
        if (Seen->observed.stance == battle::Stance::Guard && Plan.intent != frontline::JourneyEnemyIntent::Recover)
            Read.Counter = TEXT("固守中は誘導できない。牽制→崩し、または固有戦法で崩そう。");
        if(J.campaignFlow && Plan.intent==frontline::JourneyEnemyIntent::Guard && Plan.next!=Plan.from)
        { Read.Intent=TEXT("包囲を避けて再配置する見込み");Read.Counter=TEXT("移動できれば固守が緩む。混乱で足を止め、挟撃する手もある。"); }
        if(Read.Name==JourneyText(frontline::EpisodeSpeakerName(frontline::ZhangLiang)))
            Read.Counter+=TEXT("\n張梁は士気が落ちると鼓舞。混乱で発動を止められる。");
        if(J.HasSunJian() && Plan.army==3)
            Read.Counter=TEXT("呂布は平地で接敵すると騎兵突撃。森へ引くか、混乱で発動を止めよう。");
        if(J.HasGrandStrategy() && Plan.army==4 && Plan.role==frontline::JourneyEnemyRole::Counterattack &&
           (Plan.target==frontline::GrandNorthPass || Plan.targetArmy==6))
        {
            Read.Intent=TEXT("中央への集中を見て、北へ転進する見込み");
            Read.Counter=TEXT("中央へ二隊以上が見え、北が手薄。北へ一隊を残すか、転進する別隊を止めよう。混乱中や接敵中は回り込めない。");
        }
        if(J.HasYangrenStrategy() && Plan.army==8 && Plan.intent==frontline::JourneyEnemyIntent::Counterattack)
        {
            if(Plan.targetArmy>=0 && Plan.targetArmy<3)
            {
                Read.Intent=JourneyText(J.world.generals[J.world.armies[Plan.targetArmy].general].name)+TEXT("の孤立を狙う見込み");
                Read.Counter=TEXT("味方の隣へ戻すか、森で騎兵を受ける。強い一隊を離して置くだけでは孫堅を守れない。");
            }
            else { Read.Intent=TEXT("孫堅の旗へ反撃する見込み");Read.Counter=TEXT("本隊のそばで支え合い、騎兵を混乱か戦意低下へ。孤立した隊へ狙いを変えることもある。"); }
        }
        const auto Native=J.world.generals[Seen->observed.general].tactic;
        Read.Counter+=TEXT("\n戦法：")+JourneyText(frontline::TacticName(Native))+TEXT("。士気30以上・発動で15消費。混乱中は不可、再使用は30更新後。\n")+
            JourneyText(frontline::TacticDescription(Native)).Replace(TEXT("日間"),TEXT("更新"));
        if(Seen->observed.tacticLeft>0) Read.Intent+=TEXT(" ／ ")+JourneyText(frontline::TacticName(Native))+TEXT(" 発動中");
        Read.bSelected = Plan.army == State->Target;
        if(frontline::HasLuoyangColumn(J) && J.world.tiles[J.goal].owner==0 && Plan.role==frontline::JourneyEnemyRole::Reserve)
        { Read.Intent=TEXT("門を捨て、東へ退く見込み");Read.Counter=TEXT("追撃へ全員を回すと門前が空く。本隊を先に通すか、追う隊だけを分けよう。"); }
        const auto TacticRead=frontline::ReadNpcTacticThreat(J,Plan);
        Read.TacticThreat=JourneyText(TacticRead.summary);
        if(!Read.TacticThreat.IsEmpty()) Read.Counter=JourneyText(TacticRead.counter)+TEXT("\n")+Read.Counter+TEXT("\n")+JourneyText(TacticRead.detail);
        if (Read.bSelected)
        {
            if(J.battleReview.momentum.tracked && (frontline::MomentumSources&(1<<Plan.army)))
            {
                Read.Intent+=TEXT(" ／ 指揮の旗");
                FString Hint;
                if(J.battleReview.momentum.broken&(1<<Plan.army)) Hint=TEXT("この旗の波及は使用済み。回復しても同じ旗からは再発生しない。");
                else
                {
                    const int Nearby=frontline::ReadBattleMomentumNeighbours(J,Plan.army);FString Names;
                    for(int A=3;A<11;++A) if(Nearby&(1<<A))
                    {
                        const auto* C=J.intelligence[0].Find(A);
                        if(!Names.IsEmpty()) Names+=TEXT("・");
                        Names+=JourneyText(J.world.generals[C->observed.general].name);
                    }
                    Hint=Names.IsEmpty() ? TEXT("指揮の旗。撃破か士気25以下で崩せる。捕捉中の波及先はなし。"):
                        TEXT("旗を崩せば、")+Names+TEXT("へ士気−12と隙（見込み）。");
                    Hint+=TEXT("\n撃破または士気25以下で、周囲3マスの同勢力へ一度だけ波及。戦法後の位置と生残で変わる。");
                }
                Read.Counter=Hint+TEXT("\n")+Read.Counter;
            }
            H.EnemyCounter = Read.Counter;
            H.EnemyPlanHint=DoctrineHint;
            H.ThreatFrom = Plan.from; H.ThreatNext = Plan.next;
            for (int Tile : Plan.danger) H.ThreatCells.Add(Tile);
            for (int Tile : TacticRead.area) H.ThreatCells.AddUnique(Tile);
        }
        H.EnemyReads.Add(MoveTemp(Read));
    }
    if (H.EnemyReads.IsEmpty()) H.EnemyCounter = TEXT("現在視認している敵はいない。視界外の状況は不明。");
}
