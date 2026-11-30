#include "JourneyMissionImpact.hpp"
#include "JourneyChoiceTradeoff.hpp"
#include "JourneyLuoyangGate.hpp"
#include "JourneyXuzhouRead.hpp"
namespace frontline
{
    JourneyMissionImpact ReadJourneyMissionImpact(const StrategistJourney& j,const std::vector<ChainOrder>& orders)
    {
        if(j.stage!=JourneyStage::Battle || orders.empty()) return {};
        const auto after=ForecastJourneyChoice(j,orders);if(!after) return {};
        auto Breaks=[&](int a)
        {
            const auto* c=j.intelligence[0].Find(a);
            return c && c->current && c->observed.troops>0 && c->observed.morale>25 &&
                (after->world.armies[a].troops<=0 || after->world.armies[a].morale<=25);
        };
        auto Weakens=[&](int a)
        {
            const auto* c=j.intelligence[0].Find(a);
            if(!c || !c->current || c->observed.troops<=0) return false;
            return after->world.armies[a].troops<c->observed.troops || after->world.armies[a].morale<c->observed.morale ||
                (after->chain.disordered[a] && !j.chain.disordered[a]);
        };
        if(j.HasXuzhou())
        {
            const auto r=ReadXuzhouRelief(j);
            if(r.enemy>=0 && Weakens(r.enemy))
                return {r.reason==XuzhouStop::FlagThreat ? U"辻を脅かす敵を崩す一手":U"援軍の前路を開く一手",U"戦法の後も、辻に一隊を残し、田楷の進路を空ける。止まる理由が解消すれば、通常の更新で援軍が進む。"};
            if(Weakens(3)) return {U"徐州への包囲を弱める",U"包囲の辻へ一隊を入れ、安全を確保する。田楷の援軍が東の郯城入口へ届くまで旗を保ち、道を空けよう。曹操本陣の撃破は不要。"};
        }
        if(j.HasGrandStrategy())
        {
            if(TacticChain::Living(j.world,6) && !j.battleReview.grand.relievedOn && Breaks(8))
                return {U"北の救援路を開く見込み",U"北陣を崩した後も、主力が左翼の隣か北の林道へ届く必要がある。左翼の帰還まで支えよう。"};
            if(!j.battleReview.grand.openedOn && Weakens(3))
                return {U"前陣の守りを削る一手",U"この戦法だけでは前陣を確保しない。旗を立てる隊と、続く皇甫嵩本隊の道を残そう。"};
            if(j.battleReview.grand.ralliedOn && Weakens(GrandCommander))
                return {U"本隊と本陣攻略を進める",U"前陣の旗を保ったまま本陣を崩す。全員を追撃へ回す必要はない。"};
        }
        if(j.HasCoalitionBattle())
        {
            if(j.coalitionPlan==CoalitionPlan::Protect && TacticChain::Living(j.world,6) && !j.battleReview.grand.coalition.rescuedOn && Weakens(9))
                return {U"援軍の包囲を弱める",U"包囲隊を崩すだけでなく、援軍のそばへ主力を届ける。救出後は曹操と援軍の二隊を西岸へ帰そう。"};
            if(j.coalitionPlan==CoalitionPlan::Protect && j.battleReview.grand.coalition.rescuedOn)
            {
                for(const auto& c:j.intelligence[0].contacts) if(c.current && Weakens(c.id) &&
                    (j.world.MapDistance(c.observed.tile,j.world.armies[5].tile)<=2 || j.world.MapDistance(c.observed.tile,j.world.armies[6].tile)<=2))
                    return {U"帰る二隊の追手を抑える",U"帰還する隊と橋の出口を空けよう。敵の全滅より、二隊が同じ岸へ戻ることが役目。"};
            }
            if(j.coalitionPlan==CoalitionPlan::Advance && Weakens(j.battleReview.grand.openedOn ? GrandCommander:3))
                return {U"曹操との共同攻勢を支える",U"橋と前陣を開き、曹操の旗と合わせる。合流前に本陣へ全員を走らせない。"};
        }
        if(j.HasYangrenStrategy())
        {
            if(j.battleReview.grand.yangren.counterOn && Weakens(8))
                return {U"反撃騎兵の勢いを削ぐ",U"孫堅の旗を守り、騎兵の反撃を受け止める。森・味方との距離・残した隊の戦法を組み合わせよう。"};
            if(!j.YangrenFirstChargeBroken() && after->YangrenFirstChargeBroken())
                return {U"森で先鋒を崩す見込み",U"先鋒を崩した後は孫堅の合流へ。全員で追わず、森から本隊を支える隊も残そう。"};
        }
        if(HasLuoyangColumn(j))
            for(const auto& c:j.intelligence[0].contacts)
                if(c.current && Weakens(c.id) && j.world.MapDistance(c.observed.tile,j.goal)<=2)
                    return {U"本隊が通る門前を支える",U"敵を崩した後も門前の旗を保つ。本隊が止まった時は、混乱・接敵・道の不確かさを確認しよう。"};
        if(j.mission==0 && !j.HasConvoy() && Weakens(3))
            return {U"追手を抑え、出口へつなぐ",U"追手への戦法と出口の確保を分担しよう。倒した敵の数より、三人の旗を帰すことが役目。"};
        return {};
    }
}
