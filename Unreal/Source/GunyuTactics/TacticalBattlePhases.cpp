#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyLuoyangGate.hpp"
#include "JourneyXuzhouRead.hpp"
using namespace frontline;
void ATacticalField::BuildBattlePhases()
{
    auto& H=State->HUD;const auto& J=State->Journey;
    if(J.stage!=JourneyStage::Battle) return;
    const auto& G=J.battleReview.grand;
    if(HasLuoyangColumn(J))
    { H.BattlePhases={TEXT("南門開放"),TEXT("本隊通過"),TEXT("入城")};H.BattlePhase=J.world.tiles[J.goal].owner!=0 ? 0:
        (J.battleReview.campaign.columnPacing && ReadLuoyangEntry(J).safe) || J.world.MapDistance(J.world.armies[5].tile,LuoyangEntry)<=2 ? 2:1; }
    else if(J.HasXuzhou())
    {
        const auto R=ReadXuzhouRelief(J);H.BattlePhases={TEXT("包囲突破"),TEXT("辻の維持"),TEXT("援軍入城")};
        H.BattlePhase=!G.openedOn ? 0:(R.reason==XuzhouStop::Ready && R.route.size()<=3) || R.reason==XuzhouStop::Arrived ? 2:1;
    }
    else if(J.HasGrandStrategy())
    {
        const bool North=G.approach==GrandApproach::RelieveLeft;
        H.BattlePhases={G.approach==GrandApproach::None ? TEXT("方針"):North ? TEXT("北の救援"):TEXT("中央突破"),North ? TEXT("前陣合流"):TEXT("本隊合流"),TEXT("本陣")};
        H.BattlePhase=G.ralliedOn ? 2:(G.openedOn || (North && G.relievedOn)) ? 1:0;
    }
    else if(J.HasCoalitionBattle())
    {
        if(J.coalitionPlan==CoalitionPlan::Protect)
        { H.BattlePhases={TEXT("援軍救出"),TEXT("二隊帰還"),TEXT("旗の確保")};H.BattlePhase=CoalitionReturnReached(J.world,5) && CoalitionReturnReached(J.world,6) ? 2:G.coalition.rescuedOn ? 1:0; }
        else { H.BattlePhases={TEXT("渡河合流"),TEXT("共同攻勢"),TEXT("本陣")};H.BattlePhase=G.ralliedOn ? 2:G.openedOn ? 1:0; }
    }
    else if(J.HasYangrenStrategy())
    {
        const bool Forest=G.yangren.approach==YangrenApproach::Forest;
        H.BattlePhases={G.yangren.approach==YangrenApproach::None ? TEXT("戦い方"):Forest ? TEXT("森の先鋒"):TEXT("南道"),TEXT("孫堅合流"),TEXT("反撃撃退")};
        H.BattlePhase=G.yangren.counterOn ? 2:Forest ? (J.YangrenFirstChargeBroken() ? 1:0):(J.SunJianAtRally() || G.openedOn ? 1:0);
    }
    else if(J.mission==0 && !J.HasConvoy())
    {
        H.BattlePhases={TEXT("出口へ"),TEXT("道を開く"),TEXT("離脱")};
        for(int A=0;A<3;++A) if(TacticChain::Living(J.world,A) && J.world.MapDistance(J.world.armies[A].tile,J.goal)<=2)
        { H.BattlePhase=J.intelligence[0].visible[J.goal] && !J.intelligence[0].EnemyNear(J.world,J.goal,1) ? 2:1;break; }
    }
}
