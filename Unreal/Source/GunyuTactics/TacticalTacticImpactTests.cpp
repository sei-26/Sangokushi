#include "TacticalTacticImpact.h"
namespace gunyutacticimpact
{
    bool SmokeTest()
    {
        auto Check=[](bool V,const TCHAR* Why){if(!V)UE_LOG(LogTemp,Error,TEXT("GUNYU_TACTIC_IMPACT_READ: FAIL %s"),Why);return V;};
        FBattleBeat B;B.Kind=EBattleCue::SerpentRoar;B.Actor=2;B.Target=3;B.Combo=1;B.Before.SetNum(5);
        const TCHAR* Names[]={TEXT("劉備"),TEXT("関羽"),TEXT("張飛"),TEXT("黄巾先鋒")};
        for(int I=0;I<4;++I){auto& U=B.Before[I];U.Id=I;U.Troops=2000;U.Morale=90;U.Name=Names[I];U.bEnemy=I==3;}
        B.Before[3].NativeTactic=TEXT("火計");B.Before[3].ThreatenedAllies=TEXT("劉備・張飛");B.Before[3].bNativeTacticThreat=true;
        B.After=B.Before;B.After[3].Troops-=160;B.After[3].bDisordered=true;
        auto U=B.After;
        if(!Check(gunyuresponse::Read(&B,U,.47f).Line.IsEmpty(),TEXT("no suppression result before the real impact")))return false;
        const auto Hit=gunyuresponse::Read(&B,U,.6f);
        if(!Check(Hit.Actor==2 && Hit.Caption.Contains(TEXT("火計の新規発動を抑制")) && Hit.Line.Contains(TEXT("使わせねえ")) && Hit.Sound==gunyuresponse::ESound::Connect,
            TEXT("actual solo disorder uses the threatened tactic and officer's own voice")))return false;
        const auto End=Settled({B});
        if(!Check(End.Actor==2 && End.Reply.Contains(TEXT("劉備・張飛")),TEXT("settled response names allies in the observed pre-command range")))return false;
        B.Combo=2;if(!Check(gunyuresponse::Read(&B,U,.6f).Caption.Contains(TEXT("2連鎖")),TEXT("the new payoff retains actual combo count and sound")))return false;
        B.Before[3].bDisordered=true;if(!Check(Read(B,U).Line.IsEmpty(),TEXT("existing disorder cannot produce a fresh suppression")))return false;
        B.Before[3].bDisordered=false;B.Before[3].bNativeTacticThreat=false;
        if(!Check(Read(B,U).Line.IsEmpty(),TEXT("cooling, out-of-range or unconfirmed threats get no invented prevention claim")))return false;
        B.Before[3].bNativeTacticThreat=true;B.Before[3].Morale=29;
        if(!Check(Read(B,U).Line.IsEmpty(),TEXT("an earlier hand already broke the morale condition")))return false;
        B.Before[3].Morale=90;B.Before[3].Troops=149;
        if(!Check(Read(B,U).Line.IsEmpty(),TEXT("an earlier hand already broke the troop condition")))return false;
        B.Before[3].Troops=2000;
        B.Before[3].NativeTactic=TEXT("鉄壁");B.Before[3].NativeTacticLeft=5;
        if(!Check(Read(B,U).Caption.Contains(TEXT("効果は継続")) && Read(B,U).Line.Contains(TEXT("まだ効いてる")),TEXT("active fortify is never celebrated as removed by disorder")))return false;
        B.Kind=EBattleCue::Stop;if(!Check(Read(B,U).Line.IsEmpty() && Settled({B}).Line.IsEmpty(),TEXT("failed commands cannot suppress a tactic")))return false;
        B.Kind=EBattleCue::SerpentRoar;B.After[3].bDisordered=false;if(!Check(Read(B,U).Line.IsEmpty(),TEXT("damage without new disorder gets no suppression claim")))return false;
        B.After[3].bDisordered=true;B.After[3].Troops=0;if(!Check(Read(B,U).Line.IsEmpty(),TEXT("defeated enemy does not receive a continuing-disorder notice")))return false;
        B.After[3].Troops=1000;U[3].Id=-1;if(!Check(Read(B,U).Line.IsEmpty(),TEXT("an unobserved target has no tactic response")))return false;
        U=B.After;auto Later=B;Later.Kind=EBattleCue::Feint;Later.Before=B.After;Later.After=B.After;Later.After[3].Troops=0;
        if(!Check(Settled({B,Later}).Line.IsEmpty(),TEXT("a later kill supersedes the earlier suppression")))return false;
        Later.After[3].Troops=1000;Later.After[3].bDisordered=false;
        if(!Check(Settled({B,Later}).Line.IsEmpty(),TEXT("a later recovery cannot leave a stale suppression response")))return false;
        UE_LOG(LogTemp,Display,TEXT("GUNYU_TACTIC_IMPACT_READ: PASS (observed threat, actual new disorder, active effects, solo/combo, failed/unseen/cooling and later superseding results)"));return true;
    }
}
