#pragma once
#include "TacticalWidgets.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"

// Keep progressive text on a stable column, and reset only on a new full line.
// Typewriter updates must not fight the reader's own scrolling.
class SReadingPane final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SReadingPane) {}
        SLATE_ATTRIBUTE(FString, Text)
        SLATE_ATTRIBUTE(FString, PageKey)
    SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Text=Args._Text;PageKey=Args._PageKey;SetCanTick(true);
        ChildSlot[SAssignNew(Scroll,SScrollBox).ScrollBarThickness(FVector2D(8,8))
            + SScrollBox::Slot()[SNew(SBox).HAlign(HAlign_Center)
                [gunyuui::DialogueText([this] { return Text.Get(); })]]];
    }
    void Tick(const FGeometry&,double,float) override
    {
        const auto Current=PageKey.Get();
        if(Current!=Previous) { Previous=Current;Scroll->ScrollToStart(); }
    }
private:
    TAttribute<FString> Text,PageKey;
    FString Previous;
    TSharedPtr<SScrollBox> Scroll;
};
