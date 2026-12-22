#include "JourneySave.hpp"
#include "JourneyArchive.hpp"
#include "JourneyAutoBattle.hpp"
#include "JourneyBattlefield.hpp"
#include "JourneyEpisode.hpp"
#include "JourneyCampaignOverview.hpp"
#include "JourneyPlanExample.hpp"
#include <cassert>
#include <memory>
#include <iostream>
using namespace frontline;

static void Save(JourneySaveData& s)
{
    std::vector<std::uint8_t> b;assert(EncodeJourneySave(s,b) && b[4]==JourneySaveVersion);
    auto copy=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(b,*copy));
    assert(copy->journey.patrons==s.journey.patrons);
    assert(copy->journey.mission==s.journey.mission && copy->journey.history[XuzhouMission].completed==s.journey.history[XuzhouMission].completed);
}
static void Play(StrategistJourney& j)
{
    for(int n=0;n<70 && j.stage==JourneyStage::Battle;++n)
    {auto p=PlanJourneyAutoBattle(j);if(!p.tactics.empty()) j.Execute(p.tactics);if(j.stage==JourneyStage::Battle) assert(p.movement.Resolve(j));}
    if(!j.won)
    {
        std::cerr<<"failed mission="<<j.mission<<" turn="<<j.turn<<" opened="<<j.battleReview.grand.openedOn<<"\n";
        for(int a=0;a<int(j.world.armies.size());++a) std::cerr<<a<<" tile="<<j.world.armies[a].tile<<" troops="<<j.world.armies[a].troops<<" morale="<<j.world.armies[a].morale<<"\n";
        auto inspect=std::make_unique<StrategistJourney>(j);inspect->stage=JourneyStage::Battle;
        for(const auto& p:inspect->PlanGrandAllies()) std::cerr<<"ally "<<p.army<<" from="<<p.from<<" next="<<p.next<<" target="<<p.target<<"\n";
    }
    assert(j.won);
}
static void Deploy(JourneySaveData& s,int choice=1)
{s.beforeBattle=s.journey;assert(s.journey.Prepare(s.journey.CanPrepare(choice) ? choice:0,0));Save(s);}

int main()
{
    for(auto difficulty:{JourneyDifficulty::Standard,JourneyDifficulty::Story})
    for(auto route:{LuoyangPlan::SouthGate,LuoyangPlan::WesternDepot})
    {
        auto s=std::make_unique<JourneySaveData>();auto& j=s->journey;
        j.ResetCampaign();j.grandCampaign=j.grandStrategyCampaign=j.shortPrelude=j.yangrenStrategyCampaign=j.coalitionBattleCampaign=true;
        j.Meet();j.SelectDifficulty(difficulty);Deploy(*s);Play(j);
        assert(j.Continue() && j.mission==YellowTurbanMission);Deploy(*s);assert(j.ChooseGrandApproach(GrandApproach::CentralAssault));Play(j);
        assert(j.Continue() && j.ChooseCoalitionPlan(CoalitionPlan::Protect));Deploy(*s);Play(j);
        assert(j.Continue() && j.Continue());Deploy(*s);assert(j.ChooseYangrenApproach(YangrenApproach::Forest));Play(j);
        assert(j.Continue() && j.ChooseLuoyangPlan(route));Deploy(*s);Play(j);
        assert(j.Continue() && j.CanBeginXuzhou());Save(*s);

        // A real v29 archive, with its original field order and checksum.
        std::vector<std::uint8_t> old;JourneyArchive writer{false,old};writer.version=29;
        unsigned magic=0x53594e47,version=29,checksum=0;writer(magic,version,checksum);writer(*s);
        unsigned hash=2166136261u;for(std::size_t n=12;n<old.size();++n){hash^=old[n];hash*=16777619u;}
        for(int n=0;n<4;++n)old[8+n]=std::uint8_t(hash>>(n*8));
        auto restored=std::make_unique<JourneySaveData>();assert(DecodeJourneySave(old,*restored));
        assert(!restored->journey.history[XuzhouMission].completed && restored->journey.CanBeginXuzhou());
        auto shortage=std::make_unique<StrategistJourney>(j);shortage->world.cities[0].food=shortage->world.cities[0].troops=0;
        assert(shortage->Continue() && shortage->CanPrepare(0));
        const auto food=j.world.cities[0].food;const auto day=j.world.day;
        assert(j.Continue() && j.HasXuzhou() && j.stage==JourneyStage::Preparation);
        assert(!j.BeginXuzhou() && j.world.day==day+365*3 && j.world.cities[0].food==food);
        s->beforeBattle.reset();Save(*s);
        const auto episode=BuildJourneyEpisode(j);assert(episode.title.find(U"第三章")!=std::u32string::npos && episode.lines.size()>=8);
        assert(j.Battlefield()==JourneyMap::XuzhouRelief && !j.HasDepotInterception() && PlanExample(j).name.find(U"林橋")!=std::u32string::npos);
        assert(std::u32string(j.MissionName()).find(U"徐州")!=std::u32string::npos && j.ObjectiveBrief().find(U"郯城")!=std::u32string::npos);
        std::vector<std::uint8_t> before,after;
        assert(EncodeJourneySave(*s,before));BuildJourneyEpisode(j);ReadCampaignOverview(j);assert(EncodeJourneySave(*s,after) && before==after);
        Deploy(*s);assert(j.HasGrandBattle() && j.world.armies.size()==11 && j.world.generals[10].name==U"曹操");
        assert(j.world.tiles[Campaign::At(8,5)].terrain==Terrain::Bridge && j.world.tiles[Campaign::At(8,9)].terrain==Terrain::Bridge);

        // Opening the pass alone never wins; the living main column must arrive.
        auto gate=std::make_unique<JourneySaveData>(*s);auto& g=gate->journey;
        for(auto& a:g.world.armies) if(a.faction!=0) a.troops=0;
        g.world.armies[0].tile=g.world.armies[0].target=XuzhouPass;g.RefreshIntelligence();g.EndTurn();
        assert(g.battleReview.grand.openedOn && !g.won && !g.battleReview.grand.ralliedOn);Save(*gate);
        auto lost=std::make_unique<JourneySaveData>(*s);lost->journey.world.armies[5].troops=0;lost->journey.EndTurn();
        assert(!lost->journey.won && lost->journey.stage==JourneyStage::Debrief);Save(*lost);
        Play(j);Save(*s);assert(j.battleReview.grand.ralliedOn && j.world.armies[5].tile==XuzhouArrival);
        assert(j.world.armies[10].troops>0); // No need to destroy Cao Cao's HQ.
        assert(ReadCampaignOverview(j).size()==12 && ReadCampaignOverview(j)[5].won);
        const auto afterStory=BuildJourneyEpisode(j);assert(afterStory.lines.size()>=7);
        assert(j.Continue() && j.stage==JourneyStage::Complete && j.CanMarchSouth() && j.CanContinue());Save(*s);
        {
            // Version 32 ended at Xuzhou.
            std::vector<std::uint8_t> old;
            unsigned magic=0x53594e47,version=32,checksum=0;
            JourneyArchive writer{false,old};writer.version=version;writer(magic,version,checksum);writer(*s);
            checksum=2166136261u;
            for(std::size_t i=12;i<old.size();++i) { checksum^=old[i];checksum*=16777619u; }
            for(int i=0;i<4;++i) old[8+i]=std::uint8_t(checksum>>(i*8));
            // Cover mixed loyalties as well as always taking or declining outside invitations.
            for(int path=0;path<16;++path)
            {
                auto restored=std::make_unique<JourneySaveData>();
                assert(DecodeJourneySave(old,*restored));
                auto& r=restored->journey;
                for(int m=XiapiMission;m<=ChibiMission;++m)
                {
                    assert(r.Continue() && r.mission==m && r.CanPrepare(0) && r.CanPrepare(1));
                    if(Invitation(m)!=Patron::Liu)
                    {
                        const auto before=r.Affinity(Invitation(m));
                        assert(r.ChoosePatron(Invitation(m)) && r.goal==r.Definition().goal);
                        assert(r.ChoosePatron(Patron::Liu) && r.Affinity(Invitation(m))==before);
                        const int bit=m==ChibiMission ? 3:m-XiapiMission;
                        if(path&(1<<bit)) assert(r.ChoosePatron(Invitation(m)));
                        if(m==RunanMission) assert((r.Affinity(Patron::Yuan)>=2)==bool(path&2));
                        Save(*restored);
                    }
                    if(m==BowangMission && path==0)
                    {
                        auto legacy=std::make_unique<JourneySaveData>(*restored);
                        legacy->beforeBattle.reset();legacy->journey.mission=8;
                        std::vector<std::uint8_t> bytes;
                        JourneyArchive out{false,bytes};out.version=33;
                        unsigned ver=33,hash=0;
                        out(magic,ver,hash);out(*legacy);
                        hash=2166136261u;
                        for(std::size_t k=12;k<bytes.size();++k) {hash^=bytes[k];hash*=16777619u;}
                        for(int k=0;k<4;++k) bytes[8+k]=std::uint8_t(hash>>(k*8));
                        assert(DecodeJourneySave(bytes,*legacy) && legacy->journey.mission==BowangMission);
                        assert(!legacy->journey.history[GuanduMission].completed);
                        Save(*legacy);
                    }
                    assert(BuildJourneyEpisode(r).lines.size()>=4);
                    Deploy(*restored,route==LuoyangPlan::SouthGate ? 0:1);
                    assert(!r.ChoosePatron(Patron::Liu));
                    if(m==RunanMission && (path&6)==6)
                        assert(r.world.generals[7].name==U"烏巣の帰還兵" && r.world.armies[7].troops==3200);
                    for(auto& a:r.world.armies) assert(r.world.tiles[a.tile].terrain!=Terrain::River);
                    Play(r);Save(*restored);
                    if(m==ChangbanMission) assert(r.turn>=r.battleReview.grand.openedOn+1);
                    if(m==ChibiMission) assert(r.goal==r.Definition().secondGoal && r.battleReview.grand.openedOn);
                    assert(r.Continue());Save(*restored);
                }
                assert(!r.CanContinue());
                auto ending=BuildJourneyEpisode(r);
                if(path&8)
                {
                    assert(ending.title.find(U"江東の席")!=std::u32string::npos);
                    if((path&6)==6) assert(ending.lines[2].text.find(U"烏巣")!=std::u32string::npos);
                }
                else if(path!=7) assert(ending.title.find(U"四つ目の椀")!=std::u32string::npos);
                else assert(ending.title.find(U"四つ目の椀")==std::u32string::npos);
            }
        }
        std::cout<<"Xu relief difficulty="<<int(difficulty)<<" previous route="<<int(route)<<" commands="<<j.turn-1<<" main="<<j.world.armies[5].troops<<"\n";
    }
}
