#include "JourneyXuzhouRoles.hpp"
#include "StrategistJourney.hpp"
namespace frontline
{
    void RecordXuzhouCrossing(StrategistJourney& j,int officer,int from,int to)
    {
        auto& r=j.battleReview.xuzhou;
        if(!j.HasXuzhou() || !r.tracked || j.stage!=JourneyStage::Battle || officer<0 || officer>=3 ||
            !StrategistJourney::OnMap(from) || !StrategistJourney::OnMap(to) || j.world.armies[officer].tile!=to ||
            j.world.tiles[from].terrain!=Terrain::Bridge || to%Width<=8) return;
        const int route=from==Campaign::At(8,5) ? 0:from==Campaign::At(8,9) ? 1:-1;
        if(route<0 || r.crossedBy[route]>=0) return;
        r.crossedBy[route]=officer;r.crossedOn[route]=j.turn;
        j.reports.push_back({j.world.day,std::u32string(EpisodeSpeakerName(officer))+(route==0 ? U"が北の林橋を先に渡った。":U"が南の渡しを先に渡った。")+U"橋の通過だけでは決着しない。辻と本隊へつなごう。"});
    }
    void SettleXuzhouRoles(StrategistJourney& j,bool won)
    {
        auto& r=j.battleReview.xuzhou;
        if(!j.HasXuzhou() || !r.tracked) return;
        r.flagBy=-1;
        if(won) for(int a=0;a<3;++a)
            if(TacticChain::Living(j.world,a) && j.world.armies[a].tile==j.goal && CanOccupyObjective(j.world.armies[a])) {r.flagBy=a;break;}
    }
    std::array<int,3> XuzhouRoleTrust(const JourneyXuzhouRoles& r,bool won)
    {
        std::array<int,3> delta{};if(!r.tracked || !won) return delta;
        for(int a:r.crossedBy) if(a>=0 && a<3) ++delta[a];
        if(r.flagBy>=0 && r.flagBy<3) delta[r.flagBy]+=2;
        return delta;
    }
    std::u32string XuzhouRoleSummary(const JourneyXuzhouRoles& r)
    {
        if(!r.tracked) return {};
        auto Name=[](int a){return a>=0 && a<3 ? EpisodeSpeakerName(a):U"未確認";};
        return std::u32string(U"北橋の一番手 ")+Name(r.crossedBy[0])+U" ／ 南の一番手 "+Name(r.crossedBy[1])+U" ／ 入城時の旗 "+Name(r.flagBy);
    }
    std::vector<JourneyEpisodeLine> XuzhouRoleVoices(const StrategistJourney& j)
    {
        const auto& r=j.battleReview.xuzhou;
        if(!j.HasXuzhou() || !j.won || !r.tracked || r.flagBy<0 || r.flagBy>=3) return {};
        std::vector<JourneyEpisodeLine> lines;
        for(int a=0;a<3;++a)
        {
            const bool north=r.crossedBy[0]==a,south=r.crossedBy[1]==a,flag=r.flagBy==a;
            std::u32string text;
            if(a==0)
                text=flag ? U"最後の旗は、私が持っていたよ。君が残る役も任せてくれたから、あの援軍を城へ迎えられた。":
                    north && south ? U"北も南も、最初の一歩は私が渡ったね。でも、最後の旗を仲間に任せられたことも、同じくらい嬉しい。":
                    north ? U"北の林橋は、私が先に渡った。そこから、辻に残る仲間まで道がつながったんだね。":
                    south ? U"南の渡しは、私が先に通ったよ。その一歩を、最後の旗までつないでくれてありがとう。":
                    std::u32string(EpisodeSpeakerName(r.flagBy))+U"が最後の旗を持っていたね。残る役まで君が考えてくれたことを、私も覚えておく。";
            else if(a==1)
                text=flag ? U"最後に辻を保ったのは私だ。橋を渡る役だけが采配ではない。残す一隊にも、次から名を挙げて任せよ。":
                    north && south ? U"北橋も南の渡しも、先に通った。二つの道を使った策を、最後の旗までつなげたな。":
                    north ? U"北の林橋を先に渡ったのは私だ。軍師、橋を渡る役と、辻に残る役をつないだな。":
                    south ? U"南の渡しは私が先に通った。だが、渡っただけでは終わらぬ。辻の旗が残ったから、援軍が届いた。":
                    U"次も、誰を渡し、誰を残すかから決めよう。地図に置いた駒の名を、戦いの後も忘れるな。";
            else
                text=flag ? U"最後の旗は俺が持ってたぞ！ 前へ出せって策ばかりじゃねえ。俺を残すって策も、悪くなかったぜ！":
                    north && south ? U"北も南も、俺が一番に渡ったんだぞ！ 軍師、両方の橋に俺の名、ちゃんと書いとけよ！":
                    north ? U"北の林橋、一番乗りは俺だ！ 森だって橋だって、出す役を決めてくれりゃ走れるんだぜ！":
                    south ? U"南の渡し、一番乗りは俺だったな！ その先を城までつないだのは、俺ひとりの力じゃねえけどよ！":
                    U"渡る役も、最後に残る役も、次は俺に任せてみろよ。軍師、お前が俺をどこへ出すか、待ってるぜ！";
            lines.push_back({a,text,U"実際の渡河と、決着時の旗の担当を覚えた言葉。",a==2 ? 4:0});
        }
        lines.push_back({3,U"誰が橋を渡り、誰が最後の旗を持ったか。俺も覚えている。次の策でも、一人ずつ名を呼んで役目を渡す。",U"軍師の地図に、仲間が果たした役目が残った。"});
        return lines;
    }
}
