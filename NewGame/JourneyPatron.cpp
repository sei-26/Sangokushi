#include "StrategistJourney.hpp"
#include "JourneyEpisode.hpp"

namespace frontline
{
    // Derive reputation from completed engagements. Switching at council never farms trust.
    int StrategistJourney::Affinity(Patron p) const
    {
        int value=0;
        if(p==Patron::Cao)
        {
            const auto& c=history[CoalitionMission];
            if(c.won) ++value;
            if(c.review.grand.coalition.returnedOn) ++value;
        }
        if(p==Patron::Sun)
        {
            if(history[YangrenMission].won) ++value;
            if(history[LuoyangMission].won) ++value;
        }
        if(p==Patron::Liu)
        {
            if(history[YellowTurbanMission].won) ++value;
            if(history[XuzhouMission].won) ++value;
        }
        for(int m=XiapiMission;m<mission && m<=ChibiMission;++m)
        {
            if(Invitation(m)==Patron::Liu || patrons[m]!=p || !history[m].completed) continue;
            if(history[m].won) value+=2;
            else if(history[m].withdrawn) --value;
        }
        return std::clamp(value,0,5);
    }

    bool StrategistJourney::ChoosePatron(Patron p)
    {
        if(!SouthernCampaign() || stage!=JourneyStage::Preparation || Invitation(mission)==Patron::Liu ||
            (p!=Patron::Liu && p!=Invitation(mission))) return false;
        if(p==PatronNow()) return true;
        const int previous=goal;
        patrons[mission]=p;goal=Definition().goal;
        for(auto& a:assignments) if(a.duty==JourneyDuty::Hold && a.tile==previous) a.tile=goal;
        Report(std::u32string(PatronName(p))+U"陣営で指揮。"+Definition().briefing);
        return true;
    }

    const JourneyMission& StrategistJourney::PatronMission() const
    {
        static const JourneyMission siege=[] {
            auto m=CampaignMissionDefinition(XiapiMission);
            m.objective=U"曹操軍と北の水門を奪う";m.goal=9+5*Width;
            m.briefing=U"曹操の攻城隊に合流。北橋を渡り、水門を守る兵を退けて一隊を置く。";
            return m;
        }();
        static const JourneyMission depot=[] {
            auto m=CampaignMissionDefinition(GuanduMission);
            m.objective=U"袁紹軍の烏巣へ急行し、糧倉を奪い返す";
            m.briefing=U"史実IF。汝南から引き返し、北の糧倉へ。周囲の曹軍を退けて一隊を入れる。";
            m.goal=10+4*Width;return m;
        }();
        static const JourneyMission rescue=[] {
            auto m=CampaignMissionDefinition(RunanMission);
            m.objective=U"袁紹軍の残兵が待つ北の谷を開く";
            m.briefing=U"退却前に北の谷へ回り、残兵を包囲する敵を退けて合流する。";
            m.goal=9+5*Width;return m;
        }();
        static const JourneyMission flank=[] {
            auto m=CampaignMissionDefinition(ChibiMission);
            m.objective=U"孫権軍の南桟橋から火船を送り、旗艦を奪う";
            m.briefing=U"南側から黄蓋を援護。南桟橋を取ったら、東の船列を北上して旗艦へ。";
            m.goal=8+9*Width;return m;
        }();
        return mission==XiapiMission ? siege:mission==GuanduMission ? depot:mission==RunanMission ? rescue:flank;
    }

    JourneyEpisode NorthernEpisode(const StrategistJourney& j)
    {
        const bool siege=j.mission==XiapiMission, battle=j.mission==GuanduMission;
        const bool guest=j.PatronNow()!=Patron::Liu;
        const bool trust=j.Affinity(j.PatronNow())>=2;
        JourneyEpisode e{j.MissionName(),siege ? U"一九八年・下邳":battle ? U"二〇〇年・官渡と汝南":U"二〇一年・汝南",
            siege ? U"陶謙の死後、徐州を継いだ劉備は、迎え入れた呂布に下邳を奪われた。今、城の外で手を差し出すのは、かつて徐州を攻めた曹操だった。":
            battle ? U"袁紹と曹操が官渡で対峙。袁紹に身を寄せた劉備は、汝南から曹操の背後を突く。そこへ、一騎の赤い影が近づいた。":
            U"官渡で勝った曹操が南に矛先を向けた。劉備のもとに届いた一通の手紙には、汝南の北に取り残された兵の名が並んでいた。",
            j.Definition().objective};
        if(j.stage==JourneyStage::Complete)
        {
            if(siege)
                e.lines={{-1,U"下邳は落ち、呂布は死んだ。許で劉備を待っていたのは、曹操との二人きりの酒席だった。",U"庭先で雷が鳴った。"},
                    {CaoCao,U"玄徳。おぬしが一生、人の下で満足する男なら、わしも今夜はよく眠れたものを。",U"曹操は笑った。劉備の箸が落ちた。"},
                    {0,U"あの人の隣は居心地がいい。だから、今のうちに離れねばならない。",U"袁術を迎撃するため、劉備は許を出た。"},
                    {-1,U"徐州で曹操と決裂した劉備は、東征してきた曹軍に敗れ袁紹のもとへ。関羽は捕らえられ、曹操の陣に残った。",U"三人の旗が離れた。"}};
            else if(battle)
                e.lines={{-1,guest && j.won ? U"烏巣の一角から兵と糧を救い出した。それでも袁紹の大軍は瓦解し、袁紹は北へ逃れた。":U"烏巣が焼け、袁紹の軍は崩れた。勝者の旗は、かつて下邳で並んだ曹操のものだった。",U"官渡から敗報が届いた。"},
                    {3,guest && j.won ? U"俺の名前を覚えてるって？　なら次は、お前たちが俺を見つけてくれ。":U"汝南へ戻ろう。帰る陣をなくした連中が、まだいる。",U"夜道を敗兵が歩いていく。"}};
            else
                e.lines={{0,U"荊州の劉表殿が我々を迎えてくださるそうだ。……また、借り物の城からだな。",U"新野へ向かう道。"},
                    {3,U"城は借りても、ここまで歩いてきた連中は、あんたの仲間でしょう。",U"後ろから聞こえる足音は、一つずつ増えていた。"}};
            return e;
        }
        if(j.stage==JourneyStage::Debrief)
        {
            e.lines={{3,std::u32string(PatronName(j.PatronNow()))+U"の旗で引き受けた役目だ。俺から報告する。",U"主人公が進み出る。"},
                {0,!j.won ? U"帰ってきた者から話を聞こう。次の道は、それから決めればいい。":
                    siege ? (guest ? U"曹操殿が君の名を尋ねたよ。私まで、少し妬けてきた。":U"西門から入った兵たちが、自分の家を探してる。ようやく帰れたんだ。"):
                    battle ? (guest ? U"烏巣から来た兵が、君にもらった握り飯を半分、仲間のために残してたよ。":U"糧道を断ったおかげで、追手が引いた。こちらの兵は汝南へ戻れる。"):
                    guest ? U"北の谷で拾った旗を見たかい。袁の字が、まだ読めたよ。":U"南の峠に火が並んだ。荊州まで、もう道に迷う者はいない。",U"劉備が軍師の肩をたたく。"}};
            return e;
        }
        if(siege)
            e.lines={{2,U"兄者、あいつの陣に飯を食いに行くのか？　徐州に攻め込んできた張本人だぞ！",U"張飛が曹操の旗を指す。"},
                {CaoCao,j.Affinity(Patron::Cao)>=2 ? U"汴水の借りを返そう。わしの水門攻めを預かるなら、精兵もつける。":U"呂布を城から引きずり出したい。北の水門を、わしとやらぬか。",U"曹操は地図を広げた。"},
                {0,U"西門の向こうには、私たちを待つ者がいる。君がどちらへ行っても、城の中で会おう。",U"二つの印が並ぶ。"},
                {3,U"西門か、水門か。どちらの旗を預かるか、軍議で答えを出す。",U"陣営は出陣まで選び直せる。"}};
        else if(battle)
            e.lines={{2,U"止まれ！　曹操の将が、何しに来た！",U"張飛が槍を突き出す。"},
                {1,U"白馬で顔良を斬り、曹公への恩は返した。……帰ったぞ、翼徳。",U"関羽が刀を地に置いた。"},
                {2,U"遅えよ。……飯、三人分よそっちまったじゃねえか。",U"槍の穂先が下がった。"},
                {YuanShao,U"その男が斬った顔良は、わしの将だ。軍師、おぬしは我が軍に何を返せる？",U"袁紹からの書状。"},
                {3,j.Affinity(Patron::Cao)>=3 ? U"下邳で俺に兵を預けた曹操が相手か。あの人なら、まず糧を焼く。":U"汝南で曹操の背を突くか。袁紹の旗で烏巣に駆けつけるか。",U"袁紹軍に加勢する烏巣救援は、史実から分かれる物語。"}};
        else
            e.lines={{1,j.Affinity(Patron::Yuan)>=2 ? U"烏巣で助けた者たちだ。軍師の旗を見たら、弓を持って合流すると言っている。":U"袁紹の兵が谷に取り残されている。こちらの旗を信じてくれるかは分からん。",U"北の谷から矢文が届いた。"},
                {0,U"南の峠を先に開けば、今いる仲間を早く逃がせる。",U"劉備は行列の先を見た。"},
                {2,U"先に行けって言われるのが、一番こたえるんだよな。",U"張飛が関羽をちらりと見る。"},
                {3,guest && trust ? U"あいつらの弓があれば、北から抜けられる。":U"誰の旗で、誰を連れて帰るか。俺が決める。",U"軍議で指揮を執る陣営を選ぶ。"}};
        return e;
    }
}
