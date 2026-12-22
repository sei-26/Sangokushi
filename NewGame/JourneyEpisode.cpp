#include "JourneyEpisode.hpp"
#include "StrategistJourney.hpp"
#include "JourneyAftermathRole.hpp"
namespace frontline
{
    const char32_t* EpisodeSpeakerName(int speaker)
    {
        const char32_t* names[HistoricalSpeakerEnd]={U"劉備",U"関羽",U"張飛",U"主人公",U"季安",
            U"張角",U"張梁",U"皇甫嵩",U"曹操",U"張邈",U"袁紹",U"孫堅",U"董卓",U"呂布"};
        return speaker>=0 && speaker<HistoricalSpeakerEnd ? names[speaker]:U"語り";
    }
    JourneyEpisode CampaignEpisode(const StrategistJourney&);
    JourneyEpisode SouthEpisode(const StrategistJourney&);
    JourneyEpisode BuildJourneyEpisode(const StrategistJourney& j)
    {
        JourneyEpisode e;
        if(j.stage!=JourneyStage::Preparation && j.stage!=JourneyStage::Debrief && j.stage!=JourneyStage::Complete) return e;
        if(j.SouthernCampaign()) return SouthEpisode(j);
        if(j.campaignFlow) e=CampaignEpisode(j);
        else
        {
            const char32_t* titles[]={U"第一話　泥の道",U"第二話　米と旗",U"第三話　消えない火"};
            e.title=titles[std::clamp(j.mission,0,2)];
            if(j.stage==JourneyStage::Preparation) BuildEpisodeCouncil(j,e);
            else BuildEpisodeAftermath(j,e);
        }
        if(j.stage==JourneyStage::Debrief)
        {
            const auto duty=ReadDutyAftermath(j);
            const auto& momentum=j.battleReview.momentum;
            if(momentum.broken && momentum.actor>=0 && momentum.actor<3)
            {
                const char32_t* voices[3];
                if(!j.won)
                {voices[0]=U"敵の旗は崩せた。でも、それだけで皆の役目を果たせるわけではなかったね。";voices[1]=U"敵の指揮を崩しても、任務は果たせなかった。軍師、次は残る隊の動きまで決めよう。";voices[2]=U"あの旗は崩した。だが、それで勝ったつもりになっちまった。軍師、次は最後まで合わせるぞ。";}
                else if(j.mission==YellowTurbanMission)
                {voices[0]=U"大軍の中で、私たちの小さな旗も役を果たせた。軍師、最初に崩す場所を読んでくれたんだね。";voices[1]=U"敵の指揮を断つ役は果たした。軍師、ただ全員で押すだけの采配ではなかったな。";voices[2]=U"あの旗、俺が崩したぞ！ 大軍の中でも、俺たちの一手は届くんだな、軍師！";}
                else if(j.mission==CoalitionMission)
                {voices[0]=U"連合の大きな旗だけを見ていたら、あの敵の指揮は崩せなかった。軍師、私たちの役目を決めてくれてありがとう。";voices[1]=U"敵の旗を崩した一手は覚えている。軍師、連合の中でも、お前の采配は我らが受けた。";voices[2]=U"連合だろうが何だろうが、あの旗を崩したのは俺たちだ！ 軍師、次も俺の役を頼むぞ！";}
                else if(j.HasXuzhou())
                {voices[0]=U"敵の旗を崩したことが、徐州への道につながったね。次は、残す隊まで皆で決めよう。";voices[1]=U"徐州で敵の指揮を崩した一手は覚えている。倒す数ではなく、通す旗のための戦法だった。";voices[2]=U"徐州の包囲にも、俺たちの一手は届いたな！ 軍師、追うのを止める合図も忘れんなよ。";}
                else
                {voices[0]=U"孫堅殿と並んで、敵の指揮を崩す役も果たせた。軍師、この先も同じ地図を見ていたい。";voices[1]=U"陽人で、敵の旗を崩した。次の軍議でも、誰が何を引き受けるかから話そう。";voices[2]=U"孫堅殿も見てたか？ あの旗、俺が崩したぞ！ 軍師、次の戦いじゃ俺をどこへ出す？";}
                bool found=false;
                for(auto& line:e.lines) if(line.speaker==momentum.actor) {line.text=std::u32string(voices[momentum.actor])+U" "+line.text;found=true;break;}
                if(!found) e.lines.insert(e.lines.begin()+std::min<std::size_t>(1,e.lines.size()),{momentum.actor,voices[momentum.actor],U"敵の指揮の旗を実際に崩した武将が、自分の役を振り返る。"});
            }
            if(!duty.lines.empty() && e.lines.size()>=2)
                e.lines.insert(e.lines.begin()+std::min<std::size_t>(2,e.lines.size()-1),duty.lines.front());
        }
        return e; // Pure reading of settled/public facts; never awards trust or reveals enemy orders.
    }
}
