#include "JourneyTacticRead.hpp"
#include "StrategistJourney.hpp"
namespace frontline
{
    namespace
    {
        std::u32string Number(int n) {const auto s=std::to_string(n);return {s.begin(),s.end()};}
        int Radius(const Campaign& w,Tactic t,int from) {return t==Tactic::Fire ? 2:t==Tactic::Volley ? 3+(w.tiles[from].terrain==Terrain::Mountain ? 1:0):1;}
        bool Ground(const Campaign& w,const Army& a,Tactic t,int tile)
        {
            if(!StrategistJourney::OnMap(tile))return false;
            if(t==Tactic::Volley && a.arm!=Arm::Bow)return false;
            if(t==Tactic::MountedCharge && (a.arm!=Arm::Cavalry || w.tiles[tile].terrain!=Terrain::Plain))return false;
            if(t==Tactic::SiegeStrike && a.arm!=Arm::Siege)return false;
            return t!=Tactic::Ambush || w.tiles[tile].terrain==Terrain::Forest || w.tiles[tile].terrain==Terrain::Mountain;
        }
        std::vector<int> Targets(const Campaign& w,const Army& caster,Tactic t,int tile)
        {
            std::vector<int> result;
            for(int id=0;id<int(w.armies.size());++id)
            {
                const auto& a=w.armies[id];
                if(a.troops<=0 || w.Hostile(w.player,a.faction) || !w.Hostile(caster.faction,a.faction))continue;
                if(w.MapDistance(tile,a.tile)<=Radius(w,t,tile) && (t!=Tactic::Volley || w.ClearShot(tile,a.tile)))result.push_back(id);
            }
            return result;
        }
        std::u32string Names(const Campaign& w,const std::vector<int>& ids)
        {
            std::u32string text;
            for(int n=0;n<int(ids.size()) && n<3;++n)
            {if(n)text+=U"・";text+=w.generals[w.armies[ids[n]].general].name;}
            if(ids.size()>3)text+=U"ほか";
            return text;
        }
        const char32_t* Counter(Tactic t,bool active)
        {
            if(active)
            {
                if(t==Tactic::Fortify)return U"鉄壁は通常交戦の守りを強める。発動済みの効果は混乱では解除されない。戦法で攻めるか、効果の切れ目を狙おう。";
                if(t==Tactic::MountedCharge)return U"騎兵突撃の強化が続いている。平地を避けて受け、接近させる相手を選ぼう。発動済みの効果は混乱では解除されない。";
                return U"発動済みの強化が続いている。混乱で新しい発動は止められるが、今の継続効果は残る。距離と地形を選んで受けよう。";
            }
            if(t==Tactic::Fire)return U"火計は2マス。離れるか、発動前に混乱させる・兵150未満や士気30未満へ崩す手がある。";
            if(t==Tactic::Volley)return U"斉射で弓の通常交戦が平地3マス・山地4マスへ伸びる。射線を切るか、発動前に混乱させよう。";
            if(t==Tactic::MountedCharge)return U"平地での接近に注意。森へ引くか、発動前に混乱させて突撃を止めよう。";
            if(t==Tactic::Ambush)return U"森・山で伏兵の強化が働く。平地へ誘い出すか、発動前に混乱させよう。";
            if(t==Tactic::Rally)return U"鼓舞は周囲2マスの味方を立て直す。使う前に混乱させるか、回復される相手を先に崩そう。";
            if(t==Tactic::Supply)return U"兵站整備は補給接続と糧が必要。補給の状況は未確認。混乱で新規発動を止められる。";
            if(t==Tactic::Fortify)return U"発動前の混乱なら鉄壁を止められる。発動後は通常交戦の守りが強まるため、先に崩すか戦法を使おう。";
            return U"発動前の混乱・兵力や士気の低下で条件を崩すか、接近する相手を選ぼう。";
        }
    }
    NpcTacticRead ReadNpcTacticThreat(const StrategistJourney& j,const JourneyEnemyPlan& plan)
    {
        NpcTacticRead r;const auto* c=j.intelligence[0].Find(plan.army);const auto& w=j.world;
        if(j.stage!=JourneyStage::Battle || !c || !c->current || c->observed.troops<=0 || c->observed.arm==Arm::Transport ||
           !w.Hostile(w.player,c->observed.faction) || c->observed.general<0 || c->observed.general>=int(w.generals.size()))return r;
        const auto& a=c->observed;const auto t=w.generals[a.general].tactic;const auto name=TacticName(t);
        r.detail=U"現在の捕捉情報から読む射程・条件の見込み。発動予約と再使用待ちは未確認。次の更新で配置や士気が変わると結果も変わる。";
        r.counter=Counter(t,a.tacticLeft>0);
        if(a.tacticLeft>0)
        {r.state=NpcTacticReadState::Active;r.summary=name+U" 発動中（残り"+Number(a.tacticLeft)+U"更新）";return r;}
        // Only an observed, dated receipt from this battle supports a cooldown
        // estimate. Never consult the actual enemy's tacticReadyDay.
        const int start=w.day-j.turn+1;int last=-1;TacticEvent identity;identity.general=a.general;identity.tactic=t;
        const auto receipt=NpcTacticReport(w,identity);
        for(const auto& entry:j.reports)if(entry.day>=start && entry.day<=w.day && entry.text==receipt)last=std::max(last,entry.day);
        if(last>=0 && w.day-last<30)
        {
            r.state=NpcTacticReadState::Cooling;r.summary=name+U"：目撃から再使用まで約"+Number(30-w.day+last)+U"更新";
            r.counter=U"この戦いで目撃した発動から、再使用待ちと見込める。今はほかの敵や目的地へ手を回すか考えよう。";
            r.detail=U"目撃した発動時刻と標準の30更新からの目安。敵の発動予約や未確認の戦法使用は読まない。";return r;
        }
        if(plan.intent==JourneyEnemyIntent::Recover)
        {r.state=NpcTacticReadState::Disrupted;r.summary=name+U"：混乱で新規発動を抑制中";r.counter=U"今の更新では新規発動を抑えている。混乱が解ける前に距離を取るか、次の一手をつなごう。";return r;}
        if(a.troops<150 || a.morale<30 || a.retreat)
        {r.state=NpcTacticReadState::Conditions;r.summary=name+U"：捕捉時点では新規発動の条件外";return r;}
        if(t==Tactic::Rally || t==Tactic::Supply)
        {r.state=NpcTacticReadState::Support;r.summary=name+(t==Tactic::Rally ? U"：敵の士気回復に注意":U"：敵の補給を立て直す戦法");return r;}
        const int next=StrategistJourney::OnMap(plan.next) ? plan.next:a.tile;
        const bool now=Ground(w,a,t,a.tile),later=Ground(w,a,t,next);
        if(!now && !later)
        {r.state=NpcTacticReadState::Conditions;r.summary=name+U"：現位置・推定移動先では兵科や地形が条件外";return r;}
        if(t==Tactic::SiegeStrike)
        {
            bool near=false;for(const auto& city:w.cities)if(city.owner==w.player && w.MapDistance(a.tile,city.tile)<=1)near=true;
            r.state=near && now ? NpcTacticReadState::InRange:NpcTacticReadState::OutOfRange;
            r.summary=name+(near && now ? U"：城への接近に注意":U"：城へ接近すると脅威");return r;
        }
        if(now)r.targets=Targets(w,a,t,a.tile);
        auto future=later && next!=a.tile ? Targets(w,a,t,next):std::vector<int>{};
        if(!r.targets.empty())
        {r.state=NpcTacticReadState::InRange;r.summary=name+U"の届く位置："+Names(w,r.targets);}
        else if(!future.empty())
        {r.state=NpcTacticReadState::Approaching;r.targets=std::move(future);r.summary=U"推定の接近後、"+name+U"が届く見込み："+Names(w,r.targets);}
        else {r.state=NpcTacticReadState::OutOfRange;r.summary=name+U"：今の配置では味方は射程外";}
        for(int y=1;y<j.Rows-1;++y)for(int x=1;x<j.Columns-1;++x)
        {
            const int tile=Campaign::At(x,y);if(w.tiles[tile].terrain==Terrain::Sea)continue;
            auto Covers=[&](int from) {return w.MapDistance(from,tile)<=Radius(w,t,from) && (t!=Tactic::Volley || w.ClearShot(from,tile));};
            if((now && Covers(a.tile)) || (later && Covers(next)))r.area.push_back(tile);
        }
        return r;
    }
    std::u32string NpcTacticReport(const Campaign& w,const TacticEvent& e)
    {
        if(e.general<0 || e.general>=int(w.generals.size()))return {};
        return w.generals[e.general].name+U"が戦法「"+TacticName(e.tactic)+U"」を発動。士気15を消費。効果と再使用待ちを確認しよう。";
    }
    std::u32string ReadNpcTacticNotice(const StrategistJourney& j)
    {
        std::u32string result;int shown=0;
        for(const auto& event:j.world.tacticEvents)
        {
            const auto receipt=NpcTacticReport(j.world,event);if(receipt.empty())continue;
            const bool seen=std::any_of(j.reports.begin(),j.reports.end(),[&](const auto& r) {return r.day==j.world.day && r.text==receipt;});
            if(!seen)continue;
            if(shown++>=3)continue;
            if(!result.empty())result+=U" ／ ";
            result+=j.world.generals[event.general].name+U"「"+TacticName(event.tactic)+U"」";
        }
        if(shown>3)result+=U" ほか"+Number(shown-3)+U"隊";
        return result.empty() ? result:U"戦法発動："+result;
    }
}
