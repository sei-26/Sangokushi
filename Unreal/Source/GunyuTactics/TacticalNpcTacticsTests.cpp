#include "TacticalTrial.h"
#include "JourneySave.hpp"
#include "JourneyNpcTactics.hpp"
#include <memory>
using namespace frontline;
bool PrepareNpcTacticsPreview(ATacticalField& Field,int Variant)
{
    Field.PrepareReliefPreview(0);Field.Issue(ETacticalCommand::Cancel);
    std::vector<std::uint8_t> Bytes;auto S=std::make_unique<JourneySaveData>();
    if(!Field.ExportSession(Bytes) || !DecodeJourneySave(Bytes,*S)) return false;
    auto& J=S->journey;
    J.world.armies[3].tile=J.world.armies[3].target=Campaign::At(11,8);
    J.world.armies[4].tile=J.world.armies[4].target=Campaign::At(9,8);
    for(int I:{3,4}) {J.world.armies[I].troops=2000;J.world.armies[I].morale=90;J.world.armies[I].tacticReadyDay=J.world.armies[I].tacticLeft=0;J.world.armies[I].tacticQueued=false;}
    J.world.generals[J.world.armies[3].general].tactic=Tactic::Fire;
    J.world.generals[J.world.armies[4].general].tactic=Tactic::Fortify;
    J.chain.BeginTurn(J.world);J.RefreshIntelligence();Bytes.clear();
    if(!EncodeJourneySave(*S,Bytes) || !Field.ImportSession(Bytes)) return false;
    Field.SelectOfficer(0);Field.SelectTactic(int(ChainTactic::Feint));Field.SelectAt(J.world.armies[4].tile);
    if(Variant==1) {Field.Issue(ETacticalCommand::EndTurn);Field.Issue(ETacticalCommand::Skip);}
    return true;
}
bool NpcTacticsSmokeTest(ATacticalField& Field)
{
    auto Check=[](bool V,const TCHAR* Why) {if(!V)UE_LOG(LogTemp,Error,TEXT("GUNYU_NPC_TACTICS: FAIL %s"),Why);return V;};
    if(!Check(PrepareNpcTacticsPreview(Field,0),TEXT("a legal field session stages two distinct enemy tactics")))return false;
    const auto& Reads=Field.Presentation().EnemyReads;
    if(!Check(Reads.ContainsByPredicate([](const auto& R){return R.bSelected && R.Counter.Contains(TEXT("戦法：鉄壁"));}),TEXT("observed enemy information displays the actual equipped tactic and conditions")))return false;
    Field.Issue(ETacticalCommand::QueueTactic);Field.Issue(ETacticalCommand::Execute);Field.Issue(ETacticalCommand::Skip);
    std::vector<std::uint8_t> Before,After;auto S=std::make_unique<JourneySaveData>();
    if(!Check(Field.ExportSession(Before) && DecodeJourneySave(Before,*S) && S->journey.lastChain.completed==1 &&
        S->journey.lastChain.events[0].tactic==ChainTactic::Feint,TEXT("a player officer still fires a real solo tactic")))return false;
    for(int I=0;I<3;++I)if(!Check(!TacticChain::Loadout(S->journey.world,I).empty(),TEXT("each controlled officer has tactics")))return false;
    Field.Issue(ETacticalCommand::EndTurn);Field.Issue(ETacticalCommand::Skip);
    if(!Check(Field.ExportSession(After) && DecodeJourneySave(After,*S),TEXT("the actual command cycle can be saved")))return false;
    bool Fired=false;for(const auto& E:S->journey.world.tacticEvents)if(E.general==S->journey.world.armies[4].general && E.tactic==Tactic::Fortify)Fired=true;
    if(!Check(Fired && S->journey.world.armies[4].tacticLeft==5 && S->journey.world.armies[4].tacticReadyDay>S->journey.world.day,
        TEXT("an enemy outside the formerly supported slot fires its real tactic, effect and cooldown")))return false;
    if(!Check(Field.Presentation().EnemyReads.ContainsByPredicate([](const auto& R){return R.Intent.Contains(TEXT("鉄壁 発動中"));}),
        TEXT("the currently observed enemy's actual active effect reaches its battlefield information")))return false;
    if(!Check(Field.ImportSession(After) && Field.ExportSession(Before) && Before==After,TEXT("actual effects and cooldown survive a field save/load without re-firing")))return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_NPC_TACTICS: PASS (player solo, all player loadouts, observed enemy skill, non-special enemy slot, real effects/cost/cooldown and save/load)"));return true;
}
