#include "TacticalTacticImpact.h"
#include "TacticalCinematicStyle.h"
#include "JourneyTacticRead.hpp"
#include "StrategistJourney.hpp"
namespace gunyutacticimpact
{
    namespace
    {
        bool Known(const TArray<FVisualUnit>& Units,int Id)
        { return Units.IsValidIndex(Id) && Units[Id].Id==Id; }
        FString Text(const std::u32string& Value)
        {
            FString R;for(auto C:Value)
            {
                if(C<=0xffff)R.AppendChar(TCHAR(C));
                else {const uint32 Pair=uint32(C)-0x10000;R.AppendChar(TCHAR(0xd800+(Pair>>10)));R.AppendChar(TCHAR(0xdc00+(Pair&0x3ff)));}
            }
            return R;
        }
    }
    void Capture(const frontline::StrategistJourney& J,TArray<FVisualUnit>& Units)
    {
        for(const auto& Plan:J.ReadEnemyPlans())
        {
            if(!Known(Units,Plan.army))continue;
            const auto* Contact=J.intelligence[0].Find(Plan.army);
            if(!Contact || !Contact->current || Contact->observed.arm==frontline::Arm::Transport)continue;
            auto& U=Units[Plan.army];const auto& A=Contact->observed;
            if(A.general<0 || A.general>=int(J.world.generals.size()))continue;
            const auto R=frontline::ReadNpcTacticThreat(J,Plan);
            U.NativeTactic=Text(frontline::TacticName(J.world.generals[A.general].tactic));
            U.NativeTacticLeft=A.tacticLeft;
            U.bNativeTacticThreat=R.state==frontline::NpcTacticReadState::InRange || R.state==frontline::NpcTacticReadState::Approaching;
            if(U.bNativeTacticThreat)for(int Id:R.targets)
            {
                if(!Known(Units,Id) || Units[Id].bEnemy || Units[Id].Troops<=0)continue;
                if(!U.ThreatenedAllies.IsEmpty())U.ThreatenedAllies+=TEXT("・");
                U.ThreatenedAllies+=Units[Id].Name;
                if(U.ThreatenedAllies.Len()>16)break;
            }
        }
    }
    gunyuresponse::FRead Read(const FBattleBeat& B,const TArray<FVisualUnit>& Visible)
    {
        gunyuresponse::FRead R;const int A=B.Actor,T=B.Target;
        if(!gunyucinema::IsTactic(B.Kind) || B.Kind==EBattleCue::Stop || A<0 || A>2 || T<3 ||
            !Known(B.Before,A) || !Known(B.After,A) || !Known(Visible,A) ||
            B.Before[A].bEnemy || B.After[A].bEnemy || Visible[A].bEnemy || B.Before[A].Troops<=0 || B.After[A].Troops<=0 ||
            !Known(B.Before,T) || !Known(B.After,T) || !Known(Visible,T))return R;
        const auto& Before=B.Before[T];const auto& After=B.After[T];
        if(!Before.bEnemy || !After.bEnemy || !Visible[T].bEnemy || Before.Troops<=0 || After.Troops<=0 ||
            Before.bDisordered || !After.bDisordered || Before.NativeTactic.IsEmpty() ||
            (!Before.bNativeTacticThreat && Before.NativeTacticLeft<=0))return R;
        // Earlier hands can already have broken the observed casting condition.
        if(Before.NativeTacticLeft<=0 && (Before.Troops<150 || Before.Morale<30))return R;
        R.Actor=A;R.Speaker=B.After[A].Name;R.Weight=1;
        R.Sound=B.Combo>=3 ? gunyuresponse::ESound::Combo3:B.Combo==2 ? gunyuresponse::ESound::Combo2:gunyuresponse::ESound::Connect;
        if(Before.NativeTacticLeft>0)
        {
            R.Caption=TEXT("敵は混乱 ／ ")+Before.NativeTactic+TEXT("の効果は継続");
            const TCHAR* Lines[]={TEXT("号令は乱れた。でも、すでに効いている戦法は残る。軍師、受け方を選ぼう！"),
                TEXT("混乱させたが、発動済みの備えは消えぬ。軍師、攻めどころを見極めよ。"),
                TEXT("乱してやった！ だが、さっきの戦法はまだ効いてる。軍師、次はどうする！")};
            R.Line=Lines[A];R.Reply=TEXT("主人公「新しい発動は抑えた。続いている効果には、別の手を考えよう！」");
        }
        else
        {
            R.Caption=Before.NativeTactic+TEXT("の新規発動を抑制");
            const TCHAR* Lines[]={TEXT("敵の号令が乱れた！ 軍師、今のうちに皆を動かそう。"),
                TEXT("敵の戦法を抑える隙は作った。軍師、次は退かせるか、攻めるか。"),
                TEXT("よし、戦法を使わせねえ！ 軍師、この隙に畳みかけるか！")};
            R.Line=Lines[A];
            R.Reply=Before.ThreatenedAllies.IsEmpty() ? TEXT("主人公「混乱している間が好機だ。離れるか、次の一手をつなごう！」"):
                TEXT("主人公「")+Before.ThreatenedAllies+TEXT("が届く位置にいた。離すか、攻めるか――この隙を使おう！」");
        }
        return R;
    }
    gunyuresponse::FRead Settled(const TArray<FBattleBeat>& Beats)
    {
        if(Beats.IsEmpty())return {};
        for(int I=Beats.Num()-1;I>=0;--I)
        {
            const auto& B=Beats[I];const auto& Final=Beats.Last().After;
            if(!Known(Final,B.Target) || Final[B.Target].Troops<=0 || !Final[B.Target].bDisordered)continue;
            auto R=Read(B,Final);if(!R.Line.IsEmpty())
            {
                if(B.Combo>=2)R.Caption=FString::Printf(TEXT("%d連鎖成立 / "),B.Combo)+R.Caption;
                return R;
            }
        }
        return {};
    }
}
