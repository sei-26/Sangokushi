#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
using namespace gunyuui;
TSharedRef<SWidget> ATacticalController::CommandFocusWidget()
{
    auto Box=SNew(SVerticalBox).Visibility_Lambda([this]
    { return Field->Presentation().CommandFocus.IsEmpty() || Field->Presentation().Decision.bVisible || ShowOpeningOrder() ? EVisibility::Collapsed:EVisibility::Visible; });
    Box->AddSlot().AutoHeight()[SNew(SBox).Visibility_Lambda([this] { return Field->Presentation().ArrivalMemory.IsEmpty() ? EVisibility::Collapsed:EVisibility::Visible; })
      [Label([this] { return Field->Presentation().ArrivalMemory; },11,Gold)]];
    Box->AddSlot().AutoHeight()[Label([this] { return Field->Presentation().MissionAdvice; },14,Gold)];
    auto Row=SNew(SHorizontalBox);
    for(int I=0;I<3;++I)
    {
        auto Pressed=MakeShared<FTacticalPresentation::FCommandFocus>();
        Row->AddSlot().FillWidth(1).Padding(0,4,I==2 ? 0:3,0)
        [SNew(SButton).ButtonStyle(&CommandStyle()).IsFocusable(false).ContentPadding(FMargin(4,5))
          .Visibility_Lambda([this,I] { return Field->Presentation().CommandFocus.IsValidIndex(I) ? EVisibility::Visible:EVisibility::Collapsed; })
          .IsEnabled_Lambda([this,I] { const auto& F=Field->Presentation().CommandFocus;return F.IsValidIndex(I) && F[I].bCanUse; })
          .ToolTipText_Lambda([this,I] { const auto& F=Field->Presentation().CommandFocus;return FText::FromString(F.IsValidIndex(I) ? F[I].Detail:FString()); })
          .OnPressed_Lambda([this,I,Pressed] { if(Field->Presentation().CommandFocus.IsValidIndex(I)) *Pressed=Field->Presentation().CommandFocus[I]; })
          .OnClicked_Lambda([this,Pressed]
          { if(Field->UseCommandFocus(*Pressed)) { FocusBattleTile(Pressed->Tile);IgnoreMapInputThroughFrame=Frames+1; }return FReply::Handled(); })
          [Label([this,I] { const auto& F=Field->Presentation().CommandFocus;return F.IsValidIndex(I) ? F[I].Title:FString(); },11)]];
    }
    Box->AddSlot().AutoHeight()[Row];return Box;
}
