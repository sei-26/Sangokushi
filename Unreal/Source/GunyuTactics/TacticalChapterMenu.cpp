#include "TacticalTrial.h"
#include "TacticalState.h"
#include "TacticalWidgets.h"
#include "TacticalOpeningSequence.h"
#include "TacticalSaveStorage.h"
#include "JourneyChapter.hpp"
#include "JourneySave.hpp"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

using namespace gunyuui;
using namespace frontline;

void ATacticalController::BuildChapterMenu(TSharedRef<SCanvas> Canvas)
{
    auto Content=SNew(SVerticalBox);
    bool Available=false,Exists=false;
    gunyusave::Describe(4,Available,Exists);
    Content->AddSlot().AutoHeight()[SNew(SHorizontalBox)
        + SHorizontalBox::Slot().FillWidth(1)[Label([]{return TEXT("章から始める");},30,Gold)]
        + SHorizontalBox::Slot().AutoWidth()[SNew(SBox).Visibility(Available ? EVisibility::Visible:EVisibility::Collapsed)
            [Button([]{return TEXT("章の続きから");},[this]{
                std::vector<std::uint8_t> Bytes;bool Backup=false;
                if(!gunyusave::Read(4,Bytes,Backup) || !Field->ImportSession(Bytes))
                {ChapterNotice=TEXT("章の記録を読み込めませんでした。");return;}
                OpeningSequence->Finish();CloseEpisode();
                if(!Field->Presentation().bBattle) OpenJourneyEntry();
            })]]];
    Content->AddSlot().AutoHeight().Padding(0,6,0,18)
        [Label([]{return TEXT("好きな時代から、赤壁まで。　数字 1〜9 でも選択できます。");},16)];
    for(int Row=0;Row<3;++Row)
    {
        auto Strip=SNew(SHorizontalBox);
        for(int Col=0;Col<3;++Col)
        {
            const int I=Row*3+Col;
            Strip->AddSlot().FillWidth(1).Padding(Col ? 8:0,0,0,0)
                [Button([this,I]{
                    const auto& C=JourneyChapters[I];
                    return FString::Printf(TEXT("%s%d章　%d年\n%s"),ChapterSelection==I+1 ? TEXT("◆ "):TEXT(""),I+1,C.year,*JourneyText(C.name));
                },[this,I]{ ChapterSelection=I+1;ChapterNotice.Empty(); },[]{return true;},false,18)];
        }
        Content->AddSlot().AutoHeight().Padding(0,0,0,9)[SNew(SBox).HeightOverride(80)[Strip]];
    }
    Content->AddSlot().AutoHeight().Padding(0,10,0,2)
        [SNew(SBox).HeightOverride(76)[Label([this]() -> FString {
            if(!ChapterNotice.IsEmpty()) return ChapterNotice;
            if(ChapterSelection==0) return TEXT("章を選ぶと、ここに物語のあらすじが表示されます。");
            return JourneyText(JourneyChapters[ChapterSelection-1].introduction);
        },19,Gold)]];
    Content->AddSlot().AutoHeight()[Label([]{return TEXT("過去の戦績・親密度は引き継ぎません。本編の記録は残ります。");},15)];
    Content->AddSlot().AutoHeight().Padding(0,4,0,12)
        [Label([Exists]{return Exists ? TEXT("開始すると章選択用の自動記録を上書きします。"):TEXT("専用の自動記録を作成します。再開はタイトルまたは F6 から。");},15)];
    Content->AddSlot().AutoHeight()[SNew(SBox).HeightOverride(54)
        [Button([this]() -> FString {
            if(!ChapterSelection) return TEXT("開始する章を選択");
            return FString::Printf(TEXT("第%d章　%sから始める  /  Enter"),ChapterSelection,*JourneyText(JourneyChapters[ChapterSelection-1].name));
        },[this]{ StartSelectedChapter(); },[this]{return ChapterSelection!=0;},false,20)]];
    auto Panel=SNew(STacticalChrome).Padding(26).Opacity(.93f).Accent(Gold)
        .Visibility_Lambda([this]{
            return OpeningSequence.IsValid() && OpeningSequence->IsActive() && OpeningSequence->IsTitle() && !bOpeningReplay ?
                EVisibility::Visible:EVisibility::Collapsed;
        })[Content];
    Canvas->AddSlot().Position(FVector2D(76,102)).Size(FVector2D(732,640))[Panel];
    InputPanels.Add(Panel);
}

void ATacticalController::StartSelectedChapter()
{
    if(!Field || !OpeningSequence.IsValid() || !OpeningSequence->IsActive() || !OpeningSequence->IsTitle() || bOpeningReplay) return;
    auto Session=std::make_unique<JourneySaveData>();
    if(!Session->journey.StartAtChapter(ChapterSelection)) return;
    Session->journey.SelectDifficulty(Field->bStartOnStandardDifficulty ? JourneyDifficulty::Standard:JourneyDifficulty::Story);
    Session->realtimeMode=Field->bRealtimeCommand;
    Session->pauseOnAlert=Field->bPauseOnBattleAlert;
    std::vector<std::uint8_t> Bytes,Previous;
    if(!Field->ExportSession(Previous) || !EncodeJourneySave(*Session,Bytes) || !Field->ImportSession(Bytes))
    { ChapterNotice=TEXT("開始できませんでした。記録は変更していません。");return; }
    if(!gunyusave::Write(4,Bytes))
    {
        Field->ImportSession(Previous);
        ChapterNotice=TEXT("章の記録を保存できません。保存先の空き容量をご確認ください。");
        return;
    }
    OpeningSequence->Finish();
    ChapterSelection=0;ChapterNotice.Empty();
    CloseEpisode();OpenEpisode();
}

bool ATacticalController::ChapterSmokeTest()
{
    if(!Field || !OpeningSequence.IsValid() || !FParse::Param(FCommandLine::Get(),TEXT("GunyuSmoke"))) return false;
    std::vector<std::uint8_t> Original;
    if(!Field->ExportSession(Original) || !gunyusave::Write(3,Original)) return false;
    for(int Number=1;Number<=int(JourneyChapters.size());++Number)
    {
        OpeningSequence->Start();OpeningSequence->ShowTitle();ChapterSelection=Number;
        StartSelectedChapter();
        bool Backup=false;
        std::vector<std::uint8_t> Chapter,Main;
        UE_LOG(LogTemp,Display,TEXT("GUNYU_CHAPTER: %d mission=%d"),Number,Field->Presentation().Mission);
        if(!bEpisodeOpen || OpeningSequence->IsActive() || !Field->Presentation().Journey.bPreparation ||
            Field->Presentation().Mission!=JourneyChapters[Number-1].mission || !Field->CanIssue(ETacticalCommand::Deploy) ||
            !gunyusave::Read(4,Chapter,Backup) || !Field->ImportSession(Chapter)) return false;
        CloseEpisode();Field->Issue(ETacticalCommand::Deploy);
        if(!Field->Presentation().bBattle || !gunyusave::Read(3,Main,Backup) || Main!=Original) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("GUNYU_CHAPTERS: PASS all nine openings, isolated saves, reload and deployment"));
    return true;
}
