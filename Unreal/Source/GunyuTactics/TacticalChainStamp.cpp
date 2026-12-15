#include "TacticalChainStamp.h"
#include "TacticalStyle.h"
#include "Rendering/DrawElements.h"

int32 SChainStamp::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& E,int32 L,const FWidgetStyle& Style,bool) const
{
    const auto R=Read();if(R.Count<2) return L;
    const float Pop=1-FMath::SmoothStep(.50f,.62f,R.Phase);
    const float Progress=FMath::SmoothStep(.48f,.70f,R.Phase);
    const FVector2f Center(305+Pop*8,87+Pop*3);
    const auto Ink=FLinearColor(.013f,.013f,.023f),Tint=Style.GetColorAndOpacityTint();
    const auto Color=R.Count==4 ? FLinearColor(1,.92f,.58f):R.Count==2 ? FLinearColor(.25f,1.f,.79f):FLinearColor(1,.74f,.21f);
    const auto Wash=R.Count==4 ? FLinearColor(.39f,.032f,.30f):R.Count==2 ? FLinearColor(.016f,.205f,.20f):FLinearColor(.59f,.05f,.015f);
    auto Stroke=[&](FVector2f A,FVector2f B,float W,FLinearColor C,int Z)
    {FSlateDrawElement::MakeLines(E,L+Z,G.ToPaintGeometry(),{Center+A,Center+B},ESlateDrawEffect::None,C*Tint,true,W);};
    for(int K=0;K<14;++K)
    {
        const float A=K*2.39996f;
        const FVector2f D(FMath::Cos(A),FMath::Sin(A));
        const float Radius=43+Progress*(36+K%4*6);
        Stroke(D*Radius,D*(Radius+19*(1-Progress)),2.f,FLinearColor(Color.R,Color.G,Color.B,1-Progress),1);
    }
    for(int K=0;K<9;++K)
    {
        const float Y=-40+K*10;
        const float X=FMath::Sqrt(1.f-FMath::Square(Y/52.f))*62;
        Stroke({-X-6,Y*.83f+9},{X+5,Y*.83f-10},14,Ink,2);
        Stroke({-X+K%3*9.f,Y*.83f+9},{X-4,Y*.83f-10},11,Wash,3);
    }
    Stroke({-64,44},{65,18},3,Color,4);
    Stroke({-37,43},{74,20},1,Color,4);
    auto Print=[&](FString Value,FVector2f Pos,const FSlateFontInfo& Font,FLinearColor C,int Z)
    {
        FSlateDrawElement::MakeText(E,L+Z,G.ToPaintGeometry(FVector2f(130,90),FSlateLayoutTransform(Center+Pos)),Value,Font,ESlateDrawEffect::None,C*Tint);
    };
    const auto Digit=FCoreStyle::GetDefaultFontStyle("Bold",int(49+Pop*7));
    const auto N=FString::FromInt(R.Count);
    Print(N,{-46,-45},Digit,Ink,5);Print(N,{-49,-49},Digit,Color,6);
    Print(TEXT("連鎖"),{4,-22},gunyustyle::Font(19,true),FLinearColor::White,6);
    return L+6;
}
