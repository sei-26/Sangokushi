#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
using namespace gunyuui;
TSharedRef<SWidget> ATacticalController::BattlePhasesWidget()
{
    auto Rail=SNew(SHorizontalBox).Visibility_Lambda([this] { return Field->Presentation().BattlePhases.IsEmpty() ? EVisibility::Collapsed:EVisibility::Visible; });
    for(int I=0;I<3;++I)
        Rail->AddSlot().FillWidth(1).Padding(0,0,I==2 ? 0:3,0)
        [SNew(SBorder).Padding(FMargin(3,5)).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
         .BorderBackgroundColor_Lambda([this,I] { return Field->Presentation().BattlePhase==I ? FLinearColor(.16f,.24f,.23f,.98f):FLinearColor(.035f,.05f,.055f,.98f); })
         [Label([this,I]
         {
             const auto& H=Field->Presentation();return H.BattlePhases.IsValidIndex(I) ?
                 FString(H.BattlePhase>I ? TEXT("✓ "):H.BattlePhase==I ? TEXT("▶ "):TEXT("・ "))+H.BattlePhases[I]:FString();
         },11,Gold)]];
    return Rail;
}
