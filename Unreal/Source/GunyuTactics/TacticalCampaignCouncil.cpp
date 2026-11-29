#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyCouncil.hpp"
using namespace frontline;
void ATacticalField::BuildCampaignCouncil()
{
    auto& H=State->HUD;const auto& J=State->Journey;
    if(!J.grandCampaign || !J.CanChooseLuoyangPlan(LuoyangPlan::SouthGate)) return;
    const TCHAR* Titles[]={TEXT("劉備：兵を帰す道を先に"),TEXT("関羽：門前で陣を整える"),TEXT("張飛：逃げる荷駄を追う")};
    const TCHAR* Voices[]={TEXT("「都へ向かう兵を、最後まで通そう。戻る道も、その門から始まる。」"),
        TEXT("「追うにも、足場が要る。私が前へ出る。本隊が通る門を固めよう。」"),TEXT("「敵に米まで持って逃げられるかよ。俺を先へ出せ、車の鼻先を押さえる！」")};
    const TCHAR* ProposalEffects[]={TEXT("後方から本隊を護衛／劉備は本隊の隣へ"),TEXT("本隊も前方へ／短い進路だが敵後衛が近い"),TEXT("西の荷駄戦／張飛が先回りして退路を塞ぐ")};
    for(int I=0;I<3;++I)
    {
        FTacticalPresentation::FCouncilProposal P;P.Aim=I+1;P.Turn=J.turn;P.Revision=J.world.revision;
        P.Title=Titles[I];P.Voice=Voices[I];P.Effect=ProposalEffects[I];P.bAvailable=CanChooseCouncil(J,CouncilAim(I+1));
        const auto Memory=CouncilMemory(J,I);if(!Memory.empty()) P.Voice=JourneyText(Memory)+TEXT("\n")+P.Voice;
        if(!P.bAvailable) P.Effect=TEXT("孫堅の信頼4以上で、別動の追撃を任される");H.CouncilProposals.Add(MoveTemp(P));
    }
}
bool ATacticalField::UseCampaignCouncil(const FTacticalPresentation::FCouncilProposal& Expected)
{
    const auto Pressed=Expected;Refresh();const auto* Now=State->HUD.CouncilProposals.FindByPredicate([&](const auto& P)
    { return P.bAvailable && P.Aim==Pressed.Aim && P.Turn==Pressed.Turn && P.Revision==Pressed.Revision; });
    if(!Now || !ChooseCouncil(State->Journey,CouncilAim(Pressed.Aim))) return false;
    State->BeforeBattle.reset();State->DialogueIndex=0;
    if(!State->Journey.CanPrepare(State->PreparationChoice) && State->Journey.CanPrepare(0)) State->PreparationChoice=0;
    State->Report=Pressed.Title+TEXT("。この案を採り、次戦の配置と役目に残す。");
    MarkPlaytest(TEXT("council_")+FString::FromInt(Pressed.Aim));Refresh();CheckpointJourney(true);return true;
}
