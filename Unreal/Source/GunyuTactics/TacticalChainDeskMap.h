#pragma once
#include "TacticalChainDesk.h"
#include "Widgets/SLeafWidget.h"

class SChainDeskMap : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SChainDeskMap) {}
        SLATE_ARGUMENT(TFunction<const FChainDesk*()>,Read)
        SLATE_ARGUMENT(TFunction<void(int)>,Pick)
        SLATE_ARGUMENT(TFunction<const FSlateBrush*(int)>,Face)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args) {Read=Args._Read;Pick=Args._Pick;Face=Args._Face;SetCanTick(false);}
    FVector2D ComputeDesiredSize(float) const override {return FVector2D(870,560);}
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
private:
    TFunction<const FChainDesk*()> Read;
    TFunction<void(int)> Pick;
    TFunction<const FSlateBrush*(int)> Face;
};
