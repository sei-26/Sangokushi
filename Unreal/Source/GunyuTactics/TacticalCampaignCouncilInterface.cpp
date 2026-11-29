#include "TacticalTrial.h"
#include "TacticalWidgets.h"
#include "Widgets/SBoxPanel.h"
using namespace gunyuui;
TSharedRef<SWidget> ATacticalController::CampaignCouncilWidget()
{
    auto Row=SNew(SHorizontalBox).Visibility_Lambda([this]
    { return CanChooseLuoyangFromNovel() && Field->Presentation().CouncilProposals.Num()==3 ? EVisibility::Visible:EVisibility::Collapsed; });
    for(int I=0;I<3;++I)
    {
        auto Pressed=MakeShared<FTacticalPresentation::FCouncilProposal>();
        auto Read=[this,I] { const auto& P=Field->Presentation().CouncilProposals;return P.IsValidIndex(I) ? P[I]:FTacticalPresentation::FCouncilProposal{}; };
        Row->AddSlot().FillWidth(1).Padding(I==0 ? 0:8,0,0,0)
        [SNew(SButton).ButtonStyle(&CommandStyle()).IsFocusable(false).ContentPadding(FMargin(12,10))
          .IsEnabled_Lambda([Read] { return Read().bAvailable; })
          .OnPressed_Lambda([Read,Pressed] { *Pressed=Read(); })
          .OnClicked_Lambda([this,Pressed]
          { if(CanChooseLuoyangFromNovel() && Field->UseCampaignCouncil(*Pressed)) OpenJourneyEntry();return FReply::Handled(); })
          [SNew(SVerticalBox)
            + SVerticalBox::Slot().AutoHeight()[Label([Read] { return Read().Title; },18,Gold)]
            + SVerticalBox::Slot().AutoHeight().Padding(0,5)[Label([Read] { return Read().Voice; },15)]
            + SVerticalBox::Slot().AutoHeight()[Label([Read] { return Read().Effect; },13,Gold)]]];
    }
    return Row;
}
