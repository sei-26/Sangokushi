#include "JourneyEpisode.hpp"
#include "JourneyCampaign.hpp"
#include "JourneyAftermathRole.hpp"
#include "StrategistJourney.hpp"
#include "JourneyPreludeOpening.hpp"
namespace frontline
{
    JourneyEpisode BuildYellowTurbanEpisode(const StrategistJourney&);
    JourneyEpisode BuildCoalitionBattleEpisode(const StrategistJourney&);
    JourneyEpisode BuildYangrenEpisode(const StrategistJourney&);
    JourneyEpisode BuildLuoyangEpisode(const StrategistJourney&);
    JourneyEpisode BuildXuzhouEpisode(const StrategistJourney&);
    JourneyEpisode CampaignEpisode(const StrategistJourney& j)
    {
        if(j.mission==0 && j.stage==JourneyStage::Debrief) return PreludeOpeningAftermath(j);
        if(j.HasXuzhou()) return BuildXuzhouEpisode(j);
        if(j.stage==JourneyStage::Complete && !j.won)
        {
            const auto beat=CampaignBeat(j);
            JourneyEpisode e{beat.phase,U"義勇軍 ／ 戦役の知らせ",beat.change,beat.next};
            e.lines={{-1,beat.change,U"義勇軍の旗の下に、次の戦役を知らせる使者が来た。"},
                {0,j.battleReview.resolution==JourneyResolution::Unfought ? U"今日は兵を出さずにすんだ。だが、待っていた人には私たちの口から伝えよう。":
                    U"帰れた兵の名から呼ぼう。何が起きたかは、明日の私たちにも聞かせておかなくては。",U"劉備は報告を机に置き、主人公の隣に腰を下ろした。"},
                {-1,beat.next,U"義勇軍が受け持った局地戦の記録を残し、戦役は次の局面へ移る。"}};
            if(j.mission==YangrenMission)
                e.lines.push_back({SunJian,U"焼けた都へ行く。次は南門の外で引き受けられる仕事がある。どうだ、来るか。",U"孫堅の使者が、新しい作戦図を広げた。"});
            return e;
        }
        if(j.mission==YellowTurbanMission) return BuildYellowTurbanEpisode(j);
        if(j.mission==CoalitionMission) return BuildCoalitionBattleEpisode(j);
        if(j.HasSunJian()) return BuildYangrenEpisode(j);
        if(j.mission==LuoyangMission) return BuildLuoyangEpisode(j);
        JourneyEpisode e;const auto beat=CampaignBeat(j);e.title=beat.phase;
        e.place=U"一八四年・黄巾の乱を背景とする創作戦役";e.setting=beat.standing;e.question=beat.next;
        if(j.stage==JourneyStage::Preparation)
        {
            e.lines.push_back({-1,beat.change,U"前の一戦から、戦役の局面が動く。"});
            if(j.mission==0) e.lines.insert(e.lines.end(),{
                {1,U"この古い印は、何だ。今日の敵の位置ではないな。",U"関羽が、主人公の地図に残る黒い丸を示す。",3},
                {3,U"村を焼いた頭目を狙った場所だ。そいつの道ばかり調べて、仲間の退路を描かなかった。",U"主人公は地図を畳みかけ、手を止めた。"},
                {4,U"私らも家を追われました。仇の顔は知らない。車にいる子が帰れる所を、それだけを探してます。",U"季安は黒い丸の隣に、小さな村の印を描いた。"},
                {0,U"君が取り戻したいのは、その男の首か。それとも、あの村で暮らせた日々か。",U"劉備は答えを急がせず、主人公の手から目を離さない。",1},
                {3,U"……両方だ。まだ憎い。でも、あいつの首を取っても次の誰かが村を焼くなら、俺の戦いは終わらない。",U"主人公は黒い丸から、地図の外へ視線を上げた。"},
                {2,U"なら、でっかくやろうぜ。まず今日の追手を止める。その先は、帰ってから一緒に考えりゃいい！",U"張飛が自分の駒を差し出した。関羽も、黙って隣に置く。",5},
                {3,U"俺の策で、この乱世を終わらせたい。……だから最初の一手を、一人で決めたくない。皆、力を貸してくれ。",U"復讐の印が残る地図に、初めて味方の駒が並んだ。"}});
            else if(j.mission==1) e.lines.insert(e.lines.end(),{
                {0,j.CurrentPledge()==JourneyPledge::Preserve ? U"兵を守ると言ったね。君が選んだ北橋の配置で、港の側面を突こう。":j.CurrentPledge()==JourneyPledge::Coordinate ? U"皆をつなぐと約束したね。南橋で前衛を崩し、仲間へ渡す策を任せたい。":U"今度は、敵の道を断つ。港を奪えれば、我らも本隊の作戦へ加われる。",U"地図は、村から河港へ広がった。"},
                {2,U"見ろよ、港いっぱいに敵の旗だ！ あれを全部ひっくり返しゃ、さぞいい眺めだろうな！",U"張飛が南橋へ駒を滑らせる。"},
                {1,U"旗より指揮所だ。……だが、その眺めは悪くない。",U"関羽の口元が、ほんの少しだけ緩む。",2},
                {1,U"敵を追って散るな。最後に指揮所へ入る隊も決めておけ。",U"占領が、この戦いの決着になる。"},
                {3,U"港を取るぞ！ この川の先まで、俺たちの旗を届かせる。皆、力を貸してくれ！",U"地図の先には大河。その向こうには、まだ見ぬ戦場がある。"}});
            else e.lines.insert(e.lines.end(),{
                {0,j.history[1].won ? U"河港から開いた道を、本隊が進んだ。決戦の両翼を、君に任せたい。":
                    U"本隊は河港を回って先へ進んだ。今度は、両翼の守りをこちらが引き受ける。",U"本隊の使者が、主人公へ作戦図を手渡す。"},
                {1,j.RequiredHoldTurns()==2 ? U"河港の合図を、本隊も覚えた。二指揮持たせれば決着する。":U"両方を三指揮持たせる。その時間が、本隊の勝ち筋になる。",U"前戦の采配が、必要な時間まで変えた。"},
                {2,U"向こうの山まで、火をつなぐんだな！ どうせなら、天下に見せてやろうぜ！",U"張飛が遠い尾根へ手をかざす。"},
                {1,U"見せるとも。私とお前、どちらの火も消させぬ。軍師、合図を頼む。",U"二人が左右の駒へ手を添える。"},
                {3,U"二つの火で、本隊を勝たせる。俺たちの一戦で、この戦役を動かすぞ！",U"戦場の向こうから、幾千もの鬨の声が返ってきた。"}});
        }
        else if(j.stage==JourneyStage::Complete)
            e.lines={{0,U"もう、一戦だけ力を貸してくれとは言わない。これからも、我らの軍師として共に来てほしい。",U"劉備が、正式な作戦図を主人公に預ける。"},
                {2,U"聞いたか、軍師！ 次の戦も、お前が俺を走らせるんだぞ！",U"張飛は、初めて会った日と同じ声で呼ぶ。"},
                {1,U"だが、乱が終わっても天下はまだ定まらぬ。次は、誰のために策を立てる。",U"地図の外に、次の時代がある。"},
                {3,U"ここから先も、俺は皆と行く。次の策は、もっと遠くまで届かせる。",U"軍旗の下に、軍師の席がある。序章、完。"}};
        else if(!j.won) e.lines={{3,U"俺の策では、任務を果たせなかった。やり直せるなら、どこを変えるか。ここで引くなら、誰を連れて帰るか。",U"軍議に戻るか、この結果を引き受ける。"},
            {1,U"どちらにせよ、どこで止まり、どこを空けたかは覚えておけ。",U"関羽は盤上に残った駒を指した。"}};
        else e.lines={{-1,beat.change,U"一戦の結果が、次の役目を変える。"},
            {j.mission==1 ? 2:0,j.mission==1 ? U"港の旗が変わったぞ！ 軍師、これで本隊が動けるんだな。":U"君の采配で、次へ進む道ができた。残った兵も糧も、そのまま次へ連れていこう。",U"勝った理由と代償が、仲間の記憶に残る。"},
            {3,beat.next,U"次へ進む返答と約束は、戦後の画面で任意に選べる。"}};
        const auto role=ReadRoleAftermath(j);
        if(!role.lines.empty()) { e.lines=role.lines;e.setting=role.summary; }
        return e;
    }
    std::vector<JourneyDialogueLine> CampaignPortConversation(const StrategistJourney& j,int who)
    {
        if(j.stage==JourneyStage::Preparation)
        {
            if(who==0) return {{0,j.history[0].rescued ? U"季安が港の道を教えてくれた。あの時、君が待った車が、今度は我らの策を助けている。":
                j.history[0].won ? U"君が開いた道を通って、兵が集まった。今度は、その力で港を取る策を聞かせてほしい。":
                    U"いま戻った兵でできる策を聞かせてほしい。河港なら、正面だけが道じゃない。"},
                {3,j.CurrentPledge()==JourneyPledge::Preserve ? U"兵を守ると答えた。北橋から回る配置で、正面へ全員をぶつけるのを避けたい。":U"南橋の前衛を崩し、指揮所へつなぐ。俺たちの勝ち方で、本隊も動かしたい。"},
                {0,U"ああ。君の一戦が、もう他の人の明日にもつながっている。私は、その策に兵を預ける。"}};
            if(who==1) return {{1,U"橋を渡った後まで策をつなげ。斬った敵の数ではなく、指揮所を取れたかで終わる戦いだ。"},
                {3,U"最後に旗を立てる隊を残す。追うなと呼んだら、俺の方を見てくれ。"},
                {1,U"見る。だが、前に口にした約束も忘れぬぞ。北へ回るなら、その兵をどう帰す。"}};
            return {{2,U"今度は車を待たなくていいんだな！ 橋を抜く役なら、俺を呼べよ！"},
                {3,U"抜いた先で一人にする気はない。関羽と劉備の手もつながる所で、お前を出す。"},
                {2,U"よし！ 港を取ったら、本隊の連中にも聞かせてやろうぜ。俺たちの軍師の策だった、ってな！"}};
        }
        if(!j.won) return {{who,who==2 ? U"港まで届かなかったな。次は、どこで俺を呼ぶ？ 同じ所で止めんなよ、軍師。":U"港を取るには至らなかった。敵を追った所と、占領へ向かった所を見直そう。"},
            {3,U"次は最後に誰を指揮所へ入れるか、俺が先に決める。"}};
        const auto& story=j.history[1].story;
        if(story.pledge!=JourneyPledge::None && !story.pledgeKept)
            return {{who,who==1 ? U"勝った。だが、出る前の言葉と同じ戦いだったか。軍師、その話は置いていくな。":who==0 ? U"港は取れたね。でも、君が約束した勝ち方には届かなかった。次へ行く前に、それも覚えておこう。":U"勝ったぞ！ ……でもお前、さっきから約束の紙を見てんだろ。忘れたふりはするなよ。"},
                {3,U"次は軽く言わない。この勝利で済ませず、次の策で答える。"}};
        if(story.costly) return {{who,U"港の旗は変わった。だが、戻らなかった兵のことも、本隊へ伝えなくてはならない。"},
            {3,U"次の役目が大きくなっても、今日の損失を小さく扱わない。そこまで俺の戦果だ。"}};
        if(who==1) return {{1,story.pledgeKept ? U"港だけでなく、前の約束も守ったな。その合図なら、次の戦でも待てる。":
            j.history[1].review.port.JointCapture() ? U"守備隊を退けた合図で、別の隊が旗を立てた。あの間の取り方は次も覚えておこう。":
                U"指揮所に旗が立ち、ようやく本隊へ道が通った。最後に誰を走らせるか、その判断が肝だな。"},
            {3,U"今度は、本隊と俺たちの合図をつなぐ。もう、自分たちだけの一戦では済まないんだな。"}};
        if(who==2) return {{2,(j.battleReview.coordinatedOfficers&4) ? U"見たか、俺たちの連鎖！ 本隊にもあの合図を教えてやろうぜ！":U"港の旗が変わったぞ！ 次は、本隊の連中とでかい戦だな、軍師！"},
            {3,U"その働きが、次の決戦まで動かした。お前をどこへ走らせるか、今度はもっと大きな地図で決める。"}};
        return {{0,U"本隊の使者が、君の名を聞いてきたよ。次は、一方面の采配を任せたいそうだ。"},
            {3,U"俺の策で、皆が次に戦う場所まで変わる。……今度は、その重さを知って引き受ける。"},
            {0,U"私も一緒に引き受ける。だから、同じ地図の所へ来てくれ。"}};
    }
}
