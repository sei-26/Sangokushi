#include "JourneyXuzhouOpportunity.hpp"
#include "StrategistJourney.hpp"
namespace frontline
{
    namespace
    {
        int Distance(int from,int to) { return hexgrid::Distance(from%Width,from/Width,to%Width,to/Width); }
        bool Near(int tile,int bridge) { return std::min(Distance(tile,bridge),Distance(tile,bridge+1))<=2; }
    }
    XuzhouOpportunity ReadXuzhouOpportunity(const StrategistJourney& j)
    {
        XuzhouOpportunity r;
        if(!j.HasXuzhou() || j.stage!=JourneyStage::Battle || j.world.armies.size()!=11) return r;
        r.active=!j.battleReview.grand.openedOn;
        const auto& sight=j.intelligence[0];
        for(int side=0;side<2;++side)
        {
            auto& b=r.bridges[side];b.tile=Campaign::At(8,side==0 ? 5:9);
            b.observed=sight.visible[b.tile] && sight.visible[b.tile+1];
            for(const auto& c:sight.contacts)
                if(c.current && c.id>=0 && c.id<int(r.enemies.size()) && c.observed.troops>0 &&
                    j.world.Hostile(j.world.player,c.observed.faction) && StrategistJourney::OnMap(c.observed.tile))
                {
                    r.enemies[c.id]=c.observed.tile;
                    if(Near(c.observed.tile,b.tile)) ++b.pressure;
                    if(c.observed.tile==b.tile || c.observed.tile==b.tile+1) b.occupied=true;
                }
        }
        if(r.active) for(int side=0;side<2;++side)
        {
            const auto& b=r.bridges[side];const auto& other=r.bridges[1-side];
            if(b.observed && !b.occupied && b.pressure==0 && other.pressure>0) r.preferred=side;
        }
        return r;
    }
    int CompareXuzhouOpportunity(const XuzhouOpportunity& before,const XuzhouOpportunity& after)
    {
        if(!before.active || !after.active) return -1;
        for(int side=0;side<2;++side)
        {
            const auto& old=before.bridges[side];const auto& now=after.bridges[side];
            if(old.tile!=now.tile || !old.observed || !now.observed || old.pressure<=0 || now.pressure!=0 || now.occupied) continue;
            for(int id=0;id<int(before.enemies.size());++id)
                if(before.enemies[id]>=0 && after.enemies[id]>=0 && before.enemies[id]!=after.enemies[id] &&
                    Near(before.enemies[id],old.tile) && !Near(after.enemies[id],now.tile)) return side;
        }
        return -1; // Loss of sight or a kill is not an observed enemy departure.
    }
    std::u32string XuzhouOpportunityAdvice(const XuzhouOpportunity& r)
    {
        if(!r.active) return {};
        if(r.preferred>=0) return std::u32string(r.preferred==0 ? U"北橋":U"南の渡し")+U"は捕捉敵が少ない。先に渡す隊を決めよう";
        if(r.bridges[0].observed && r.bridges[1].observed && r.bridges[0].pressure==0 && r.bridges[1].pressure==0)
            return U"対岸に捕捉敵なし。旗を渡す隊を決めよう";
        if(!r.bridges[0].observed && !r.bridges[1].observed) return U"対岸を探り、渡す隊を決めよう";
        return U"北か南、封鎖を引きつけて渡ろう";
    }
    std::u32string XuzhouBridgeCaption(const XuzhouOpportunity& r,int side)
    {
        if(side<0 || side>1 || r.bridges[side].tile<0) return {};
        const auto& b=r.bridges[side];const std::u32string name=side==0 ? U"北橋":U"南渡し";
        if(b.pressure>0) return name+U"・捕捉敵"+std::u32string(1,char32_t(U'0'+b.pressure));
        return name+(b.observed ? U"・捕捉敵なし":U"・対岸未確認");
    }
}
