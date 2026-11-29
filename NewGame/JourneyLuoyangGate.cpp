#include "JourneyLuoyangGate.hpp"
#include <memory>
namespace frontline
{
    bool HasLuoyangColumn(const StrategistJourney& j)
    {
        return j.campaignFlow && j.grandCampaign && j.mission==LuoyangMission && j.luoyangPlan==LuoyangPlan::SouthGate &&
            j.world.armies.size()==6 && j.world.generals.size()==6 && j.world.armies[5].general==5 &&
            j.world.generals[5].name==U"孫堅本隊・入城列";
    }
    void PrepareLuoyangColumn(StrategistJourney& j)
    {
        if(!j.campaignFlow || !j.grandCampaign || j.mission!=LuoyangMission || j.luoyangPlan!=LuoyangPlan::SouthGate) return;
        General g;g.name=U"孫堅本隊・入城列";g.leadership=88;g.trait=Trait::Valiant;
        j.world.generals.push_back(g);
        Army a;a.general=5;a.tile=a.target=Campaign::At(8,10);a.food=3000;
        const int returned=j.history[YangrenMission].review.grand.yangren.mainReturned;
        a.troops=returned>0 ? returned:3500;
        j.world.armies.push_back(a);j.world.tiles[j.goal].owner=1;
        j.battleReview.campaign.columnPacing=true;
    }
    LuoyangEntryRead ReadLuoyangEntry(const StrategistJourney& j)
    {
        LuoyangEntryRead r;if(!HasLuoyangColumn(j) || !TacticChain::Living(j.world,5)) return r;
        auto seen=std::make_unique<Campaign>(j.world);
        for(auto& a:seen->armies) if(a.faction!=0) a.troops=0;
        for(const auto& c:j.intelligence[0].contacts) if(c.current) seen->armies[c.id]=c.observed;
        int at=seen->armies[5].tile;r.route.push_back(at);
        for(int step=0;step<24 && at!=LuoyangEntry;++step)
        {
            const int next=JourneyAdvanceStep(*seen,at,LuoyangEntry,true,j.goal);
            if(next==at) break;r.route.push_back(next);seen->armies[5].tile=at=next;
        }
        bool flag=false;for(int a=0;a<3;++a) if(j.world.armies[a].tile==j.goal && CanOccupyObjective(j.world.armies[a])) flag=true;
        r.safe=r.route.back()==LuoyangEntry && flag && !j.intelligence[0].EnemyNear(j.world,j.goal,1) && j.world.tiles[j.goal].owner==0;
        for(int tile:r.route)
        {
            if(!j.intelligence[0].visible[tile] || j.intelligence[0].EnemyNear(j.world,tile,1)) r.safe=false;
            for(int side:seen->MapNeighbors(tile))
                if(StrategistJourney::OnMap(side) && seen->tiles[side].terrain!=Terrain::Mountain && seen->tiles[side].terrain!=Terrain::River &&
                    seen->tiles[side].terrain!=Terrain::Sea && !j.intelligence[0].visible[side]) r.safe=false;
        }
        return r;
    }
    ColumnRead ReadLuoyangColumn(const StrategistJourney& j)
    {
        ColumnRead r;if(!HasLuoyangColumn(j) || !TacticChain::Living(j.world,5)) return r;
        const auto& w=j.world;r.tile=w.armies[5].tile;
        if(r.tile==LuoyangEntry) {r.reason=ColumnStop::Arrived;return r;}
        if(w.tiles[j.goal].owner!=0) {r.reason=ColumnStop::Gate;r.tile=j.goal;return r;}
        if(j.chain.disordered[5]) {r.reason=ColumnStop::Disorder;return r;}
        bool flag=false;for(int a=0;a<3;++a) if(w.armies[a].tile==j.goal && CanOccupyObjective(w.armies[a])) flag=true;
        if(!flag) {r.reason=ColumnStop::Flag;r.tile=j.goal;return r;}
        if(j.intelligence[0].EnemyNear(w,j.goal,1)) {r.reason=ColumnStop::FlagThreat;r.tile=j.goal;return r;}
        if(j.intelligence[0].EnemyNear(w,r.tile,1)) {r.reason=ColumnStop::Contact;return r;}
        const auto entry=ReadLuoyangEntry(j);r.safe=entry.safe;
        if(entry.route.size()>1) {r.reason=ColumnStop::Ready;r.tile=entry.route[1];return r;}
        auto copy=std::make_unique<Campaign>(w);
        for(auto& army:copy->armies) army.troops=0;
        copy->armies[5]=w.armies[5];
        for(const auto& c:j.intelligence[0].contacts) if(c.current && w.Hostile(0,c.observed.faction)) copy->armies[c.id]=c.observed;
        const int next=JourneyAdvanceStep(*copy,w.armies[5].tile,LuoyangEntry,true,j.goal);
        for(int a=0;a<int(w.armies.size());++a) if(a!=5 && w.armies[a].faction==0 && TacticChain::Living(w,a) && w.armies[a].tile==next)
        {r.reason=ColumnStop::Ally;r.tile=next;r.blocker=a;return r;}
        r.reason=ColumnStop::NoPath;return r;
    }
    std::u32string LuoyangColumnReason(const StrategistJourney& j)
    {
        const auto r=ReadLuoyangColumn(j);
        switch(r.reason)
        {
        case ColumnStop::Gate:return U"南門の敵を退け、主力を旗へ";
        case ColumnStop::Flag:return U"門前の旗が空いている。主力一隊を戻そう";
        case ColumnStop::FlagThreat:return U"門前が交戦中。捕捉中の敵を引き離そう";
        case ColumnStop::Disorder:return U"本隊が混乱中。近くの仲間で立て直そう";
        case ColumnStop::Contact:return U"本隊が接敵中。敵を引き離して前路を開こう";
        case ColumnStop::Ally:return j.world.generals[j.world.armies[r.blocker].general].name+U"が前路にいる。道を譲ろう";
        case ColumnStop::NoPath:return U"前路を通れない。入城路の配置を確かめよう";
        case ColumnStop::Arrived:return U"本隊が入城点へ到着";
        case ColumnStop::Ready:return r.safe ? U"入城路の安全を確認。旗を保ち次の指揮へ":U"本隊は進軍可能。前路を確かめながら進もう";
        default:return {};
        }
    }
    bool CanGuideColumn(const StrategistJourney& j,int officer)
    {
        return officer>=0 && officer<3 && j.stage==JourneyStage::Battle && HasLuoyangColumn(j) &&
            j.battleReview.campaign.columnPacing && j.world.tiles[j.goal].owner==0 &&
            j.battleReview.campaign.escortOn!=j.turn && j.battleReview.campaign.columnMovedOn!=j.turn &&
            TacticChain::Living(j.world,officer) && TacticChain::Living(j.world,5) && !j.chain.spent[officer] &&
            !j.chain.disordered[officer] && j.world.armies[officer].troops>=150 && j.world.armies[officer].morale>=20 &&
            j.world.MapDistance(j.world.armies[officer].tile,j.world.armies[5].tile)<=2 &&
            ReadLuoyangColumn(j).reason==ColumnStop::Ready && !ReadLuoyangEntry(j).safe;
    }
    bool GuideColumn(StrategistJourney& j,int officer)
    {
        if(!CanGuideColumn(j,officer)) return false;
        j.world.armies[officer].morale-=8;j.world.armies[officer].stance=battle::Stance::Balanced;
        j.chain.spent[officer]=true;j.chain.concealed[officer]=false;j.guarding[officer]=false;
        auto& c=j.battleReview.campaign;c.escortBy=officer;c.escortOn=j.turn;++j.world.revision;return true;
    }
    void AdvanceLuoyangColumn(StrategistJourney& j)
    {
        if(!HasLuoyangColumn(j) || j.world.tiles[j.goal].owner!=0 || !j.PositionSecured(j.goal) ||
            !TacticChain::Living(j.world,5) || j.chain.disordered[5] || j.intelligence[0].EnemyNear(j.world,j.world.armies[5].tile,1)) return;
        auto seen=std::make_unique<Campaign>(j.world);
        for(auto& a:seen->armies) if(a.faction!=0) a.troops=0;
        for(const auto& c:j.intelligence[0].contacts) if(c.current) seen->armies[c.id]=c.observed;
        auto& main=j.world.armies[5];
        auto& c=j.battleReview.campaign;
        if(c.columnPacing && c.columnMovedOn==j.turn) return;
        if(c.columnPacing) c.columnMovedOn=j.turn;
        const auto entry=ReadLuoyangEntry(j);
        if(c.columnPacing && c.gateOpenedOn>0 && j.turn>c.gateOpenedOn && entry.safe)
        { main.tile=main.target=LuoyangEntry;c.fastEntryOn=j.turn;++j.world.revision;return; }
        const int steps=c.columnPacing && c.escortOn==j.turn ? 2:1;
        for(int step=0;step<steps;++step)
        {
            const int next=JourneyAdvanceStep(*seen,main.tile,LuoyangEntry,true,j.goal);
            if(next==main.tile) break;
            main.tile=main.target=next;seen->armies[5].tile=next;++j.world.revision;
            if(step>0) ++c.guidedSteps;
        }
    }
    int CheckLuoyangColumn(StrategistJourney& j)
    {
        if(!HasLuoyangColumn(j)) return 0;
        if(!TacticChain::Living(j.world,5)) return -1;
        if(!j.PositionSecured(j.goal)) return 0;
        if(j.world.tiles[j.goal].owner!=0)
        { j.world.tiles[j.goal].owner=0;if(j.battleReview.campaign.columnPacing) j.battleReview.campaign.gateOpenedOn=j.turn;++j.world.revision; }
        return j.world.armies[5].tile==LuoyangEntry ? 1:0;
    }
}
