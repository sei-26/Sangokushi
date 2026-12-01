#include "StrategistJourney.hpp"
#include "JourneyEpisode.hpp"
#include "JourneyXuzhouRead.hpp"
#include <memory>

namespace frontline
{
    bool StrategistJourney::CanBeginXuzhou() const
    { return campaignFlow && mission==LuoyangMission && stage==JourneyStage::Complete && history[LuoyangMission].completed; }

    bool StrategistJourney::BeginXuzhou()
    {
        if(!CanBeginXuzhou()) return false;
        mission=XuzhouMission;stage=JourneyStage::Preparation;grandCampaign=true;
        turn=1;enemyPolicy=1;assignments={};battleReview={};lastChain={};
        retryRelief.reset();retryDefense.reset();reinforced=won=withdrawn=depotInterception=legacyBattlefield=false;
        reserveFood=0;convoyRoute=JourneyConvoyRoute::Road;goal=XuzhouPass;
        world.day+=365*3; // Story montage, never three years of free income.
        const bool supplied=MusterCampaignSupport();
        Report(std::u32string(U"第三章「徐州救援」。連合はほどけ、劉備は公孫瓚・田楷のもとへ。194年、陶謙の救援要請に応え徐州へ向かう。対する旗は、汴水で共に戦った曹操。")+
            (supplied ? U" 田楷軍から基本の出陣に必要な兵と糧が届いた。":U""));
        return true;
    }

    void StrategistJourney::PrepareXuzhou()
    {
        battleReview.xuzhou.tracked=true;
        auto& g=battleReview.grand;g.active=true;
        world.generals[3].name=U"曹仁・包囲の前陣";
        world.generals[4].name=U"夏侯惇・遮断隊";
        world.generals[3].leadership=82;world.generals[4].leadership=86;
        world.generals[3].trait=Trait::Resolute;world.generals[4].trait=Trait::Valiant;
        world.armies[3].troops=1100*CombatSettings(difficulty).enemyPercent/100;
        world.armies[4].troops=850*CombatSettings(difficulty).enemyPercent/100;
        auto Add=[&](int faction,const char32_t* name,int tile,int troops,int leadership)
        {
            const int id=int(world.generals.size());General officer;
            officer.name=name;officer.faction=officer.home=faction;officer.leadership=leadership;
            world.generals.push_back(officer);Army army;
            army.general=id;army.faction=faction;army.tile=army.target=tile;
            army.troops=troops;army.food=12000;army.morale=90;world.armies.push_back(army);
        };
        Add(0,U"田楷・徐州援軍",Campaign::At(4,7),4200,82);
        world.generals[5].trait=Trait::Inspiring;world.generals[5].tactic=Tactic::Rally;
        Add(0,U"徐州義兵・北翼",Campaign::At(6,4),2600,74);
        Add(0,U"徐州義兵・南翼",Campaign::At(6,10),2600,74);
        Add(1,U"于禁・北の封鎖陣",Campaign::At(10,4),1500,82);
        Add(1,U"李典・南の封鎖陣",Campaign::At(12,11),1500,78);
        Add(1,EpisodeSpeakerName(CaoCao),Campaign::At(13,3),6000,95);
        world.armies[10].stance=battle::Stance::Guard;
        g.alliedStarted=world.armies[5].troops+world.armies[6].troops+world.armies[7].troops;
    }

    std::vector<JourneyEnemyPlan> StrategistJourney::PlanXuzhouAllies() const
    {
        std::vector<JourneyEnemyPlan> plans;
        auto view=std::make_unique<Campaign>(world);
        for(auto& a:view->armies) if(a.faction!=world.player) a.troops=0;
        for(const auto& c:intelligence[0].contacts) if(c.current) view->armies[c.id]=c.observed;
        const auto relief=ReadXuzhouRelief(*this);
        for(int id=5;id<8;++id)
        {
            if(!TacticChain::Living(world,id) || chain.disordered[id]) continue;
            JourneyEnemyPlan p;p.army=id;p.from=p.next=world.armies[id].tile;
            if(id==5 && battleReview.grand.openedOn)
            {
                const auto& r=relief;
                p.target=XuzhouArrival;p.occupyTarget=true;
                if(r.reason==XuzhouStop::Ready && r.route.size()>1) p.next=r.route[1];
                else if(r.reason==XuzhouStop::Contact) {p.targetArmy=r.enemy;p.target=r.focus;p.occupyTarget=false;}
                plans.push_back(p);view->armies[id].tile=p.next;continue;
            }
            p.target=id==5 ? (battleReview.grand.openedOn ? XuzhouArrival:Campaign::At(7,7)):
                id==6 ? Campaign::At(9,5):Campaign::At(9,9);
            p.occupyTarget=true;
            // Wings engage only nearby observed enemies. The main column keeps
            // its mission route instead of abandoning the city for the HQ.
            for(const auto& c:intelligence[0].contacts)
                if(c.current && CanOccupyObjective(c.observed) && c.observed.faction!=world.player &&
                    world.MapDistance(p.from,c.observed.tile)<=1)
                {p.target=c.observed.tile;p.targetArmy=c.id;p.occupyTarget=false;break;}
            p.next=JourneyAdvanceStep(*view,p.from,p.target,p.occupyTarget);
            if(id>=6 && battleReview.grand.openedOn && p.targetArmy<0)
            {
                auto InPassage=[&](int tile) {return std::find(relief.route.begin(),relief.route.end(),tile)!=relief.route.end();};
                if(relief.reason==XuzhouStop::Ally && relief.blocker==id)
                {
                    for(int tile:view->MapNeighbors(p.from))
                    {
                        if(!OnMap(tile) || tile==goal || tile==XuzhouArrival || InPassage(tile) || !TacticChain::Free(*view,tile)) continue;
                        const bool threatened=std::any_of(intelligence[0].contacts.begin(),intelligence[0].contacts.end(),[&](const auto& c)
                            {return c.current && c.observed.faction!=world.player && CanOccupyObjective(c.observed) && world.MapDistance(tile,c.observed.tile)<=1;});
                        if(!threatened) {p.next=tile;break;}
                    }
                }
                else if((relief.reason==XuzhouStop::Ready || relief.reason==XuzhouStop::Ally) && InPassage(p.next)) p.next=p.from;
            }
            plans.push_back(p);view->armies[id].tile=p.next;
        }
        return plans;
    }

    void StrategistJourney::CheckXuzhou()
    {
        auto& g=battleReview.grand;
        if(!TacticChain::Living(world,5))
        {Finish(false,U"田楷の援軍が崩れ、徐州へ届ける旗を失った。敵の本陣を追うより、本隊の進路を支え直そう。");return;}
        const bool secured=PositionSecured(goal);
        if(!g.openedOn && secured)
            for(int a=0;a<3;++a) if(world.armies[a].tile==goal && CanOccupyObjective(world.armies[a]))
            {
                g.openedBy=a;g.openedOn=turn;world.tiles[goal].owner=world.player;++world.revision;
                Report(U"包囲に穴が開いた！ 田楷の援軍が郯城へ進む。辻の旗を保ち、東の入口と道を空けよう。");break;
            }
        if(g.openedOn && secured && world.armies[5].tile==XuzhouArrival)
        {
            g.ralliedOn=turn;
            Finish(true,U"包囲の辻を維持し、田楷の援軍を郯城へ届けた。曹操軍全体を倒したのではない。だが、孤立していた徐州へ、確かに味方の旗が届いた。");
        }
    }
}
