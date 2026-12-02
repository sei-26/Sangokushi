#include "JourneyNpcTactics.hpp"
#include "StrategistJourney.hpp"
#include <memory>
namespace frontline
{
    namespace
    {
        std::unique_ptr<Campaign> Observed(const StrategistJourney& j,int faction)
        {
            auto view=std::make_unique<Campaign>(j.world);
            for(auto& a:view->armies) if(a.faction!=faction) a.troops=0;
            for(const auto& c:j.intelligence[faction].contacts)
                if(c.current && c.id>=0 && c.id<int(view->armies.size())) view->armies[c.id]=c.observed;
            return view;
        }
        int Opponent(const Campaign& w,int id,int radius)
        {
            int best=-1,nearest=radius+1;
            for(int other=0;other<int(w.armies.size());++other)
                if(TacticChain::Living(w,other) && w.Hostile(w.armies[id].faction,w.armies[other].faction))
                {
                    const int d=w.MapDistance(w.armies[id].tile,w.armies[other].tile);
                    if(d<nearest) {best=other;nearest=d;}
                }
            return best;
        }
        bool Ready(const StrategistJourney& j,const Campaign& w,int id)
        {
            const auto& a=w.armies[id];
            if(a.troops<150 || a.arm==Arm::Transport || a.retreat || a.morale<30 || a.tacticQueued ||
               a.tacticLeft>0 || a.tacticReadyDay>w.day || a.general<0 || a.general>=int(w.generals.size()) ||
               (id<int(j.chain.disordered.size()) && (j.chain.disordered[id] || j.chain.spent[id]))) return false;
            const auto type=w.generals[a.general].tactic;const auto terrain=w.tiles[a.tile].terrain;
            if(type==Tactic::Rally)
            {
                for(const auto& ally:w.armies) if(ally.troops>0 && ally.arm!=Arm::Transport && ally.faction==a.faction &&
                    w.MapDistance(a.tile,ally.tile)<=2 && ally.morale<70) return true;
                return a.morale<=85 && Opponent(w,id,2)>=0;
            }
            if(type==Tactic::Supply)
            { const int c=w.Supply(a.faction)[a.tile];return c>=0 && w.cities[c].food>=300 && (a.food<300 || a.morale<55); }
            if(type==Tactic::Volley) return a.arm==Arm::Bow && Opponent(w,id,3)>=0;
            if(type==Tactic::Fire) return Opponent(w,id,2)>=0;
            if(type==Tactic::MountedCharge && (a.arm!=Arm::Cavalry || terrain!=Terrain::Plain)) return false;
            if(type==Tactic::Ambush && terrain!=Terrain::Forest && terrain!=Terrain::Mountain) return false;
            if(type==Tactic::SiegeStrike)
            { const int c=w.CityAt(a.target);return a.arm==Arm::Siege && c>=0 && w.Hostile(a.faction,w.cities[c].owner) && w.MapDistance(a.tile,a.target)<=1; }
            return Opponent(w,id,1)>=0;
        }
    }
    std::vector<int> PlanJourneyNpcTactics(const StrategistJourney& j)
    {
        std::vector<int> result;if(j.stage!=JourneyStage::Battle) return result;
        for(int faction=0;faction<int(j.intelligence.size());++faction)
        {
            const auto view=Observed(j,faction);
            for(int id=3;id<int(view->armies.size());++id)
                if(view->armies[id].faction==faction && Ready(j,*view,id)) result.push_back(id);
        }
        return result;
    }
    std::vector<NpcTacticAim> QueueJourneyNpcTactics(StrategistJourney& j)
    {
        std::vector<NpcTacticAim> aims;
        for(int id:PlanJourneyNpcTactics(j))
        {
            auto& a=j.world.armies[id];const int previous=a.target;
            const bool fire=j.world.generals[a.general].tactic==Tactic::Fire;
            if(fire)
            {
                const auto seen=Observed(j,a.faction);const int target=Opponent(*seen,id,2);
                if(target<0) continue;
                a.target=seen->armies[target].tile;
            }
            if(j.world.ActivateTactic(id,true))
            {
                j.chain.spent[id]=true;
                if(fire) aims.push_back({id,previous,a.target});
            }
            else a.target=previous;
        }
        return aims;
    }
    void RestoreJourneyNpcTacticAims(StrategistJourney& j,const std::vector<NpcTacticAim>& aims)
    {
        for(const auto& aim:aims) if(aim.army>=0 && aim.army<int(j.world.armies.size()) && j.world.armies[aim.army].target==aim.target)
            j.world.armies[aim.army].target=aim.previous;
    }
}
