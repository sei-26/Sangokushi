#include "TacticalOpeningRescue.h"

namespace gunyuopening
{
    namespace
    {
        float Ease(float T,float A,float B) { return FMath::SmoothStep(A,B,T); }
        FVector2f Along(const FVector2f* P,int Count,float T)
        {
            // Arc-length motion keeps the convoy steady through the bend.
            float Length=0;
            for(int I=1;I<Count;++I)Length+=(P[I]-P[I-1]).Size();
            float Remaining=FMath::Clamp(T,0.f,1.f)*Length;
            for(int I=1;I<Count;++I)
            {
                const float Segment=(P[I]-P[I-1]).Size();
                if(Remaining<=Segment)return FMath::Lerp(P[I-1],P[I],Remaining/Segment);
                Remaining-=Segment;
            }
            return P[Count-1];
        }
    }
    FVector2f FlankPosition(float T)
    {
        const FVector2f Points[]={{900,360},{968,389},{1032,433},{1082,494}};
        return Along(Points,4,T);
    }
    FVector2f WithdrawalPosition(float T)
    {
        // Keep the returning standard beside Zhang Fei, not on top of his name.
        const FVector2f Points[]={{1275,440},{1196,486},{1110,535},{1010,558},{880,573},{780,574}};
        return Along(Points,6,T);
    }
    FRescueRead ReadRescue(float FilmTime)
    {
        FRescueRead R;
        if(!FMath::IsFinite(FilmTime) || FilmTime<RescueStart || FilmTime>=RescueEnd)return R;
        R.bActive=true;R.Time=FilmTime-RescueStart;
        const float T=R.Time;
        R.ReadPath=Ease(T,2.8f,5.2f);
        R.Signal=Ease(T,5.6f,7.3f);
        R.Flank=Ease(T,7.3f,11.9f);
        R.EnemyTurn=Ease(T,11.9f,13.2f);
        R.Withdrawal=Ease(T,13.2f,18.2f);
        R.Portrait=Ease(T,2.8f,3.5f);
        R.bRoadOpen=T>=13.2f;R.bReunited=T>=18.2f;
        if(T<2.8f)
        { R.Heading=TEXT("退路が、断たれた。");R.Speaker=TEXT("伝令");R.Line=TEXT("「劉備様が、峠に取り残されています！」"); }
        else if(T<5.6f)
        { R.Beat=ERescueBeat::Decision;R.Heading=TEXT("正面ではなく、森の向こうへ。");R.Speaker=TEXT("名もなき軍師");R.Line=TEXT("「林道から敵の横へ。関羽殿、合図を待って。」"); }
        else if(T<7.3f)
        { R.Beat=ERescueBeat::Signal;R.Heading=TEXT("一つの合図が、戦場を変える。");R.Speaker=TEXT("名もなき軍師");R.Line=TEXT("「関羽殿、今だ！」"); }
        else if(T<11.9f)
        { R.Beat=ERescueBeat::Flank;R.Heading=TEXT("森から、別働隊が動く。");R.Speaker=TEXT("関羽");R.Line=TEXT("「こちらを向け。相手は、この関羽だ。」"); }
        else if(T<13.2f)
        { R.Beat=ERescueBeat::OpenRoad;R.Heading=TEXT("敵が振り向く。その隙に。");R.Speaker=TEXT("名もなき軍師");R.Line=TEXT("「劉備殿、今です！」"); }
        else if(T<18.2f)
        { R.Beat=ERescueBeat::Withdrawal;R.Heading=TEXT("救うために、戦場を動かす。");R.Speaker=TEXT("劉備");R.Line=TEXT("「皆、続け！　一人も置いていくな！」"); }
        else
        { R.Beat=ERescueBeat::Reunited;R.Heading=TEXT("あなたの一手が、誰かの明日になる。");R.Speaker=TEXT("劉備");R.Line=TEXT("「……君が、道を開いてくれたのだな。」"); }
        return R;
    }
}
