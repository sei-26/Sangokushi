#include "JourneyCommitment.hpp"
#include "StrategistJourney.hpp"
#include "JourneyLuoyangGate.hpp"
namespace frontline
{
    JourneyCommitment ReadJourneyCommitment(const StrategistJourney& j,int a,int focus)
    {
        JourneyCommitment r;
        if(a<0 || a>=3 || j.stage!=JourneyStage::Battle || a>=int(j.world.armies.size())) return r;
        const auto& u=j.world.armies[a];const auto& c=j.chain;const auto& duty=j.assignments[a];
        r.living=TacticChain::Living(j.world,a);r.role=U"戦闘不能";
        r.snapshot={u.tile,u.troops,u.morale,int(u.stance),int(duty.duty),duty.tile,c.spent[a],c.moved[a],
            c.concealed[a],c.disordered[a],c.signatureUsed[a],j.guarding[a],j.goal,j.Definition().secondGoal};
        if(!r.living) {r.departure=U"この隊は指揮できない";return r;}
        const bool hold=j.Definition().kind==JourneyObjective::HoldPositions;
        const bool flag=(hold && (u.tile==j.goal || u.tile==j.Definition().secondGoal)) ||
            (u.tile==j.goal && (j.Definition().kind==JourneyObjective::CaptureCamp || j.HasGrandBattle()));
        const bool assigned=duty.duty==JourneyDuty::Hold && duty.tile==u.tile;
        r.protectPosition=flag || assigned || c.concealed[a];
        if(flag)
        {
            r.priority=2000;r.role=hold ? (u.tile==j.goal ? U"北旗の守り":U"南旗の守り"):U"旗を維持";
            r.departure=U"離れると、この地点を支える主力がいなくなる。残す隊を先に決めよう";
            if(!CanOccupyObjective(u))
            {r.role=U"旗の立直し";r.departure=U"確保には兵150・士気25以上が必要。立て直すか、代わりの隊を決めよう";}
        }
        else if(c.concealed[a])
        {r.priority=1000;r.role=U"伏兵待機";r.departure=U"動くと潜伏が解ける。仕込んだ伏兵を残すか選ぼう";}
        else if(assigned || j.guarding[a])
        {r.priority=250;r.role=U"持ち場守備";r.departure=U"動くと今の守備を離れる。受け持つ隊を決めよう";}
        else if(c.disordered[a])
        {r.priority=30;r.role=U"立て直し";r.departure=U"混乱が残っている。動く前に隊の状態を確かめよう";}
        else {r.role=U"進軍候補";r.departure=U"旗や潜伏の持ち場なし。進める先を自分で決めよう";}
        bool support=CanGuideColumn(j,a);
        if(j.world.armies.size()>5 && !j.HasConvoy() && j.world.armies[5].faction==j.world.player)
        {
            const auto& main=j.world.armies[5];
            r.snapshot.insert(r.snapshot.end(),{main.tile,main.troops,main.morale,int(c.disordered[5])});
            if(!r.protectPosition && !c.spent[a] && !c.signatureUsed[a] && TacticChain::CanUse(j.world,a,ChainTactic::Oath) &&
                TacticChain::Living(j.world,5) && j.world.MapDistance(u.tile,main.tile)<=2 && (main.morale<100 || c.disordered[5]))
            {
                const auto p=j.Preview({{a,-1,ChainTactic::Oath,-1}});
                if(p.completed==1) for(const auto& change:p.events[0].changes) if(change.army==5 &&
                    (change.morale>main.morale || (c.disordered[5] && !change.disordered))) support=true;
            }
        }
        if(support && r.priority<250)
        {r.priority=150;r.role=U"本隊支援";r.departure=U"この位置から本隊を支えられる。動かすなら援護を残そう";}
        for(const auto& seen:j.intelligence[0].contacts)
            if(seen.current && seen.observed.troops>0 && j.world.Hostile(j.world.player,seen.observed.faction) &&
                j.world.MapDistance(u.tile,seen.observed.tile)<=1)
            {
                r.snapshot.insert(r.snapshot.end(),{seen.id,seen.observed.tile,seen.observed.troops,seen.observed.morale});
                if(r.priority==0) {r.priority=50;r.role=U"目前の敵";r.departure=U"離れる前に、目の前の敵をどう止めるか決めよう";}
            }
        r.readiness=c.moved[a] ? U"移動済":U"移動可";
        r.readiness+=c.spent[a] ? U" ／ 戦法済":u.troops<150 || u.morale<15 ? U" ／ 兵・士気不足":U" ／ 戦法の行動あり";
        if(StrategistJourney::OnMap(focus)) r.distance=j.world.MapDistance(u.tile,focus);
        r.detail=r.role+U"\n"+r.departure+U"\n"+r.readiness+U"。戦法の射程・士気消費は選択後に確認。";
        if(r.distance>=0)
        {const auto n=std::to_string(r.distance);r.detail+=U"\n目標へ直線"+std::u32string(n.begin(),n.end())+U"マス。進路と到着の保証ではない。";}
        if(flag && c.concealed[a]) r.detail+=U"\n移動すると潜伏も解ける。";
        if(c.signatureUsed[a]) r.detail+=U"\n固有戦法は使用済み。通常の戦法は別に確認。";
        return r;
    }
}
