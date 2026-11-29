#include "JourneyEpisode.hpp"
#include "JourneyCouncil.hpp"
#include "JourneyCampaign.hpp"
#include "StrategistJourney.hpp"

namespace frontline
{
    JourneyEpisode BuildCoalitionGrandEpisode(const StrategistJourney&);
    JourneyEpisode BuildYangrenEpisode(const StrategistJourney& j)
    {
        if(j.PlansGrandBattle() || j.HasGrandBattle()) return BuildGrandBattleEpisode(j);
        const auto beat=CampaignBeat(j);
        JourneyEpisode e{beat.phase,U"一九一年・反董卓連合 ／ 陽人の山麓",beat.change,beat.next};
        const bool advance=j.coalitionPlan==CoalitionPlan::Advance;
        if(j.stage==JourneyStage::Preparation)
        {
            e.lines={
                {-1,U"孫堅は梁東で敗れても、散った兵を集め直した。次に董卓軍とぶつかったのが陽人だった。",U"一九一年。孫堅の戦いを背景に、義勇軍が別働隊として加わる。"},
                {advance ? CaoCao:ZhangMiao,!j.history[CoalitionMission].won ?
                    U"酸棗の報告は聞いた。孫堅殿は南道を使う。こちらは、いま動ける隊で次の手を考えよう。":advance ?
                    U"北橋で道を開いてくれた礼だ。うちの斥候が、陽人の北に馬では追えぬ林道を見つけた。お前の伏兵なら使える。":
                    U"酸棗で通した人たちが、陽人までの山道を知っていた。孫堅殿の兵はもう、峠の手前まで案内してもらったよ。",
                    U"酸棗で交わした約束が、南の戦いにも届く。"},
                {LuBu,U"旗を見て追うな。相手が馬の脚を怖がって林へ逃げたら、平地に残った方を先に潰せ。",U"董卓軍。呂布は馬の首を返し、平地に並んだ騎兵を見渡す。"},
                {SunJian,U"俺は南から辻へ出る。足を止められたら、自分で敵を受ける。お前たちには、俺が曲がった先の道を頼みたい。",U"孫堅が南道の曲がり角へ駒を置いた。"},
                {3,U"辻に一隊を入れる。呂布には森で向き直ってもらおう。孫堅殿の前が塞がったら、残した隊を南へ回す。",U"主人公は、二つの隊列が出会う場所を地図に記した。"}};
        }
        else if(j.won)
        {
            const auto& r=j.history[YangrenMission].review.yangren;
            const auto road=r.roadOfficer>=0 ?
                std::u32string(EpisodeSpeakerName(r.roadOfficer))+U"の旗が突っ込んできたときは笑ったよ。あの一手で道が開いた。俺の兵まで、お前の合図を待っていたらしい。":
                r.wasBlocked ? U"南じゃ足が止まった。お前の旗が辻に残っていたから、俺も兵をまとめ直して、そこへ向かえた。":
                U"辻に着いたら、もうお前の旗が見えた。あそこで会おうと言って、本当に会えた。戦場じゃ、それがいちばん難しい。";
            e.lines.push_back({SunJian,road,U"孫堅が、泥のついた地図を主人公に返す。"});
            if(r.counter!=YangrenCounter::None)
            {
                const auto* deed=r.counter==YangrenCounter::ForestLure ? U"が呂布を林に引きずり込んだろう。馬の脚が止まる場所まで、見ていたのか。":
                    r.counter==YangrenCounter::Disrupted ? U"が平地で呂布の列を乱した。あの男とまともにぶつかる前に、列を崩しておく手があったか。":
                    U"が呂布の騎兵を退けたと聞いた。味方でよかったと、兵まで言っていたぞ。";
                e.lines.push_back({SunJian,std::u32string(EpisodeSpeakerName(r.cavalryOfficer))+deed,U"孫堅は北の戦場を指でたどった。"});
            }
            e.lines.push_back({3,r.roadOfficer>=0 || r.counter!=YangrenCounter::None ?
                U"次も呼んでください。今度は戦が始まる前に、あなたと地図を見たい。":
                U"同じ場所にたどり着けたことが、今日の勝ちです。俺も、この辻を覚えておきます。",
                U"主人公は泥の上に、二つの軍旗が出会った場所を指でなぞる。"});
            e.lines.push_back({-1,U"陽人の勝利の先に、洛陽があった。董卓は都を焼き、長安へ退いていく。",U"数日後。孫堅の陣にも、都から逃れた人々がたどり着く。"});
            if(j.stage==JourneyStage::Complete)
            {
                const bool west=j.CanChooseLuoyangPlan(LuoyangPlan::WesternDepot);
                e.lines.push_back({0,U"火が消えても、人は食べなければ生きていけない。孫堅殿が門へ向かうなら、こちらも一つ役目を引き受けよう。",
                    U"劉備が、避難してきた家族のために椀を並べる。"});
                e.lines.push_back({SunJian,west ?
                    U"南門前を空けてもらえれば、俺は本隊を入れられる。もう一つだ。西に荷駄をまとめている敵がいる。陽人で見たお前の指揮なら、先に林へ入って奪える。":
                    U"都を焼いた奴らが、まだ南門に残っている。外からそいつらを引き離せるか。道が開いたら俺が本隊を連れて入る。",
                    west ? U"南門の印に加え、孫堅は斥候が戻った西の林道も指した。":U"孫堅は南門の前に、義勇軍の旗を一本立てた。"});
                e.lines.push_back({3,west ?
                    U"門を開けば本隊と足並みをそろえられる。西へ行くなら、荷を運び出される前に決める。一つだけ引き受けます。":
                    U"南門は俺たちで開きます。先に敵を外へ引き出す。合図があるまで本隊を待たせてください。",
                    U"軍師は、孫堅の前で返事をする。"});
            }
        }
        else
        {
            const auto& r=j.history[YangrenMission].review.yangren;
            if(!TacticChain::Living(j.world,StrategistJourney::AlliedArmy))
                e.lines.push_back({-1,U"南道から、孫堅隊の旗が消えた。伝令は、泥だらけの鞍だけを持って帰ってきた。",U"陽人からの撤収。"});
            else
                e.lines.push_back({SunJian,j.SunJianAtRally() ?
                    U"お前たちのそばまで行けた。次は、そこで兵を踏みとどまらせる手も決めておこう。":
                    r.wasBlocked ? U"俺の兵は南道で止まった。馬が向きを変えたあの曲がり角だ。次の軍議で、あそこから始めよう。":
                    U"合図が来るまで、俺は南にいた。次はどこで声が届くか、地図の上で決めておこう。",
                    U"孫堅は泥を払い、膝の上に地図を広げる。"});
            e.lines.push_back({3,U"先に出す隊と、南へ回せる隊を決め直す。まだここで終われない。",U"主人公は出陣前の軍議に戻る。"});
        }
        return e;
    }
    JourneyEpisode BuildLuoyangEpisode(const StrategistJourney& j)
    {
        const auto beat=CampaignBeat(j);
        const bool west=j.luoyangPlan==LuoyangPlan::WesternDepot;
        JourneyEpisode e{beat.phase,west ? U"一九一年 ／ 洛陽西郊":U"一九一年 ／ 洛陽南郊",beat.change,beat.next};
        if(j.stage==JourneyStage::Preparation)
        {
            e.lines={
                {SunJian,west ? U"斥候が戻った。荷駄はもう、東に向けて並び始めている。先頭を止める間に、護衛を引き離せるか。":
                    U"都が見えたぞ。……あんな煙の向こうに、帰る家を探している者がいる。軍師、門を頼む。開いたら、俺も兵と一緒に通る。",
                    U"焼け跡の方から、明け方の風が吹く。"},
                {1,west ? U"護衛は私が受ける。荷駄を追うなら南からだ。逃げ道の先に、もう一隊を置こう。":
                    U"城壁に沿っていけば、守備が見える。正面で止める隊と門前へ向かう隊を決めておけ。",
                    U"関羽が鞘の先で進路を引いた。"},
                {3,west ? U"荷には手を出すな。車を止める隊と、護衛を崩す隊に分ける。米も兵も持って帰るぞ。":
                    U"開けたら終わりじゃない。本隊が通るまで、俺たちが門を預かる。孫堅殿、その先で見たものを、後で俺にも聞かせてください。",
                    U"主人公は出陣の用意を命じた。"}};
        }
        else if(j.won)
        {
            e.lines={
                {SunJian,west ? U"荷駄が戻ってきたか。なら、うちの兵は都で略奪せずに済む。今夜は兵と逃げてきた者に、同じ釜から米をよそわせよう。":
                    U"南門で、お前の旗の下を俺の兵が通った。勝鬨を上げかけた奴もいたが、門の内側を見て黙ったよ。軍師……ここから先の仕事も、軽くはないな。",
                    U"夕暮れ。孫堅が城の前で馬を下りる。"},
                {3,west ? U"釜が空になるまで、火は消さないでください。道で会った家族が、まだ来ていません。":
                    U"ここを通る人たちに、旗の意味を聞かれました。戻っていいという合図だと、そう答えました。",
                    U"主人公は、焼け残った敷石の上に立つ。"},
                {-1,U"孫堅は洛陽に入り、荒らされた陵墓の修復にあたった。やがて兵を引き、魯陽に戻る。",
                    U"第二章　反董卓連合　完。"}};
        }
        else
            e.lines={{3,j.depotInterception ? U"次は先に東へ回って、車が逃げる道を塞ぐ。その間に護衛を崩そう。":
                west ? U"荷駄には届かなかった。次は焦って陣へ入る前に、守備を引き離す隊を置こう。":
                U"門への合図は出せなかった。次は守備を引き受ける隊と、旗を立てる隊の進路を分けよう。",
                U"主人公は、出陣前の軍議に戻る。"}};
        const auto& decision=j.battleReview.campaign;
        const int voice=decision.aim==CouncilAim::Rescue ? 0:decision.aim==CouncilAim::Regroup ? 1:decision.aim==CouncilAim::Pursuit ? 2:-1;
        if(voice>=0 && j.stage==JourneyStage::Preparation)
        {
            const char32_t* lines[]={U"私の案を選んでくれたんだね。孫堅殿のそばから出る。前へ行く二人が戻る時にも、道を残しておこう。",
                U"門前は私が先に見る。軍師、私の案を採ったからといって、追撃の目まで閉じることはない。張飛にも別の役目を渡せ。",
                U"よし、俺が先回りだ！ 軍師、逃げ道を塞いだらお前の合図を待つ。……今度は、ちゃんと待つからな！"};
            e.lines.insert(e.lines.begin()+1,{voice,lines[voice],U"軍議で採った案が、その武将の出陣位置と役目になった。"});
            for(auto& line:e.lines) if(line.speaker==3) line.text=voice==0 ?
                U"兵を通す道を先にする。張飛、敵が退いたら知らせてくれ。関羽、門を頼む。追わない今にも、二人の目が要る。":voice==1 ?
                U"まず門前で陣を整える。劉備殿は本隊へ、張飛は追う敵を見ていてくれ。関羽の旗を、二人の働きで支える。":
                U"荷駄を追う。だが張飛一人へ預けない。関羽は護衛を引き受け、劉備殿には帰る道を見ていてほしい。";
        }
        if(j.won && j.stage==JourneyStage::Debrief)
        {
            if(voice>=0)
            {
                const char32_t* replies[]={U"君が兵を先にした理由を、皆が歩いて見せてくれたね。あの軍議の続きを、今日はこの門で話せる。",
                    U"足場を整えてから進む。その案を最後まで通したな。張飛も、ただ待っていたわけではない。皆の役目があった。",
                    U"荷駄を止めたぞ！ 俺の案に乗った以上、帰りも任せろよ、軍師。米を待ってる連中の顔まで見に行こうぜ！"};
                e.lines.insert(e.lines.begin()+1,{voice,replies[voice],U"軍議の意見が、実際の戦果を経て言葉になる。"});
            }
            if(decision.guidedSteps>0 && decision.escortBy>=0 && decision.escortBy<3)
                e.lines.insert(e.lines.begin()+1,{decision.escortBy,U"最後に残した一隊にも、役目があった。軍師、本隊が通るまで前を見ていたぞ。",U"実際に露払いをした武将が、戻った本隊を迎える。"});
            if(decision.fastEntryOn) for(auto& line:e.lines) if(line.speaker==3)
                line.text=U"門の旗も、道の先も、皆が確かめてくれた。もう待たせる理由はなかった。皆で、この門をくぐろう。";
        }
        return e;
    }
    JourneyEpisode BuildCoalitionEpisode(const StrategistJourney& j)
    {
        JourneyEpisode episode;
        if(!j.CanChooseCoalitionPlan()) return episode;

        episode.title=U"第二章　反董卓連合";
        episode.place=U"一八九年 ― 一九〇年　洛陽から関東へ";
        episode.setting=U"史実の政変と挙兵を背景に、義勇軍の軍師を描く。";
        episode.question=U"大軍が集うとき、小さな旗は何のために立つか。";
        episode.lines={
            {-1,U"広宗の戦いから五年。霊帝が崩じ、大将軍・何進は董卓を都へ呼び寄せた。董卓が着く前に、何進は宦官たちに殺された。",
                U"一八九年・洛陽。宮門が閉じられ、都からの報せは途切れた。"},
            {-1,U"混乱の中で軍を握った董卓は、少帝を退け、陳留王・劉協を帝に立てた。都から逃れた者が、街道を東へ向かった。",
                U"洛陽からの書状が、劉備たちの野営地へ届く。"},
            {DongZhuo,U"門を開けろ。明日から、あれが天子のお通りになる門だ。並んで頭を下げる順も、今夜のうちに決めておけ。",
                U"洛陽。董卓は新しい帝の車が通る石畳を見下ろす。"},
            {LuBu,U"では、先に馬を通しておきましょう。頭は下げても、袖の下まで見せる者ばかりではありませんから。",
                U"董卓に従った呂布が、宮門の下に騎兵を並べる。"},
            {2,U"都じゃ、帝の椅子まで兵が運ぶのかよ。兄者、俺たちは何を待ってる？",U"張飛が読みかけの書状を、握ったまま顔を上げる。"},
            {1,U"その兵は、どこの道から来た。逃げた者は、どこへ出る。軍師、都の印より先に、道を見せてくれ。",
                U"関羽が張飛の拳をほどき、しわになった書状を机へ広げる。"},
            {3,j.history[0].rescued ? U"あの車も、道が開くまで誰にも届かなかった。今度は洛陽から来る人に、こちらから道を教えよう。":
                U"道を開いた日に、そこを通る人を見送った。今度は、その人たちが逃げ込める場所まで地図に入れよう。",
                U"軍師は、城の印のあいだに渡し場と村を書き込む。"},
            {-1,U"年が明け、関東の諸侯が董卓を討つために挙兵した。袁紹が盟主に推され、先に陳留で挙兵していた曹操も加わった。",
                U"一九〇年・正月。各地から軍旗が上がり、反董卓連合が結成される。"},
            {YuanShao,U"これだけの旗を預かった。諸侯が勝手に進み、勝手に倒れれば、それこそ董卓の思う壺だ。まず、どこへ兵を集めるかだ。",
                U"河内。盟主・袁紹は、各地から届いた書状を並べる。"},
            {SunJian,U"兵糧を数え直せ。洛陽へ向かう途中で腹が減ったから帰る、なんてことが言える兵は、ここには一人もおらん。",
                U"南の戦線。孫堅は魯陽へ向かう隊列に目をやる。"},
            {CaoCao,U"旗が多いほど、皆が誰かの先陣を待つ。俺は待たん。北橋の前哨を落とせるか。渡った後のことは俺が引き受ける。",
                U"酸棗。曹操が、劉備たちの地図に北橋を示す。"},
            {ZhangMiao,U"孟徳、兵の後ろには米を運ぶ者がいる。今日は村を出る者まで同じ道だ。二つの烽火を守ってくれれば、私が人を通す。",
                U"張邈は書状を置き、街道に沿って並ぶ村の名を一つずつ読む。"},
            {1,U"前哨を取れば先行隊が渡れる。街道を守れば人は通れるが、その間、こちらの兵は橋を越せぬ。",
                U"関羽が二通の書状の間に、義勇軍の駒を置いた。"},
            {3,U"兵は分けられない。どちらか一つ、俺が引き受ける。決めた役目を、皆で果たそう。",
                U"軍師は、返事を待つ使者たちへ向き直る。"}};
        if(j.grandCampaign && j.coalitionBattleCampaign)
        {
            episode.question=U"先行する曹操と押すか、孤立した援軍を連れて帰るか。";
            episode.lines.resize(10);
            episode.lines.push_back({CaoCao,U"俺は汴水を渡る。隣に旗を並べるなら来い。だが張邈の兵が南で孤立するなら、そちらを頼めるか。",U"曹操は西へ、張邈は南の援軍へ伝令を出す。"});
            episode.lines.push_back({ZhangMiao,U"前へ進む者だけが戦っているわけではない。援軍の包囲を開き、孟徳も彼らも帰せる橋を残してくれ。",U"二つの役目が、同じ汴水の地図へ置かれた。"});
            episode.lines.push_back({3,U"攻めをつなぐか、帰る旗をつなぐか。引き受ける役目は俺が決める。",U"主人公は、二人の使者へ向き直る。"});
        }
        return episode;
    }

    JourneyEpisode BuildCoalitionBattleEpisode(const StrategistJourney& j)
    {
        if(j.HasCoalitionBattle()) return BuildCoalitionGrandEpisode(j);
        const auto beat=CampaignBeat(j);
        const bool protect=j.coalitionPlan==CoalitionPlan::Protect;
        JourneyEpisode episode;
        episode.title=beat.phase;
        episode.place=protect && !j.legacyBattlefield ? U"一九〇年・反董卓連合 ／ 酸棗の集落街道":U"一九〇年・反董卓連合 ／ 酸棗西の渡し";
        episode.setting=beat.change;
        episode.question=beat.next;
        if(j.stage==JourneyStage::Preparation)
        {
            episode.lines={
                {0,protect ? U"張邈の使者に返事を届けたよ。街道沿いの二つの火を、隊列が抜けるまで預かる。":
                    U"曹操の使者に返事を届けたよ。私たちが北橋の前哨を取り、先行隊へ合図を出す。",U"劉備が、引き受けた方の書状を地図に留める。"},
                {1,protect ? U"南へ敵を寄せられても、北の隊は持ち場を離れるな。翼徳、手を貸すなら火を空けずにできる形で頼む。":
                    U"北橋に全員を詰めるな。南橋に別の隊を出せば、前哨を守る兵にこちらの行き先を絞らせずに済む。",U"関羽は北と南に駒を置く。"},
                {2,protect ? (j.legacyBattlefield ? U"持ち場は離れねえよ。けど敵が川を渡ってきたら、こっちで受け止めていいんだな？":
                    U"持ち場は離れねえよ。けど敵が林から出てきたら、こっちで受け止めていいんだな？"):
                    U"橋の先に立ったら、追うより先に合図だな！ 向こうの連中が聞き逃さねえ声で呼んでやる。",U"張飛は自分の駒に手をかけ、軍師を見る。"},
                {3,protect ? U"二つとも火が見えるまで待て。誰を残し、誰を援護へ回すか、出る前に俺が決める。":
                    U"北橋へ誰を渡すか、先に決める。陣に入る隊と、敵を引き受ける隊で合図を合わせよう。",U"主人公が地図を三人の間へ寄せる。"}};
            const auto& support=j.GuangzongSupport();
            if(support.swift)
                episode.lines[2]={2,U"広宗で旗を見た鄒靖殿の兵だ。後ろは任せろってさ。なら、俺は最初から前へ出られるな！",
                    U"官軍の援兵が陣を固める。軍師は張飛の駒を敵に近づけた。"};
            if(support.roadOfficer>=0)
                episode.lines[1]={1,U"広宗で会った人の縁だ。このあたりを知る者が、脇道に案内してくれる。私は皆より一足先に出よう。",
                    U"軍師は案内人から聞いた脇道に、関羽の駒を移した。"};
            const auto& previous=j.history[YellowTurbanMission];const auto& grand=previous.review.grand;
            if(previous.won && grand.relievedOn && grand.leftReturned>0)
                episode.lines.push_back({grand.reliefOfficer,grand.reliefOfficer==1 ?
                    U"北で道をつないだ兵からの報せだ。ここを通れば、先へ出られる。あの日の軍師の采配を、皆が覚えていてくれた。":grand.reliefOfficer==2 ?
                    U"広宗の連中が、近道を教えてくれたぜ！ 北へ助けに行ったこと、まだ覚えてたんだな。軍師、先に行って待ってるぞ！":
                    U"広宗の北で会った兵が、この道を教えてくれた。あの日の続きが、こんなところにもあったんだね。軍師、先に出て皆を待つよ。",
                    U"主人公が、その武将の駒を案内された脇道へ進めた。幕の外から、懐かしい兵たちの声が届く。"});
        }
        else if(j.won)
        {
            episode.lines={
                {-1,beat.change,U"酸棗の陣へ、義勇軍の報せが届く。"},
                {0,protect ? U"張邈殿の使者が、火を見て村を抜けられたと話していた。守りに残った隊の名も伝えておいたよ。":
                    U"曹操殿の使いに、北橋が開いたと知らせた。次の行軍に使えるよう、南から来た敵のことも伝えておいたよ。",U"劉備は報告を受け、主人公に書状を渡す。"},
                {protect ? ZhangMiao:CaoCao,protect ?
                    U"兵を通すと約束したが、先に村の者を通した。隊列の最後で子どもが振り返ってね。二つの火が、あの子にも見えていた。":
                    U"橋は開いた。よし、渡るぞ。軍師、南から来た敵をもう一度地図に置いてくれ。帰り道が分かっていれば、もう一歩先まで行ける。",
                    protect ? U"酸棗。張邈は帰ってきた使者に水を渡し、軍師を席へ招く。":U"酸棗。曹操は渡河の命令を出すと、軍師の前に新しい地図を広げる。"},
                {3,protect ? U"人が通れたなら、今日の約束は果たせた。残った火の場所も、次の地図に書いておこう。":
                    U"橋は開いた。その先へ進む隊にも、戻る道まで教えておこう。俺たちの役目はそこまでだ。",U"軍師は、引き受けた役目の結果を書状に添えた。"}};
        }
        else
            episode.lines={
                {0,protect ? U"使者には、街道がまだ危ないと伝えたよ。今は返事を急がなくていい。次の配置を一緒に決めよう。":
                    U"先行隊には、北橋の向こうへ踏み込むなと報せた。次は誰が前哨に届くか、最初の配置から見よう。",U"劉備が、軍議で受け取った書状を開き直す。"},
                {3,U"引き受けた役目は覚えている。次は、どこで援護が届かなかったかから考える。",U"主人公は三人を呼び戻した。"}};
        return episode;
    }
}
