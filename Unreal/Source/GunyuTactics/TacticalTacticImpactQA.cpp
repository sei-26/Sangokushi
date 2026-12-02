#include "TacticalTrial.h"
#include "TacticalTacticImpact.h"
#include "JourneySave.hpp"
#include <memory>
using namespace frontline;
bool PrepareTacticReadPreview(ATacticalField&,int);
namespace
{
    bool Prepare(ATacticalField& Field,int Mode)
    {
        if(!PrepareTacticReadPreview(Field,0))return false;
        std::vector<std::uint8_t> Bytes;auto S=std::make_unique<JourneySaveData>();
        if(!Field.ExportSession(Bytes) || !DecodeJourneySave(Bytes,*S))return false;
        auto& J=S->journey;
        const int Places[]={Campaign::At(9,9),Campaign::At(7,6),Campaign::At(8,8),Campaign::At(9,8),Campaign::At(13,4)};
        for(int I=0;I<5;++I)J.world.armies[I].tile=J.world.armies[I].target=Places[I];
        J.world.armies[3].troops=4000;J.world.armies[3].morale=90;
        J.world.generals[J.world.armies[3].general].tactic=Mode==1 ? Tactic::Fortify:Tactic::Fire;
        J.chain.BeginTurn(J.world);if(Mode==3)J.chain.disordered[3]=true;
        J.RefreshIntelligence();Bytes.clear();if(!EncodeJourneySave(*S,Bytes) || !Field.ImportSession(Bytes))return false;
        if(Mode==1 || Mode==2){Field.Issue(ETacticalCommand::EndTurn);Field.Issue(ETacticalCommand::Skip);}
        Field.SelectOfficer(2);Field.SelectTactic(int(ChainTactic::SerpentRoar));Field.SelectAt(J.world.armies[3].tile);
        return true;
    }
    void Execute(ATacticalField& Field,bool Combo=false)
    {
        if(Combo){Field.SelectOfficer(0);Field.SelectTactic(int(ChainTactic::Feint));Field.Issue(ETacticalCommand::QueueTactic);Field.SelectOfficer(2);Field.SelectTactic(int(ChainTactic::Disrupt));}
        Field.Issue(ETacticalCommand::QueueTactic);Field.Issue(ETacticalCommand::Execute);
    }
}
bool PrepareTacticImpactPreview(ATacticalField& Field,int View)
{
    if(!Prepare(Field,View==3 || View==4 ? 1:0))return false;
    Execute(Field,View==5);
    if(!Field.IsPlaying())return false;
    if(View==2 || View==4 || View==5)Field.Issue(ETacticalCommand::Skip);
    else Field.AdvancePresentation(Field.CurrentBeat()->Duration*(View==0 ? .2f:.6f));
    return true;
}
bool TacticImpactSmokeTest(ATacticalField& Field)
{
    const bool SavedLegacy=Field.bLegacyJourney;
    auto Check=[](bool V,const TCHAR* Why){if(!V)UE_LOG(LogTemp,Error,TEXT("GUNYU_TACTIC_IMPACT: FAIL %s"),Why);return V;};
    if(!gunyutacticimpact::SmokeTest() || !Check(Prepare(Field,0),TEXT("legal observed fire threat setup")))return false;
    std::vector<std::uint8_t> Initial,Before,After;Field.ExportSession(Initial);
    Execute(Field);
    if(!Check(Field.IsPlaying() && gunyuresponse::Read(Field.CurrentBeat(),Field.VisualUnits(),Field.BeatProgress()).Line.IsEmpty() && Field.ReadMissionResponse().Line.IsEmpty(),TEXT("no future suppression before impact")))return false;
    Field.AdvancePresentation(Field.CurrentBeat()->Duration*.6f);
    const auto Hit=gunyuresponse::Read(Field.CurrentBeat(),Field.VisualUnits(),Field.BeatProgress());
    if(!Check(Hit.Caption.Contains(TEXT("火計の新規発動を抑制")),TEXT("real solo roar receives its tactic-specific payoff")))return false;
    if(!Check(!Field.ExportSession(After),TEXT("in-flight saving remains blocked")))return false;
    for(int I=0;I<8;++I){gunyuresponse::Read(Field.CurrentBeat(),Field.VisualUnits(),Field.BeatProgress());Field.ReadTacticCinema();Field.ReadMissionResponse();}
    Field.Issue(ETacticalCommand::Skip);const auto Settled=Field.ReadMissionResponse();
    if(!Check(Settled.Caption.Contains(TEXT("火計")) && Settled.Reply.Contains(TEXT("張飛")),TEXT("skip publishes the actual result and pre-command threatened ally")))return false;
    Field.ExportSession(Before);
    if(!Field.ImportSession(Initial))return false;Execute(Field);Field.Issue(ETacticalCommand::Skip);Field.ExportSession(After);
    if(!Check(Before==After,TEXT("repeated impact reads and partial animation match immediate skip's exact authoritative outcome")))return false;
    auto S=std::make_unique<JourneySaveData>();if(!DecodeJourneySave(Before,*S))return false;
    const auto& Enemy=S->journey.world.armies[3];
    if(!Check(S->journey.chain.disordered[3] && Enemy.troops>=150 && Enemy.morale>=30 && Enemy.tacticLeft==0 && Enemy.tacticReadyDay<=S->journey.world.day,
        TEXT("disorder is the real blocking condition, not low resources or cooldown")))return false;
    if(!Check(Field.ImportSession(Before) && Field.ReadMissionResponse().Line.IsEmpty() && Field.ExportSession(After) && Before==After,
        TEXT("loading actual progress clears the celebration and preserves the real suppression")))return false;
    Field.Issue(ETacticalCommand::EndTurn);Field.Issue(ETacticalCommand::Skip);
    Field.ExportSession(After);if(!DecodeJourneySave(After,*S))return false;
    bool Fire=false;for(const auto& E:S->journey.world.tacticEvents)if(E.general==S->journey.world.armies[3].general && E.tactic==Tactic::Fire)Fire=true;
    if(!Check(!Fire,TEXT("new disorder really prevents the enemy's native cast in the next command cycle")))return false;
    if(!Check(Prepare(Field,1),TEXT("actual fortify cast setup")))return false;
    Execute(Field);Field.AdvancePresentation(Field.CurrentBeat()->Duration*.6f);
    if(!Check(gunyuresponse::Read(Field.CurrentBeat(),Field.VisualUnits(),Field.BeatProgress()).Caption.Contains(TEXT("鉄壁の効果は継続")),TEXT("real active fortify is not falsely removed")))return false;
    Field.Issue(ETacticalCommand::Skip);Field.ExportSession(After);if(!DecodeJourneySave(After,*S))return false;
    if(!Check(S->journey.world.armies[3].tacticLeft>0 && Field.ReadMissionResponse().Caption.Contains(TEXT("継続")),TEXT("actual effect remains and settled line agrees")))return false;
    for(int Mode:{2,3})
    {
        if(!Prepare(Field,Mode))return false;Execute(Field);Field.Issue(ETacticalCommand::Skip);
        if(!Check(Field.ReadMissionResponse().Line.IsEmpty(),TEXT("witnessed cooldown and existing disorder cannot create a false tactic payoff")))return false;
    }
    if(!Prepare(Field,0))return false;Execute(Field,true);Field.AdvancePresentation(3+Field.CurrentBeat()->Duration*.6f);
    if(!Check(Field.CurrentBeat() && Field.CurrentBeat()->Combo==2 && gunyuresponse::Read(Field.CurrentBeat(),Field.VisualUnits(),Field.BeatProgress()).Caption.Contains(TEXT("2連鎖成立 / 火計")),TEXT("actual feint-to-disrupt combo retains count and tactic payoff")))return false;
    Field.AdvancePresentation(20);
    if(!Check(Field.ReadMissionResponse().Caption.Contains(TEXT("火計")),TEXT("natural completion publishes the same kind of payoff as skip")))return false;
    Field.AdvancePresentation(5);
    if(!Check(Field.ReadMissionResponse().Line.IsEmpty(),TEXT("nonblocking response expires without another confirmation")))return false;
    Field.bLegacyJourney=SavedLegacy;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_TACTIC_IMPACT: PASS (actual solo/combo suppression, next-cycle cast blocked, active fortify, cooldown/disorder exclusions, playback privacy, immutable read/skip, save/load and expiry)"));return true;
}
