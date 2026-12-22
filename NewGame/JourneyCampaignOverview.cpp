#include "JourneyCampaignOverview.hpp"
#include "JourneyStrategyLegacy.hpp"
namespace frontline
{
    std::vector<JourneyCampaignChapter> ReadCampaignOverview(const StrategistJourney& j)
    {
        if(!j.campaignFlow) return {};
        const int ids[]={0,YellowTurbanMission,CoalitionMission,YangrenMission,LuoyangMission,XuzhouMission,XiapiMission,GuanduMission,RunanMission,BowangMission,ChangbanMission,ChibiMission};
        const char32_t* names[]={U"序章　名もなき軍師",U"黄巾の乱　広宗",U"反董卓連合　汴水",U"陽人　虎とともに",U"洛陽　都へ続く道",U"徐州　かつての友の旗",U"下邳　昨日の敵",U"官渡　烏巣の火",U"汝南　残された旗",U"博望坡　消えた旗",U"長坂　最後の一人",U"赤壁　一点の火"};
        const char32_t* dates[]={U"一八四年・街道",U"一八四年・広宗",U"一九〇年・汴水",U"一九一年・陽人",U"一九一年・洛陽",U"一九四年・徐州",U"一九八年・下邳",U"二〇〇年・官渡",U"二〇一年・汝南",U"二〇二年・博望",U"二〇八年・長坂",U"二〇八年・赤壁"};
        const char32_t* purposes[]={U"三人と策を交わし、最初の帰路を開く",U"北の救援か、中央突破か。大軍の進路を決める",U"連合の中で協力先を選び、帰る旗を支える",U"孫堅と合流し、騎兵の反撃へ備える",U"本隊を通す南門か、逃げる荷駄への先回りか",U"曹操の包囲を開き、田楷の援軍を郯城へ通す",U"曹操と呂布を攻める",U"背後を突くか、烏巣を救うか",U"峠を開くか、残兵を救うか",U"林道で夏侯惇を迎え撃つ",U"当陽橋で追撃を止める",U"黄蓋の火船を送り旗艦を奪う"};
        const int current=j.mission<YellowTurbanMission ? 0:j.mission;std::vector<JourneyCampaignChapter> out;
        for(int i=0;i<12;++i)
        {
            JourneyCampaignChapter p;p.mission=ids[i];p.current=current==ids[i];p.title=names[i];p.date=dates[i];p.purpose=purposes[i];
            const auto& h=j.history[ids[i]];p.completed=h.completed;p.won=h.won;
            if(p.current) p.purpose=j.ObjectiveBrief();
            if(ids[i]<j.chapterStart) p.outcome=U"章選択で省略・戦績なし";
            else if(!h.completed && ids[i]>=XiapiMission && ids[i]<j.mission) p.outcome=U"旧戦記・未収録";
            else if(!h.completed) p.outcome=p.current ? U"いま、この戦いの中にいる":U"これからの旅路";
            else
            {
                const auto& r=h.review;
                if(Invitation(ids[i])!=Patron::Liu) p.memory=std::u32string(PatronName(j.patrons[ids[i]]))+U"陣営で指揮";
                if(i==1 && r.strategyConsequences) p.memory=StrategyLegacyOutcome(r,h.won);
                p.outcome=h.won ? U"勝利の戦果を残した":h.withdrawn ? U"兵を帰し、次の局面へ":U"結果を受け止め、先へ進んだ";
                if(r.resolution==JourneyResolution::Unfought || r.resolution==JourneyResolution::JoinedMainForce) p.outcome=U"主力へ合流し、次の局面へ";
                if(i==1 && p.memory.empty() && h.won && r.grand.relievedOn && r.grand.leftReturned>0) p.memory=U"北で救った兵が、後の戦いにも旗を運ぶ";
                if(i==2 && r.grand.coalition.returnedOn) p.memory=U"曹操の本隊が帰還した";
                if(i==2 && h.won && r.grand.coalition.rescuedOn && r.grand.coalition.reliefReturned>0) p.memory+=U" ／ 救援した兵が同行";
                if(i==3 && r.grand.yangren.repelledOn) p.memory=U"合流後の騎兵の反撃を退けた";
                if(i==5 && r.xuzhou.tracked) p.memory=XuzhouRoleSummary(r.xuzhou);
                else if(i==5 && h.won) p.memory=h.story.costly ? U"援軍は届いた。犠牲も記録した":U"城へ旗を届けた";
                if(i==4 && r.campaign.aim!=JourneyBattleReview::CouncilAim::None)
                {const char32_t* choices[]={U"",U"劉備の護衛案を採用",U"関羽の門前確保案を採用",U"張飛の荷駄追撃案を採用"};p.memory=choices[int(r.campaign.aim)];}
                if(r.momentum.broken) p.memory+=p.memory.empty() ? U"敵の指揮の旗を崩した":U" ／ 敵の指揮の旗を崩した";
            }
            out.push_back(std::move(p));
        }
        return out;
    }
}
