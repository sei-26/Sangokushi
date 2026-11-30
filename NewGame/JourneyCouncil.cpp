#include "JourneyCouncil.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyStrategyLegacy.hpp"
namespace frontline
{
    bool CanChooseCouncil(const StrategistJourney& j,CouncilAim aim)
    {
        return int(aim)>=1 && int(aim)<=3 && j.grandCampaign &&
            j.CanChooseLuoyangPlan(aim==CouncilAim::Pursuit ? LuoyangPlan::WesternDepot:LuoyangPlan::SouthGate);
    }
    bool ChooseCouncil(StrategistJourney& j,CouncilAim aim)
    {
        if(!CanChooseCouncil(j,aim) || !j.ChooseLuoyangPlan(aim==CouncilAim::Pursuit ? LuoyangPlan::WesternDepot:LuoyangPlan::SouthGate)) return false;
        j.battleReview.campaign.aim=aim;++j.world.revision;return true;
    }
    void ApplyCouncilDeployment(StrategistJourney& j)
    {
        switch(j.battleReview.campaign.aim)
        {
        case CouncilAim::Rescue:j.world.armies[0].tile=j.world.armies[0].target=Campaign::At(8,9);break;
        case CouncilAim::Regroup:
            j.world.armies[1].tile=j.world.armies[1].target=Campaign::At(9,6);
            if(HasLuoyangColumn(j))
            {
                j.world.armies[5].tile=j.world.armies[5].target=Campaign::At(8,7);
                j.world.armies[4].tile=j.world.armies[4].target=Campaign::At(12,7);
            }
            break;
        case CouncilAim::Pursuit:j.world.armies[2].tile=j.world.armies[2].target=Campaign::At(10,9);break;
        default:break;
        }
        if(HasReturningPursuers(j))
        {
            j.world.generals[9].name=U"徐栄の追撃隊";
            j.world.armies[9].tile=j.world.armies[9].target=Campaign::At(8,11);
            j.world.armies[9].arm=Arm::Cavalry;
        }
    }
    bool HasReturningPursuers(const StrategistJourney& j)
    { return j.HasYangrenStrategy() && j.history[CoalitionMission].won && j.history[CoalitionMission].review.campaign.commanderEscaped; }
    void RecordCampaignDecision(StrategistJourney& j,bool won)
    {
        if(won && j.HasCoalitionBattle()) j.battleReview.campaign.commanderEscaped=TacticChain::Living(j.world,GrandCommander);
    }
    std::u32string CouncilMemory(const StrategistJourney& j,int officer)
    {
        if(officer<0 || officer>2) return {};
        const auto& yangren=j.history[YangrenMission];const auto& earned=yangren.review.momentum;
        if(yangren.completed && earned.broken && earned.actor==officer)
        {
            if(!yangren.won) return officer==0 ? U"陽人では敵の旗を崩しても、任務を果たせなかった。今度は兵の帰る道を守りたい。":
                officer==1 ? U"陽人の一手だけでは足りなかった。次は、本隊が通る足場まで引き受ける。":U"陽人の悔しさは残ってる。軍師、今度は最後まで役を果たさせてくれ！";
            return officer==0 ? U"陽人では敵の指揮を崩した。次は、最後の兵が通る道まで見ていたい。":
                officer==1 ? U"陽人で敵の指揮を断った。次は、本隊が通る門前を引き受ける。":U"陽人じゃ俺が敵の旗を崩した！ 次は、逃げる荷駄を押さえてえ。";
        }
        const auto& ford=j.history[CoalitionMission];const auto& c=ford.review.grand.coalition;
        if(ford.completed && ford.won && c.returnedOn && c.rescuedBy==officer)
            return officer==0 ? U"汴水で皆が渡り切るのを見た。今度も、最後の兵まで通したい。":
                officer==1 ? U"汴水の帰路は、足場を保ったから通せた。今回も門前を引き受ける。":
                U"汴水じゃ逃げる兵を帰した。今度は敵の荷駄を逃がしたくねえ。";
        const auto legacy=StrategyLegacyMemory(j,officer);if(!legacy.empty()) return legacy;
        const auto& north=j.history[YellowTurbanMission];const auto& g=north.review.grand;
        if(north.completed && north.won && g.relievedOn && g.leftReturned>0 && g.reliefOfficer==officer)
            return officer==0 ? U"広宗で救った兵の顔を、今も覚えている。":officer==1 ? U"広宗の北道で学んだ。通す道には、残る者が要る。":U"広宗じゃ北へ走った。あの時みてえに、今度も俺を使え！";
        if(ford.completed && !ford.won)
            return officer==0 ? U"汴水の悔しさを、この帰路へ残したくない。":officer==1 ? U"汴水の二の舞にはせぬ。まず、帰る足場を固める。":U"汴水の分まで、今度は俺から仕掛けてえ。";
        return {};
    }
}
