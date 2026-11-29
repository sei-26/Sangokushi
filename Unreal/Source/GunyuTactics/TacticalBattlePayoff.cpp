#include "TacticalMissionResponse.h"
#include "TacticalCinematicStyle.h"
namespace gunyumission
{
    gunyuresponse::FRead ReadTacticalPayoff(const TArray<FBattleBeat>& Beats)
    {
        gunyuresponse::FRead R;if(Beats.IsEmpty()) return R;
        auto Seen=[](const TArray<FVisualUnit>& U,int I){return U.IsValidIndex(I) && U[I].Id==I;};
        const auto& Final=Beats.Last();int Steps=0;
        for(const auto& B:Beats) if(B.Kind!=EBattleCue::Stop && gunyucinema::IsTactic(B.Kind)) ++Steps;
        for(const auto& B:Beats)
        {
            if(!gunyucinema::IsTactic(B.Kind) || B.Kind==EBattleCue::Stop || B.Actor<0 || B.Actor>2 ||
                !Seen(B.Before,B.Actor) || !Seen(Final.After,B.Actor) || Final.After[B.Actor].Troops<=0 ||
                !Seen(B.Before,B.Target) || !Seen(B.After,B.Target)) continue;
            const auto& A=B.Before[B.Target];const auto& Z=B.After[B.Target];
            if(!A.bEnemy || A.Troops<=0 || Z.bEnemy!=A.bEnemy) continue;
            const bool Opened=Z.Troops<=0 || !A.Position.Equals(Z.Position,1) || (!A.bDisordered && Z.bDisordered);
            if(!Opened) continue;
            bool MainAdvanced=false,TookGround=false;
            if(Seen(B.Before,5) && Seen(Final.After,5) && !B.Before[5].bEnemy && !Final.After[5].bEnemy && Final.After[5].Troops>0)
                MainAdvanced=FVector::DistSquared2D(A.Position,B.Before[5].Position)<=320*320 &&
                    FVector::DistSquared2D(B.Before[5].Position,Final.After[5].Position)>1;
            for(int I=0;I<3;++I) if(Seen(B.Before,I) && Seen(Final.After,I) && !Final.After[I].bEnemy && Final.After[I].Troops>0 &&
                !B.Before[I].Position.Equals(Final.After[I].Position,1) && FVector::DistSquared2D(Final.After[I].Position,A.Position)<25)
                TookGround=true;
            if(!MainAdvanced && !TookGround) continue;
            R.Actor=B.Actor;R.Speaker=Final.After[B.Actor].Name;
            R.Caption=MainAdvanced ? TEXT("策で前路が開いた ／ 本隊が前進"):TEXT("策で敵を崩し、その場所を奪った");
            const TCHAR* Lines[]={TEXT("開いた道を、皆が進んでいる。軍師、君の合図が届いた！"),TEXT("崩した場所へ旗が進んだ。軍師、この一手を次へつなごう。"),TEXT("見たか、俺たちの旗が前へ出たぞ！ 軍師、次はどこを開く！")};
            R.Line=Lines[R.Actor];R.Reply=Steps>1 ? TEXT("主人公「皆の策が、一本の道になった。残る仲間も、頼む！」"):TEXT("主人公「一隊で道を開けた。残る二人で、この先を支える！」");
            R.Sound=Steps>=3 ? gunyuresponse::ESound::Combo3:Steps==2 ? gunyuresponse::ESound::Combo2:gunyuresponse::ESound::Connect;
            R.Weight=1;return R;
        }
        return R;
    }
    bool TacticalPayoffSmokeTest()
    {
        FBattleBeat B;B.Kind=EBattleCue::Breakthrough;B.Actor=2;B.Target=3;B.Before.SetNum(6);B.After.SetNum(6);
        for(int I:{2,3,5}) {B.Before[I].Id=B.After[I].Id=I;B.Before[I].Troops=B.After[I].Troops=1000;}
        B.Before[3].bEnemy=B.After[3].bEnemy=true;B.Before[3].Position=FVector(200,0,0);B.After[3].Position=FVector(400,0,0);
        B.After[5].Position=FVector(200,0,0);
        if(ReadTacticalPayoff({B}).Actor!=2) return false;
        B.After[5].Position=FVector::ZeroVector;if(!ReadTacticalPayoff({B}).Line.IsEmpty()) return false;
        B.After[5].Position=FVector(200,0,0);B.Before[3].Id=-1;if(!ReadTacticalPayoff({B}).Line.IsEmpty()) return false;
        B.Before[3].Id=3;B.Kind=EBattleCue::Stop;return ReadTacticalPayoff({B}).Line.IsEmpty();
    }
}
