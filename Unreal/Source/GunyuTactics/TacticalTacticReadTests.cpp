#include "TacticalTrial.h"
#include "JourneySave.hpp"
#include <memory>
using namespace frontline;
bool PrepareNpcTacticsPreview(ATacticalField&,int);
bool PrepareTacticReadPreview(ATacticalField& Field,int Variant)
{
    if(!PrepareNpcTacticsPreview(Field,0))return false;
    std::vector<std::uint8_t> B;auto S=std::make_unique<JourneySaveData>();
    if(!Field.ExportSession(B) || !DecodeJourneySave(B,*S))return false;
    S->journey.world.tacticEvents.clear();
    // This staged before-cast scene resets the native cooldowns. Discard the
    // real cast receipts generated while preparing its source battlefield too.
    S->journey.reports.clear();
    // Keep a genuine sight line to the approaching caster. The original relief
    // battlefield can hide this cell behind its forest.
    for(int Y=7;Y<=9;++Y)for(int X=7;X<=12;++X)
        S->journey.world.tiles[Campaign::At(X,Y)].terrain=Terrain::Plain;
    if(Variant==2)S->journey.chain.disordered[3]=true;
    S->journey.RefreshIntelligence();
    B.clear();if(!EncodeJourneySave(*S,B) || !Field.ImportSession(B))return false;
    if(Variant==1 || Variant==3){Field.Issue(ETacticalCommand::EndTurn);Field.Issue(ETacticalCommand::Skip);}
    B.clear();if(!Field.ExportSession(B) || !DecodeJourneySave(B,*S))return false;
    Field.SelectAt(S->journey.world.armies[Variant==1 ? 4:3].tile);return true;
}
bool TacticReadSmokeTest(ATacticalField& Field)
{
    auto Check=[](bool V,const TCHAR* Why){if(!V)UE_LOG(LogTemp,Error,TEXT("GUNYU_TACTIC_READ: FAIL %s"),Why);return V;};
    if(!Check(PrepareTacticReadPreview(Field,0),TEXT("legal battlefield setup")))return false;
    auto Selected=[&Field](){return Field.Presentation().EnemyReads.FindByPredicate([](const auto& R){return R.bSelected;});};
    const auto* R=Selected();
    if(R)UE_LOG(LogTemp,Display,TEXT("GUNYU_TACTIC_READ_SETUP: %s / %s / hero range=%d"),*R->TacticThreat,*R->Counter,Field.Presentation().ThreatCells.Contains(Campaign::At(8,8)));
    if(!Check(R && R->TacticThreat.Contains(TEXT("火計")) && R->TacticThreat.Contains(TEXT("劉備")) && R->Counter.Contains(TEXT("2マス")) &&
        Field.Presentation().ThreatCells.Contains(Campaign::At(8,8)),TEXT("observed fire approach names the threatened ally and adds its potential range")))return false;
    std::vector<std::uint8_t> Before,After;Field.ExportSession(Before);
    Field.Summary();Field.Detail();Field.Presentation();Field.ExportSession(After);
    if(!Check(Before==After && Field.Presentation().NpcTacticNotice.IsEmpty(),TEXT("inspecting the threat spends nothing and invents no cast")))return false;
    const auto OldThreat=R->TacticThreat;
    Field.Issue(ETacticalCommand::EndTurn);
    if(!Check(Field.IsPlaying() && Field.Presentation().NpcTacticNotice.IsEmpty() && Selected() && Selected()->TacticThreat==OldThreat,
        TEXT("actual future casts and effects remain hidden until movement/combat playback completes")))return false;
    Field.Issue(ETacticalCommand::Skip);
    if(!Check(Field.Presentation().NpcTacticNotice.Contains(TEXT("火計")) && Field.Presentation().NpcTacticNotice.Contains(TEXT("鉄壁")),
        TEXT("both actually observed casts remain visible despite the objective's later report")))return false;
    auto S=std::make_unique<JourneySaveData>();Field.ExportSession(After);if(!DecodeJourneySave(After,*S))return false;
    Field.SelectAt(S->journey.world.armies[3].tile);R=Selected();
    if(!Check(R && R->TacticThreat.Contains(TEXT("目撃から再使用")),TEXT("an actually witnessed fire cast gives a public cooldown estimate")))return false;
    Field.SelectAt(S->journey.world.armies[4].tile);R=Selected();
    if(!Check(R && R->TacticThreat.Contains(TEXT("発動中")) && R->Counter.Contains(TEXT("混乱では解除されない")),
        TEXT("an active brace is distinguished from a new cast that can be stopped")))return false;
    Field.ExportSession(After);const auto Notice=Field.Presentation().NpcTacticNotice;
    if(!Check(Field.ImportSession(After) && Field.Presentation().NpcTacticNotice==Notice && Field.ExportSession(Before) && Before==After,
        TEXT("dated cast receipts and immutable range estimates survive real save/load")))return false;
    if(!Check(PrepareTacticReadPreview(Field,2) && Selected() && Selected()->TacticThreat.Contains(TEXT("混乱")),TEXT("the public disrupted state explains suppression before the real cycle")))return false;
    Field.Issue(ETacticalCommand::EndTurn);Field.Issue(ETacticalCommand::Skip);
    if(!Check(!Field.Presentation().NpcTacticNotice.Contains(TEXT("火計")),TEXT("a suppressed fire caster generates no false activation notice")))return false;
    UE_LOG(LogTemp,Display,TEXT("GUNYU_TACTIC_READ: PASS (named observed threat, area, immutable reads, playback privacy, actual cast receipts, active versus disrupted, save/load and real suppression)"));return true;
}
