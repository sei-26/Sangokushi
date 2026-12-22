#include "JourneyChapter.hpp"
#include "JourneyArchive.hpp"
#include "JourneyEpisode.hpp"
#include "JourneyCampaignOverview.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneySave.hpp"
#include <cassert>
#include <memory>
#include <iostream>

using namespace frontline;

static void VerifyPreviousRelease()
{
    auto old=std::make_unique<JourneySaveData>();
    auto& j=old->journey;
    j.ResetCampaign();j.Meet();j.grandCampaign=true;
    j.coalitionPlan=CoalitionPlan::Advance;j.luoyangPlan=LuoyangPlan::SouthGate;
    j.mission=GuanduMission;
    for(int m=0;m<GuanduMission;++m)
        j.history[m].completed=j.history[m].campaignFlow=j.history[m].won=true;
    assert(j.ChoosePatron(Patron::Yuan));
    old->beforeBattle=j;
    assert(j.Prepare(0,1));
    std::vector<std::uint8_t> bytes;
    unsigned magic=0x53594e47,version=34,checksum=0;
    JourneyArchive archive{false,bytes};archive.version=version;
    archive(magic,version,checksum);archive(*old);
    checksum=2166136261u;
    for(std::size_t i=12;i<bytes.size();++i) {checksum^=bytes[i];checksum*=16777619u;}
    for(int i=0;i<4;++i) bytes[8+i]=std::uint8_t(checksum>>(8*i));
    auto loaded=std::make_unique<JourneySaveData>();
    assert(DecodeJourneySave(bytes,*loaded));
    assert(loaded->journey.chapterStart==0 && loaded->beforeBattle->chapterStart==0);
    assert(loaded->journey.PatronNow()==Patron::Yuan && loaded->journey.goal==j.goal);
    loaded->journey.chapterStart=GuanduMission;
    assert(!ValidJourneySave(*loaded));
}

int main()
{
    VerifyPreviousRelease();
    for(int chapter=1;chapter<=int(JourneyChapters.size());++chapter)
    {
        auto save=std::make_unique<JourneySaveData>();
        auto& j=save->journey;
        assert(j.StartAtChapter(chapter));
        const int start=JourneyChapters[chapter-1].mission;
        assert(j.chapterStart==start && j.mission==start && j.CanPrepare(0));
        assert(!j.StartAtChapter(0) && !j.StartAtChapter(10) && j.mission==start);
        for(auto p:{Patron::Liu,Patron::Cao,Patron::Yuan,Patron::Sun}) assert(j.Affinity(p)==0);
        for(auto& entry:ReadCampaignOverview(j))
            if(entry.mission<start) assert(!entry.completed && entry.outcome.find(U"省略")!=std::u32string::npos);
        auto roundTrip=[&]()
        {
            std::vector<std::uint8_t> bytes;
            auto loaded=std::make_unique<JourneySaveData>();
            assert(EncodeJourneySave(*save,bytes) && DecodeJourneySave(bytes,*loaded));
            assert(loaded->journey.chapterStart==start && loaded->journey.mission==j.mission);
            *save=std::move(*loaded);
        };
        assert(j.SelectDifficulty(JourneyDifficulty::Story));
        for(int step=0;step<48;++step)
        {
            std::cerr<<"chapter="<<chapter<<" mission="<<j.mission<<" stage="<<int(j.stage)<<"\n";
            roundTrip();
            if(j.CanChooseCoalitionPlan()) assert(j.ChooseCoalitionPlan(CoalitionPlan::Advance));
            else if(j.CanChooseLuoyangPlan(LuoyangPlan::SouthGate)) assert(j.ChooseLuoyangPlan(LuoyangPlan::SouthGate));
            else if(j.stage==JourneyStage::Preparation)
            {
                assert(!BuildJourneyEpisode(j).lines.empty());
                if(j.world.cities[0].troops<4500) j.Reinforce();
                save->beforeBattle=j;
                assert(j.Prepare(j.CanPrepare(1) ? 1:0,j.enemyPolicy));
                roundTrip();
                if(j.CanChooseGrandApproach()) j.ChooseGrandApproach(GrandApproach::RelieveLeft);
                if(j.CanChooseYangrenApproach()) j.ChooseYangrenApproach(YangrenApproach::Forest);
                for(int cycle=0;cycle<70 && j.stage==JourneyStage::Battle;++cycle)
                {
                    auto plan=PlanJourneyAutoBattle(j);
                    if(!plan.tactics.empty()) j.Execute(plan.tactics);
                    if(j.stage==JourneyStage::Battle) assert(plan.movement.Resolve(j));
                }
                assert(j.won);
            }
            else if(j.CanContinue()) assert(j.Continue());
            else break;
        }
        assert(j.mission==ChibiMission && j.stage==JourneyStage::Complete && j.won);
        for(int i=0;i<start;++i) assert(!j.history[i].completed);
        j.ResetCampaign();assert(j.chapterStart==0);
    }
    std::cout<<"Chapter starts: PASS\n";
}
