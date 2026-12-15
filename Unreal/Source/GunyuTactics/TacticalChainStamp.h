#pragma once
#include "Widgets/SLeafWidget.h"

struct FChainStampRead {int Count=0;float Phase=0;};
class SChainStamp : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SChainStamp) {} SLATE_ARGUMENT(TFunction<FChainStampRead()>,Read) SLATE_END_ARGS()
    void Construct(const FArguments& Args) {Read=Args._Read;SetCanTick(false);}
    FVector2D ComputeDesiredSize(float) const override {return FVector2D::ZeroVector;}
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
private:
    TFunction<FChainStampRead()> Read;
};
