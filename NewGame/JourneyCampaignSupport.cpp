#include "JourneyCampaignSupport.hpp"
#include <memory>
namespace frontline
{
    int BianshuiReliefOfficer(const StrategistJourney& j)
    {
        const auto& old=j.history[CoalitionMission];const auto& c=old.review.grand.coalition;
        return old.won && c.active && c.rescuedOn>0 && c.reliefReturned>0 && c.rescuedBy>=0 && c.rescuedBy<3 ? c.rescuedBy:-1;
    }
    bool HasBianshuiSupport(const StrategistJourney& j)
    {
        return j.HasYangrenStrategy() && BianshuiReliefOfficer(j)>=0 && j.world.armies.size()>7 &&
            j.world.generals[j.world.armies[7].general].name==U"汴水の援護隊";
    }
    void PrepareBianshuiSupport(StrategistJourney& j)
    {
        if(!j.HasYangrenStrategy() || BianshuiReliefOfficer(j)<0) return;
        // The rescued veterans guide the existing southern company. No extra
        // troops or army is conjured, and an already saved company is never replaced.
        auto& g=j.world.generals[j.world.armies[7].general];g.name=U"汴水の援護隊";g.tactic=Tactic::Rally;
    }
    int BianshuiSupportTarget(const StrategistJourney& j,const Campaign& seen,bool& occupy)
    {
        occupy=false;
        const int from=seen.armies[7].tile;const auto& main=seen.armies[5];
        if(!TacticChain::Living(seen,5)) return from;
        auto clear=std::make_unique<Campaign>(seen);clear->armies[7].troops=0;
        const int passage=JourneyAdvanceStep(*clear,main.tile,YangrenRally,true,j.goal);
        if(from==j.goal || from==YangrenRally || (passage!=main.tile && from==passage))
        {
            int best=from,score=10000;
            for(int tile:seen.MapNeighbors(from))
            {
                if(tile==j.goal || tile==YangrenRally || tile==passage || !TacticChain::Free(seen,tile) ||
                    seen.tiles[tile].terrain==Terrain::River || seen.tiles[tile].terrain==Terrain::Sea || seen.CityAt(tile)>=0) continue;
                const int value=seen.MapDistance(tile,main.tile)*10+(tile/Width<9 ? 5:0);
                if(value<score) { best=tile;score=value; }
            }
            occupy=best!=from;return best;
        }
        int protect=5;
        if(j.battleReview.grand.yangren.approach==YangrenApproach::Forest && !j.YangrenFirstChargeBroken())
        {
            const int rescuer=BianshuiReliefOfficer(j);
            if(TacticChain::Living(seen,rescuer)) protect=rescuer;
        }
        for(int enemy:{3,8}) if(TacticChain::Living(seen,enemy) && seen.armies[enemy].faction!=0 &&
            seen.MapDistance(from,seen.armies[enemy].tile)<=2 &&
            seen.MapDistance(seen.armies[protect].tile,seen.armies[enemy].tile)<=2) return seen.armies[enemy].tile;
        return seen.MapDistance(from,seen.armies[protect].tile)>2 ? seen.armies[protect].tile:from;
    }
    void UpdateBianshuiSupport(StrategistJourney& j)
    {
        if(j.stage!=JourneyStage::Battle || !HasBianshuiSupport(j) || !TacticChain::Living(j.world,7) ||
            !TacticChain::Living(j.world,5) || j.chain.disordered[7]) return;
        // NPC support uses the same queued rally, morale price and saved ready
        // day as every other company. It does not refund a hero's action.
        int protect=5;
        if(j.battleReview.grand.yangren.approach==YangrenApproach::Forest && !j.YangrenFirstChargeBroken() &&
            TacticChain::Living(j.world,BianshuiReliefOfficer(j))) protect=BianshuiReliefOfficer(j);
        if(j.world.armies[protect].morale<=75 && j.world.MapDistance(j.world.armies[7].tile,j.world.armies[protect].tile)<=2 &&
            j.world.generals[j.world.armies[7].general].tactic==Tactic::Rally)
            j.world.ActivateTactic(7,true);
    }
    void ApplyYangrenCounterResponse(const Campaign& seen,const TacticChain& chain,bool released,std::vector<JourneyEnemyPlan>& plans)
    {
        for(auto& p:plans) if(p.army==8)
        {
            if(p.intent==JourneyEnemyIntent::Recover || chain.disordered[8]) continue;
            if(!released) { p.next=p.from;p.intent=JourneyEnemyIntent::Reserve;p.role=JourneyEnemyRole::Reserve;continue; }
            int target=TacticChain::Living(seen,5) ? 5:-1;
            int distance=target>=0 ? seen.MapDistance(p.from,seen.armies[target].tile):100;
            // Maintain real observed contact. Otherwise exploit an isolated
            // hero near the counterattack, never a private or distant target.
            if(p.targetArmy>=0 && TacticChain::Living(seen,p.targetArmy) && seen.MapDistance(p.from,seen.armies[p.targetArmy].tile)<=1)
                target=p.targetArmy;
            else for(int a=0;a<3;++a) if(TacticChain::Living(seen,a))
            {
                const int d=seen.MapDistance(p.from,seen.armies[a].tile);int support=0;
                for(int ally=0;ally<8;++ally) if(ally!=a && TacticChain::Living(seen,ally) && seen.armies[ally].faction==0 &&
                    seen.MapDistance(seen.armies[ally].tile,seen.armies[a].tile)<=1) ++support;
                if(!support && d<=4 && d<distance) { target=a;distance=d; }
            }
            p.targetArmy=target;p.target=target>=0 ? seen.armies[target].tile:YangrenRally;p.occupyTarget=false;
            const int next=JourneyAdvanceStep(seen,p.from,p.target,false);bool reserved=false;
            for(const auto& other:plans) if(other.army!=8 && other.next!=other.from && other.next==next) reserved=true;
            p.next=reserved ? p.from:next;p.intent=JourneyEnemyIntent::Counterattack;p.role=JourneyEnemyRole::Counterattack;
            auto after=std::make_unique<Campaign>(seen);after->armies[8].tile=p.next;p.danger.clear();
            for(int y=1;y<13;++y) for(int x=1;x<15;++x)
            { const int tile=Campaign::At(x,y);if(tile!=p.next && after->tiles[tile].terrain!=Terrain::Sea && after->CanStrike(8,tile)) p.danger.push_back(tile); }
        }
    }
}
