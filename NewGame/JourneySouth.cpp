#include "StrategistJourney.hpp"
#include "JourneyEpisode.hpp"

namespace frontline
{
    void StrategistJourney::MarchSouth()
    {
        ++mission;
        stage=JourneyStage::Preparation;grandCampaign=true;
        turn=1;enemyPolicy=1;assignments={};battleReview={};lastChain={};
        retryRelief.reset();retryDefense.reset();
        reinforced=won=withdrawn=depotInterception=legacyBattlefield=false;
        reserveFood=0;convoyRoute=JourneyConvoyRoute::Road;goal=Definition().goal;
        world.day+=mission==BowangMission ? 365*8:mission==ChangbanMission ? 365*6:60;
        auto& camp=world.cities[0];
        const auto basic=PreparationCosts(0), supply=PreparationCosts(1);
        camp.food=std::max(camp.food,std::max(basic.TotalFood(),supply.TotalFood()));
        camp.gold=std::max(camp.gold,std::max(basic.gold,supply.gold));
        camp.troops=std::max(camp.troops,5200);
        ++world.revision;
        Report(Definition().briefing);
    }

    void StrategistJourney::DeploySouth()
    {
        const bool forest=mission==BowangMission, bridge=mission==ChangbanMission;
        auto& g=battleReview.grand;g.active=true;
        world.generals[3].name=forest ? U"夏侯惇":bridge ? U"曹純・虎豹騎":U"蔡瑁・前衛";
        world.generals[4].name=forest ? U"于禁":bridge ? U"夏侯恩":U"曹仁・旗艦守備";
        world.armies[3].troops=1250*CombatSettings(difficulty).enemyPercent/100;
        if(bridge || forest) world.armies[3].arm=Arm::Cavalry;
        auto add=[&](int side,const char32_t* name,int x,int y,int troops,bool bow=false)
        {
            General officer;
            officer.name=name;officer.faction=officer.home=side;officer.leadership=82;
            officer.trait=bow ? Trait::Resolute:Trait::Inspiring;
            officer.tactic=bow ? Tactic::Volley:Tactic::Rally;
            Army a;a.general=int(world.generals.size());a.faction=side;
            a.tile=a.target=Campaign::At(x,y);a.food=12000;a.morale=90;
            if(bow) a.arm=Arm::Bow;
            a.troops=side ? troops*CombatSettings(difficulty).enemyPercent/100:troops;
            world.generals.push_back(officer);world.armies.push_back(a);
            if(!side) g.alliedStarted+=troops;
        };
        add(0,forest ? U"趙雲・伏兵":bridge ? U"趙雲・救出隊":U"黄蓋・火船隊",4,7,3600);
        add(0,forest ? U"劉封・林弓隊":bridge ? U"糜竺・護衛隊":U"周瑜・左軍",5,4,2300,true);
        const bool returned=mission==ChibiMission && history[ChangbanMission].won;
        add(0,forest ? U"荊州義兵":bridge ? U"簡雍・誘導隊":returned ? U"趙雲・長坂の帰還兵":U"江東弓隊",5,10,returned ? 3200:2300,true);
        add(1,forest ? U"李典":bridge ? U"張遼":U"張遼・北船団",10,4,1100,true);
        add(1,forest ? U"曹軍別働隊":bridge ? U"徐晃":U"徐晃・南船団",11,10,1100,true);
        add(1,forest ? U"曹軍後陣":U"曹操",13,3,4000);
        world.armies[10].stance=battle::Stance::Guard;
    }

    void StrategistJourney::CheckSouth()
    {
        auto& g=battleReview.grand;
        const bool secured=PositionSecured(goal);
        if(mission==BowangMission && !CanOccupyObjective(world.armies[3]))
        {
            Finish(true,U"夏侯惇の前衛が崩れた。林の奥で待つ仲間に、引き揚げの笛を吹いた。");return;
        }
        if(!secured)
        {
            if(mission==ChangbanMission) {g.openedOn=0;g.openedBy=-1;}
            return;
        }
        if(!g.openedOn)
        {
            for(int i=0;i<3;++i) if(world.armies[i].tile==goal) g.openedBy=i;
            g.openedOn=turn;
            if(mission==ChangbanMission) {Report(U"張飛「まだ婆さんが渡ってる！　あと一息、ここで止めるぞ！」");return;}
            if(mission==ChibiMission)
            {
                world.tiles[goal].owner=world.player;
                goal=Definition().secondGoal;
                for(auto& a:world.armies) if(a.faction!=world.player && a.troops>0)
                    a.morale=std::max(0,a.morale-30);
                ++world.revision;
                Report(U"黄蓋の火船が突入！　曹軍の士気が30低下。北東の旗艦を奪え！");return;
            }
        }
        if(mission==ChangbanMission && turn<=g.openedOn) return;
        world.tiles[goal].owner=world.player;++world.revision;
        Finish(true,mission==ChibiMission ? U"旗艦が落ちた。燃える船団を離れ、曹操軍が北へ退いていく。":
            mission==ChangbanMission ? U"最後の一人が橋を渡った。趙雲が戻り、江夏への道が開いた。":U"林道を封じた。退路を失う前に、曹軍は追撃を諦めた。");
    }

    JourneyEpisode SouthEpisode(const StrategistJourney& j)
    {
        const bool forest=j.mission==BowangMission, bridge=j.mission==ChangbanMission;
        JourneyEpisode e{j.MissionName(),forest ? U"二〇二年・博望坡":bridge ? U"二〇八年・当陽長坂":U"二〇八年・赤壁",
            forest ? U"徐州を失い、袁紹のもとに身を寄せた劉備。官渡で曹操が勝ち、流転の果てに辿り着いたのは、劉表の荊州だった。":
            bridge ? U"六年後。諸葛亮を迎えた劉備のもとに、劉表の死と荊州降伏の報が届く。南へ急ぐ民の背に、曹操の騎兵が迫る。":
            U"江夏から諸葛亮が江東へ渡った。孫権は曹操と戦う道を選ぶ。周瑜の陣で、黄蓋が小さな舟を一艘、地図の上に置いた。",
            j.Definition().objective};
        if(j.stage==JourneyStage::Complete)
        {
            e.question=forest ? U"六年後、長坂へ":bridge ? U"江東の使者を迎え、赤壁へ":U"第六章　赤壁の戦い・完";
            if(forest)
                e.lines={{-1,U"博望の林に、ふたたび草が生い茂った。劉備は三度、隆中の草庵を訪ね、一人の若者を迎える。",U"荊州・新野。"},
                    {3,U"孔明殿が広げた天下の地図。真っ先に目に入ったのは、逃げ道の細さだった。",U"南へ延びる道に、墨の染みが落ちた。"}};
            else if(bridge)
                e.lines={{-1,U"江夏に届いた江東からの使者。その名は魯粛。迎えた諸葛亮は、彼とともに長江を下った。",U"小舟が岸を離れる。"},
                    {3,j.won ? U"趙雲、次も右を任せていいか。お前が連れ帰った連中と一緒に。":U"右が手薄だ。江東の弓隊を借りられないか、頼んでみよう。",U"軍師は次の布陣を描き始めた。"}};
            else
                e.lines={{-1,U"建安十三年。赤壁を境に曹操は北へ退き、長江の南に二つの旗が残った。",U"夜が明ける。"},
                    {3,j.won ? U"勝った、と書くには一行で足りた。帰ってきた奴の名前は、何枚あっても足りやしない。":U"俺たちが届かなかった場所へ、仲間の舟が届いた。戦記には、そいつらの名から書こう。",U"軍師は新しい竹簡を手元へ引き寄せた。"}};
            return e;
        }
        if(j.stage!=JourneyStage::Preparation)
        {
            if(!j.won)
                e.lines={{0,forest ? U"追手を振り切れなかった。林に戻って、散った兵を探そう。":bridge ? U"列が途切れた。まだ、家族を捜している人がいる。":U"江東の火は見えた。だが、私たちの旗は届かなかった。",U"劉備は敗れた旗を畳んだ。"},
                         {3,U"……俺が伝える。帰らなかった連中の名を、俺が聞いてくる。",U"軍師は戦記に余白を残した。"}};
            else if(forest)
                e.lines={{2,j.battleReview.grand.openedOn ? U"敵の帰り道に先回りだと？　逃げてるのは俺たちだったろ！":U"夏侯惇の奴、俺たちの背中しか見ちゃいなかったな。",U"森から仲間が一人、また一人と戻ってくる。"},
                    {0,U"今日は逃げるふりで済んだ。いつか本当に逃げる日が来たら、君は誰を先に行かせる？",U"劉備は道端に落ちた子供の靴を拾った。"}};
            else if(bridge)
                e.lines={{2,U"……なあ。もう怒鳴らなくていいか。",U"槍の柄を握る張飛の手が、小さく震えている。"},
                    {3,U"ああ。ほら、あの子が手を振ってる。お前にだよ。",U"川向こうで小さな手が揺れた。"},
                    {0,U"趙雲も戻ったよ。今度は私たちが、江東の人々に手を貸す番だ。",U"江夏へ続く道に朝日が差す。"}};
            else
                e.lines={{1,U"曹操が退くぞ。追えば、まだ間に合う。",U"焼けた帆の向こうに北へ去る旗が見えた。"},
                    {3,U"待ってくれ。……あの小舟だ。火をつけた連中が、まだ川にいる！",U"炎の間で一本の櫂が上がった。"},
                    {0,U"博望で私が聞いたこと、覚えてるかい？　君の答えは、今のその手で分かったよ。",U"劉備は自分で縄を投げた。"},
                    {3,U"軍師になったら、天下を動かしてみたかった。……今は、この舟を岸まで動かしたい。",U"夜明けの長江。名もなき軍師の戦記は、赤壁の一頁を閉じる。"}};
            return e;
        }
        if(forest)
            e.lines={{2,U"おい、俺の旗をどこへやった！　これから夏侯惇と一戦だぞ！",U"空の旗竿が、朝霧に突き出している。"},
                {3,U"最後尾に持たせた。お前が逃げるのを見たら、あいつ、どうする？",U"主人公は林道の先に駒を伏せた。"},
                {2,U"そりゃ、腹抱えて追ってくるだろうよ。……おい、俺に逃げろってのか？",U"張飛がにやりと笑う。"},
                {1,U"では、笑い終える前に横から斬ろう。林の出口を取れば追手は引く。",U"関羽が森へ目をやる。"}};
        else if(bridge)
            e.lines={{0,U"馬を降りるよ。この子の足では、もう走れない。",U"遠くで蹄の音が重なる。"},
                {3,U"博望での問いに答えます。いちばん遅い人を、いちばん先に。",U"主人公は橋の西詰に立った。"},
                {2,U"だったら今度こそ俺の旗をよこせ。遠くからでも見えるようにな！",U"張飛が馬首を返す。"},
                {3,U"合図を二度送る。二つ目を聞いたら、必ずお前も渡れよ。",U"太鼓の前で、軍師はばちを握った。"}};
        else
            e.lines={{1,U"火船を出せば、敵は船ごと焼ける。だが……火をつけた者はどう戻る？",U"黄蓋は黙って小舟をもう一艘並べた。"},
                {3,U"桟橋を俺たちで取ろう。火を送る道と、迎えに行く道。二本あればいい。",U"周瑜が地図の上に指で線を引いた。"},
                {2,j.history[ChangbanMission].won ? U"趙雲の奴、長坂で助けた兵まで連れて来たぞ。今度は舟を出すってよ！":U"江東の弓隊が来たぞ。こいつら、舟の上でも足が揺れねえ！",U"右の船団に味方の旗が上がった。"},
                {0,U"桟橋を確保したら、黄蓋殿に合図を。北東の旗艦へ進む時は、私も一緒だ。",U"風が変わった。"}};
        return e;
    }
}
