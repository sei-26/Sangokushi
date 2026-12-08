#include "TacticalOpeningRescuePaint.h"
#include "TacticalStyle.h"

namespace gunyuopening
{
    void PaintRescue(const FGeometry& G,FSlateWindowElementList& E,int32 Layer,const FRescueRead& R)
    {
        if(!R.bActive)return;
        const FLinearColor Jade(.32f,.75f,.62f),Red(.88f,.24f,.15f),Gold(1.f,.79f,.39f);
        const float T=R.Time;
        auto Stroke=[&](int Z,TArray<FVector2f> P,FLinearColor C,float W)
        { FSlateDrawElement::MakeLines(E,Layer+Z,G.ToPaintGeometry(),MoveTemp(P),ESlateDrawEffect::None,C,true,W); };
        auto Dot=[&](int Z,FVector2f P,float Radius,FLinearColor C)
        {
            // Soft rings rather than square particles over the painted silk.
            TArray<FVector2f> Ring;
            for(int I=0;I<=24;++I)
            { const float A=I*2*PI/24;Ring.Add(P+FVector2f(FMath::Cos(A),FMath::Sin(A))*Radius); }
            Stroke(Z,MoveTemp(Ring),C,FMath::Max(1.f,Radius*.7f));
        };
        auto Text=[&](FString S,FVector2f P,FLinearColor C,int Size)
        {
            FSlateDrawElement::MakeText(E,Layer+6,G.ToPaintGeometry(FVector2f(380,55),FSlateLayoutTransform(P+FVector2f(2,2))),S,gunyustyle::Font(Size,true),ESlateDrawEffect::None,FLinearColor(0,0,0,.95f));
            FSlateDrawElement::MakeText(E,Layer+7,G.ToPaintGeometry(FVector2f(380,55),FSlateLayoutTransform(P)),S,gunyustyle::Font(Size,true),ESlateDrawEffect::None,C);
        };
        // The only gold trace is the military order, drawn before troops move.
        if(R.ReadPath>0 && T<13.2f)
        {
            TArray<FVector2f> P;
            for(int I=0;I<=48;++I)P.Add(FlankPosition(R.ReadPath*I/48.f));
            const float A=(1-FMath::SmoothStep(11.9f,13.2f,T));
            Stroke(0,P,FLinearColor(.22f,.09f,.02f,.65f*A),8);
            Stroke(1,MoveTemp(P),FLinearColor(1,.76f,.29f,.8f*A),2);
        }
        if(T>=5.6f && T<8.1f)
        {
            const auto P=FlankPosition(R.Signal);
            const float A=1-FMath::SmoothStep(7.3f,8.1f,T);
            Dot(2,P,6,Gold.CopyWithNewOpacity(A));
            Dot(1,P,18,Gold.CopyWithNewOpacity(.18f*A));
        }
        // The rescue road lights up only behind the returning column.
        if(R.bRoadOpen)
        {
            TArray<FVector2f> P;
            for(int I=0;I<=64;++I)P.Add(WithdrawalPosition(R.Withdrawal*I/64.f));
            Stroke(0,P,FLinearColor(.12f,.45f,.31f,.22f),12);
            Stroke(1,MoveTemp(P),Jade.CopyWithNewOpacity(.6f),2.3f);
        }
        auto Army=[&](FVector2f P,FLinearColor Color,float Facing,float Opacity,const TCHAR* Name,bool Retreat)
        {
            if(Opacity<=0)return;
            const FVector2f Forward(FMath::Cos(Facing),FMath::Sin(Facing));
            const FVector2f Side(-Forward.Y,Forward.X);
            // Ink-painted ranks: heads, shoulders and spears, carried as a unit.
            for(int I=0;I<28;++I)
            {
                const float Sway=FMath::Sin(T*5.f+I*1.7f)*.65f;
                const FVector2f Q=P+Side*((I%7-3)*7.f)+Forward*((I/7)*8.f-9.f)+FVector2f(Sway,0);
                const FLinearColor Ink(.045f,.035f,.022f,.8f*Opacity);
                Stroke(3,{Q+FVector2f(-1,-2),Q+FVector2f(-2,4),Q+FVector2f(2,4)},Ink,3);
                Dot(3,Q+FVector2f(0,-4),1.1f,Ink);
                Stroke(3,{Q+FVector2f(3,3),Q+FVector2f(4,-12)},Ink,1);
            }
            // Silk standards flutter independently of formation movement.
            const FVector2f Pole=P+FVector2f(0,-48);
            const float Wave=FMath::Sin(T*3.5f+P.X*.01f)*2.5f;
            Stroke(4,{P+FVector2f(0,5),Pole+FVector2f(0,-17)},FLinearColor(.13f,.08f,.025f,Opacity),2);
            for(int I=0;I<13;++I)
            {
                const float X=I*1.7f;
                const float Y=FMath::Sin(X*.12f+T*3.5f)*1.8f;
                Stroke(4,{Pole+FVector2f(X,Y-12),Pole+FVector2f(X,Y+7+Wave*I/12.f)},Color.CopyWithNewOpacity(Opacity),2);
            }
            // Restrained moving dust keeps the bodies attached to the terrain.
            if(Retreat || (R.Flank>0 && Color==Jade))for(int I=0;I<10;++I)
            {
                const float Age=FMath::Fmod(T*1.4f+I*.17f,1.f);
                Dot(2,P-Forward*(12+Age*38)+Side*((I%5-2)*7.f),2+Age*4,FLinearColor(.72f,.57f,.35f,.13f*(1-Age)*Opacity));
            }
            Text(Name,P+FVector2f(-36,-98),Color.CopyWithNewOpacity(Opacity),20);
        };
        // Enemies turn away from the corridor only after the flank reaches them.
        const float Turn=R.EnemyTurn;
        const FVector2f Enemy=FMath::Lerp(FVector2f(1090,555),FVector2f(1175,594),Turn);
        Army(Enemy,Red,PI+Turn*1.35f,1,TEXT("敵先鋒"),false);
        Army(FMath::Lerp(FVector2f(1170,536),FVector2f(1275,591),Turn),Red,PI+Turn, .85f,TEXT("敵後陣"),false);
        Army(FlankPosition(R.Flank),Jade,1.05f,FMath::Lerp(.25f,1.f,FMath::SmoothStep(5.6f,7.3f,T)),TEXT("関羽"),false);
        Army({670,570},Jade,0,1,TEXT("張飛"),false);
        Army(WithdrawalPosition(R.Withdrawal),Jade,PI,1,TEXT("劉備"),R.Withdrawal>0 && !R.bReunited);
        if(!R.bRoadOpen)
        {
            const float Pulse=.5f+.5f*FMath::Sin(T*3);
            Stroke(1,{{1071,526},{1096,540},{1122,528}},Red.CopyWithNewOpacity(.45f+.3f*Pulse),3);
        }
        if(R.bReunited)
        {
            const float Reveal=FMath::SmoothStep(18.2f,18.8f,T);
            Dot(1,{725,571},75+6*FMath::Sin(T*2),Jade.CopyWithNewOpacity(.13f*Reveal));
        }
    }
}
