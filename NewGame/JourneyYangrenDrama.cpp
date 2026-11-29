#include "JourneyEpisode.hpp"
#include "StrategistJourney.hpp"
#include "JourneyCampaignSupport.hpp"
#include "JourneyCouncil.hpp"

namespace frontline
{
    void BuildEpicCampaignDrama(const StrategistJourney& j,JourneyEpisode& e)
    {
        if(j.mission==YellowTurbanMission && j.stage==JourneyStage::Preparation && j.history[2].review.resolution==JourneyResolution::JoinedMainForce)
            e.lines.insert(e.lines.begin(),{
                {-1,U"黄巾の旗が、村から州郡へ広がっていた。義勇軍は道中の別働任務を本隊へ預け、皇甫嵩のもとへ向かう。",U"一八四年。野営の夜を重ね、小さな旗が官軍の陣へたどり着いた。"},
                {0,U"あの道で、お前が選んだことを覚えている。今度は、もっと多くの兵がお前の合図を待つ。軍師、一緒に行こう。",U"劉備が主人公の肩に手を置く。北と南の太鼓が鳴り始める。"}});
        if(!j.HasYangrenStrategy()) return;
        e.title=U"第二章　陽人・虎とともに";
        e.setting=U"森の向こうに呂布の騎兵。南道には孫堅の旗。合流した後にも、敵の反撃が待っている。";
        e.question=j.ObjectiveBrief();
        if(HasReturningPursuers(j)) e.setting+=U" 汴水で兵を残した徐栄軍の追撃隊が、南道へ回ったとの報せが届く。";
        if(j.stage==JourneyStage::Preparation)
        {
            e.lines={
                {LuBu,U"森へ隠れたくらいで、俺を止められると思うな。……親衛の騎兵は残せ。孫堅の旗が動いてからだ。",U"呂布は先鋒を送り、本陣の後ろにもう一列の騎兵を留める。"},
                {SunJian,U"呂布が何だ。俺の兵も、逃げるためにここへ来たんじゃない。……だが軍師、お前が待てと言うなら待つ。その後は、俺の隣へ来い！",U"孫堅は笑っている。地図の南道に置いた指だけが、動かない。"},
                {1,U"平地で馬と競う必要はない。林へ入らせ、隊列を崩す。孫堅殿を待たせる間は、南の道も守ろう。",U"関羽は森の入口へ駒を置く。"},
                {2,U"その『待て』が長えんだよ！ ……いや、走るなってんなら待つさ。代わりに、俺を呼ぶ時は一番でけえ声で呼べ！",U"張飛は槍を地面へ立てる。もう一度持ち上げ、また立てた。"},
                {0,U"合流できたら終わり、とは思わない方がよさそうだね。君の隣で、最後の騎兵が退くまで旗を守ろう。",U"劉備が主人公の旗を孫堅の旗のそばへ寄せる。"},
                {3,U"聞こえるように呼ぶ。だから、呼んでいない時にも、隣の隊を見ていてくれ。俺の声が届かない場所を、お前たちに預けたい。",U"主人公の言葉に、張飛の槍がようやく止まる。"}};
            const int guide=BianshuiReliefOfficer(j);
            if(HasReturningPursuers(j)) e.lines.push_back({SunJian,U"徐栄の追兵か。ここまで追って来たのなら、俺の兵の顔も覚えて帰れ。軍師、森だけを見て南を空けるなよ。",U"汴水の戦果が、孫堅の南道へ戻ってきた。"});
            if(guide>=0)
            {
                e.setting=U"汴水を帰った兵の案内で、孫堅の南道へたどり着いた。彼らは援護隊に加わり、先鋒戦から合流までの旗をつなぐ。森の向こうには呂布の騎兵。";
                e.lines[2]={guide,guide==2 ? U"汴水の奴らが、今度は俺たちの道案内だってよ！ 軍師、先鋒を崩す間はこっち、合流したら孫堅殿を支えてもらおうぜ！":
                    guide==1 ? U"あの橋を戻った兵が、孫堅殿への道を知っていた。軍師、先鋒を崩す間は我らを、合流した後は本隊を支えさせよう。":
                    U"一緒に橋を帰った兵が、南の道を案内してくれた。軍師、先鋒を崩す間も、孫堅殿を迎える時も、今度は彼らと支え合える。",
                    U"汴水で救援を届けた武将が、同行する兵の旗を見つける。"};
            }
        }
        else if(j.won)
        {
            const auto& y=j.history[YangrenMission].review.grand.yangren;
            e.lines={
                {-1,U"親衛の騎兵が退く。孫堅の旗と義勇軍の旗が、同じ辻に残った。",U"敵を追う声が止み、隣にいる兵の名が呼ばれる。"},
                {SunJian,y.mainReturned>=3500 ? U"お前の合図で、俺の兵も帰ってこられた。軍師、次も隣で戦え。今度は都への道を決めよう。":
                    U"兵は失った。それでも、最後に俺の隣へ旗を立ててくれたな。戻らなかった者の名を聞いてから、次の道を考えよう。",U"孫堅が主人公へ手を伸ばす。"},
                {2,U"あの馬ども、やっと帰りやがった！ おい軍師、孫堅殿も戻ったぞ。今夜くらい、肩の力を抜けよ。",U"張飛が笑う。関羽は最後に戻る隊を待っている。"},
                {3,U"帰った隊から休ませてくれ。ここを守った兵が、次の道を歩く。今夜は、その顔を覚えておきたい。",U"主人公は二つ並んだ軍旗の間へ戻る。"}};
            if(j.stage==JourneyStage::Complete)
                e.lines.push_back({SunJian,j.SunJianTrust()>=SunJianFlankTrust ?
                    U"洛陽の南門を開くか、西で逃げる荷駄を捕らえるか。陽人でお前が見せた指揮なら、どちらも任せられる。一つ選べ。":
                    U"俺は洛陽へ向かう。南門の外で敵を引き受けてくれ。旗が見えたら、本隊を入れる。",U"焼けた都から報せが届く。孫堅が、新しい地図を差し出す。"});
            if(j.stage==JourneyStage::Complete)
            {
                e.lines.push_back({2,U"敵が逃げてんだろ？ 今なら米も取り返せる。軍師、俺を先に出せ。今度は待つだけじゃ終われねえ！",U"張飛が西へ向く。まだ戦の熱が残っている。"});
                e.lines.push_back({1,U"追う前に、足場を残せ。門前を固めれば、本隊も後の兵も通せる。私を前へ置け、軍師。",U"関羽は張飛の槍を押さえず、地図の門へ手を置いた。"});
                e.lines.push_back({0,U"私は、本隊と帰る兵の道を先にしたい。二人の言うことも分かる。軍師、君は何を一番先に通したい？",U"三人の視線が、主人公の同じ地図へ集まる。"});
                for(int a=0;a<3;++a)
                {
                    const auto memory=CouncilMemory(j,a);if(memory.empty()) continue;
                    for(auto it=e.lines.rbegin();it!=e.lines.rend();++it) if(it->speaker==a) {it->text=memory+U" "+it->text;break;}
                }
                e.lines.push_back({3,U"三人とも、違うものを見ていてくれてよかった。何を先にするかは、俺が決める。その理由も、皆に話す。",U"主人公が地図の向きを変え、三人へ見せた。"});
            }
            if(j.stage==JourneyStage::Debrief)
            {
                e.lines[3]={3,y.approach==YangrenApproach::Forest ?
                    U"待てと言った手が、ずっと震えていた。皆が待ってくれたから、最後まで合図を出せた。……今夜は俺が、飯をよそうよ。":
                    U"一緒に押すと決めた時、最後まで支え切れるかは分からなかった。隣に皆の旗が見えた。それで、次の声が出せたんだ。",
                    U"主人公が、選んだ戦い方と戻った兵を同じ地図へ記す。"};
                if(HasBianshuiSupport(j) && TacticChain::Living(j.world,7))
                {
                    const int guide=BianshuiReliefOfficer(j);
                    e.lines[2]={guide,guide==2 ? U"軍師、あの橋の連中も帰ったぞ！ 今度は孫堅殿の旗まで守りやがった。へへ、あいつらも隣で飯だ！":
                        guide==1 ? U"汴水を帰した兵が、今日は孫堅殿の旗を守った。軍師、救ったところで終わらぬ采配だったな。":
                        U"あの橋を帰った兵が、今夜は孫堅殿の兵と笑っている。軍師、君の決断が、二つの戦いをつないだんだね。",
                        U"救援を届けた武将と、汴水から同行した援護隊が、孫堅の兵と同じ火を囲む。"};
                }
            }
        }
        else e.lines={
            {SunJian,U"合図の後にも、敵は来る。次は合流した場所で、誰を残すかまで決めよう。俺も、南からお前の旗を見る。",U"陽人からの撤収。二つの軍の伝令が、同じ地図へ印を置く。"},
            {3,U"合流を急いで、次の騎兵を見るのが遅れた。今度は皆が立てる場所を残す。戻った兵から、話を聞かせてくれ。",U"主人公は森と辻と南道を、一本の線でつなぎ直した。"}};
    }
}
