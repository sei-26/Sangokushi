#include "JourneyCampaign.hpp"
#include "StrategistJourney.hpp"
#include "JourneyStrategyLegacy.hpp"
namespace frontline
{
    void StrategistJourney::ResetCampaign() { Reset();campaignFlow=true; }
    bool StrategistJourney::UpgradeCampaignAtCouncil()
    { if(stage!=JourneyStage::Preparation) return false;campaignFlow=true;return true; }
    bool StrategistJourney::CanAcceptCampaignSetback() const
    {
        if(!campaignFlow) return false;
        if(stage==JourneyStage::Debrief) return !won && history[mission].completed;
        if(stage!=JourneyStage::Preparation || world.cities.empty()) return false;
        const auto& camp=world.cities[0];
        // The cheaper ordinary sortie is always available for zero gold.
        // A paid alternate route or an editable order should not qualify as a resource shortage.
        const auto cost=PreparationCosts(0);
        return camp.food<cost.TotalFood() || camp.troops<cost.MinimumTroops();
    }
    bool StrategistJourney::AcceptCampaignSetback()
    {
        if(!CanAcceptCampaignSetback()) return false;
        if(stage==JourneyStage::Preparation)
        {
            won=withdrawn=false;
            deployed=casualties=survivors=bestChain=convoyEscort=recoveredCargo=reserveFood=0;
            battleReview={};battleReview.resolution=JourneyResolution::Unfought;
            lastChain={};
            world.armies.clear();chain.Reset(world);
            for(auto& side:intelligence) side.Reset(world);
            auto& result=history[mission];result={};
            result.completed=result.campaignFlow=true;result.difficulty=difficulty;
            result.review=battleReview;result.route=convoyRoute;
        }
        stage=JourneyStage::Complete;
        retryRelief.reset();retryDefense.reset();
        Report(battleReview.resolution==JourneyResolution::Unfought ?
            U"義勇軍は出陣を見合わせた。残った兵と物資を抱え、戦役の報せを待つ。":
            U"任務を果たせなかった結果を引き受ける。帰った兵と残った物資で、次の局面へ向かう。");
        return true;
    }
    bool StrategistJourney::MusterCampaignSupport()
    {
        auto& camp=world.cities[0];
        const auto cost=PreparationCosts(0);
        if(camp.food>=cost.TotalFood() && camp.troops>=cost.MinimumTroops()) return false;
        camp.food=std::max(camp.food,cost.TotalFood());
        camp.troops=std::max(camp.troops,cost.MinimumTroops()+1200);
        ++world.revision;
        return true;
    }
    bool StrategistJourney::CanChooseCoalitionPlan() const
    {
        const auto& yellowTurban=history[YellowTurbanMission];
        return campaignFlow && stage==JourneyStage::Complete && mission==YellowTurbanMission &&
            yellowTurban.completed && coalitionPlan==CoalitionPlan::None;
    }
    bool StrategistJourney::ChooseCoalitionPlan(CoalitionPlan plan)
    {
        if(!CanChooseCoalitionPlan() || (plan!=CoalitionPlan::Advance && plan!=CoalitionPlan::Protect)) return false;
        coalitionPlan=plan;
        mission=CoalitionMission;
        legacyBattlefield=false;
        stage=JourneyStage::Preparation;
        turn=1;
        enemyPolicy=1;
        goal=Definition().goal;
        assignments={};
        battleReview={};
        convoyRoute=JourneyConvoyRoute::Road;
        reinforced=false;
        retryRelief.reset();
        retryDefense.reset();
        const bool muster=MusterCampaignSupport();
        const auto& support=GuangzongSupport();
        Report(std::u32string(CoalitionPlanName(plan))+U"。酸棗で出陣の軍議を開いた。"+
            (muster ? std::u32string(U" 連合から最低限の兵と兵糧が届いた。"):U"")+
            (support.swift ? std::u32string(U" 鄒靖の援兵が陣を支え、張飛隊は前から出られる。"):U"")+
            (support.roadOfficer>=0 ? std::u32string(U" 広宗で助けた人の案内で、関羽隊は脇道から出られる。"):U""));
        const auto& previous=history[YellowTurbanMission];
        const auto& grand=previous.review.grand;
        if(previous.won && grand.relievedOn && grand.leftReturned>0)
            Report(std::u32string(U"広宗で生還した左翼の兵から激励が届いた。")+
                world.generals[grand.reliefOfficer].name+U"隊は案内を受けて先行配置、出陣士気＋10（上限100）。北でつないだ道を、兵たちは覚えている。");
        else if(EarnedGuangzongDispatch(*this))
            Report(U"広宗の中央突破を聞いた官軍の伝令が、曹操の旗をつなぐ役を引き受けた。次の出陣では、既存の後陣が前から同行し、通常の鼓舞で支える。");
        return true;
    }
    int StrategistJourney::SunJianTrust() const
    {
        const auto& result=history[YangrenMission];
        const auto& battle=result.review.grand.yangren;
        return result.review.yangren.TrustGain(result.completed && result.won)+
            (result.won && battle.active && battle.repelledOn && battle.mainReturned>=3500 ? 2:0);
    }
    bool StrategistJourney::CanChooseLuoyangPlan(LuoyangPlan plan) const
    {
        return campaignFlow && stage==JourneyStage::Complete && HasSunJian() &&
            history[YangrenMission].completed &&
            (plan==LuoyangPlan::SouthGate || (plan==LuoyangPlan::WesternDepot && SunJianTrust()>=SunJianFlankTrust));
    }
    bool StrategistJourney::ChooseLuoyangPlan(LuoyangPlan plan)
    {
        if(!CanChooseLuoyangPlan(plan)) return false;
        luoyangPlan=plan;
        mission=LuoyangMission;
        stage=JourneyStage::Preparation;
        turn=1;
        enemyPolicy=1;
        goal=Definition().goal;
        assignments={};
        convoyRoute=JourneyConvoyRoute::Road;
        battleReview={};
        legacyBattlefield=false;
        reinforced=false;
        retryRelief.reset();
        retryDefense.reset();
        world.day+=7; // Transition without a free resource tick.
        const bool supplied=MusterCampaignSupport();
        Report(std::u32string(LuoyangPlanName(plan))+U"。孫堅と別れ、受け持つ道へ向かった。"+
            (supplied ? U" 連合の兵站から、基本の出陣に必要な兵と糧を受け取った。":U""));
        return true;
    }
    std::u32string StrategistJourney::ObjectiveBrief() const
    {
        if(SouthernCampaign() || HasXuzhou()) return Definition().objective;
        if(HasCoalitionBattle()) return Definition().objective;
        if(HasYangrenStrategy()) return U"孫堅本隊と合流し、辻を守って呂布の騎兵反撃を退ける";
        if(PlansGrandBattle()) return HasSunJian() ? U"陽人の辻を開き、孫堅本隊を合流させ、董卓軍本陣を撃破する":
            U"前陣を突破して官軍本隊に総攻撃の合図を送り、黄巾軍本陣を撃破する";
        if(campaignFlow && mission==2) return RequiredHoldTurns()==2 ? U"両翼の烽火を２指揮維持し、本隊の包囲を完成させる":U"両翼の烽火を３指揮維持し、本隊の包囲を完成させる";
        return Definition().objective;
    }
    JourneyCampaignBeat CampaignBeat(const StrategistJourney& j)
    {
        JourneyCampaignBeat b;
        if(!j.campaignFlow) return b;
        if(j.SouthernCampaign()) {
            const bool done=j.stage==JourneyStage::Complete || j.stage==JourneyStage::Debrief;
            return {j.MissionName(),done ? j.message:std::u32string(j.Definition().briefing),
                done ? (j.mission==XiapiMission ? U"曹操と袂を分かち、官渡へ":j.mission==GuanduMission ? U"敗残兵の待つ汝南へ":j.mission==RunanMission ? U"荊州に身を寄せ、博望坡へ":j.mission==ChibiMission ? U"赤壁の戦いを戦記に残す":j.mission==BowangMission ? U"荊州を離れ、長坂へ":U"孫権と手を結び、赤壁へ"):j.ObjectiveProgress(),U"劉備軍の軍師"};
        }
        if(j.HasXuzhou())
        {
            if(j.stage==JourneyStage::Preparation) return {U"第三章 ／ 徐州救援",U"田楷と劉備は陶謙の救援に向かう。対する曹操は、汴水で共に戦った相手。",
                U"北の林橋か南の渡しから包囲の辻を開き、援軍を郯城へ通す。敵本陣の撃破は不要。",U"徐州へ旗を届ける軍師"};
            if(j.stage==JourneyStage::Battle) return {U"第三章 ／ 徐州救援",j.Definition().briefing,j.ObjectiveProgress(),U"徐州へ旗を届ける軍師"};
            return {U"第三章 ／ 徐州救援",j.won ? U"包囲の辻を開き、田楷の援軍を郯城へ届けた。":U"援路をつなぎ切れなかった。帰った兵と、果たせなかった役目を記録する。",
                j.stage==JourneyStage::Complete ? U"呂布に徐州を奪われ、曹操とともに下邳へ。":U"城へ届いた旗と払った代償を振り返り、第三章の終幕へ。",U"徐州へ旗を届ける軍師"};
        }
        if(j.shortPrelude && j.CanJoinMainForce())
            return {U"序章 ／ 本隊へ",j.won ? U"義勇軍の最初の采配を、官軍の大きな戦いへつなぐ。":U"義勇軍の損失と未達の結果を抱え、官軍本隊へ向かう。",
                U"皇甫嵩の軍へ合流し、広宗の大合戦へ。道中の別働任務は、選んで遊ぶこともできる。",U"英傑と歩む軍師"};
        if((j.stage==JourneyStage::Complete || j.stage==JourneyStage::Debrief) && !j.won)
        {
            const char32_t* Next[]={
                U"数日後、義勇軍は河港の作戦に加わる。",
                U"官軍は別の道で進み、義勇軍には決戦の両翼を守る役が回る。",
                U"官軍の戦いは広宗へ。義勇軍は鄒靖の指揮下に入る。",
                U"黄巾の乱は転機を迎え、やがて洛陽の政変が諸侯を動かす。",
                U"連合は別の戦線でも動いている。陽人へ向かい、孫堅と合流する。",
                U"孫堅は兵を立て直し、董卓が退いた洛陽へ向かう。",
                U"孫堅本隊は機を見て洛陽に入った。反董卓連合編はここで結末を迎える。"};
            const bool Unfought=j.battleReview.resolution==JourneyResolution::Unfought;
            return {Unfought ? U"出陣見合わせ":j.withdrawn ? U"撤収の記録":U"任務未達",
                Unfought ? U"義勇軍は兵と糧を立て直すため陣に残った。":
                    j.withdrawn ? U"義勇軍は撤収した。帰った兵と残りの物資で次に備える。":
                    U"義勇軍は任務を果たせなかった。受けた損失と仲間の記憶が残る。",
                j.stage==JourneyStage::Debrief ? U"軍議からやり直すか、この結果を引き受けて物語を進める。":Next[j.mission],
                U"義勇軍と歩む軍師"};
        }
        const bool finished=j.stage==JourneyStage::Debrief && j.won;
        if(j.mission==LuoyangMission)
        {
            if(j.stage==JourneyStage::Complete) return {U"第二章 完 ／ 次は徐州へ",U"孫堅は洛陽へ。連合はほどけ、劉備は北の公孫瓚・田楷のもとへ向かう。",
                U"194年、陶謙の救援要請が届く。第三章「徐州救援」では、かつての味方・曹操と対峙する。",U"劉備と歩む軍師"};
            const bool west=j.luoyangPlan==LuoyangPlan::WesternDepot;
            const auto* role=LuoyangPlanName(j.luoyangPlan);
            if(finished || j.stage==JourneyStage::Complete)
                return {U"第二章 ／ 洛陽へ",j.depotInterception ? U"退く荷駄隊を捕らえ、兵糧1,000を持ち帰った。":
                    west ? U"西の荷駄陣を押さえ、兵糧1,000を持ち帰った。":U"南門前を確保し、孫堅が都へ向かう道をつないだ。",
                    U"孫堅は焼けた都に入り、荒らされた陵墓の修復にあたる。",role};
            if(j.stage==JourneyStage::Debrief)
                return {U"第二章 ／ 洛陽へ",j.depotInterception ? U"荷駄隊から兵糧を回収できなかった。":
                    west ? U"荷駄陣は押さえられなかった。":U"南門前を確保できなかった。",
                    j.depotInterception ? U"軍議へ戻り、先回りする隊と護衛を崩す隊を決め直す。":
                        U"軍議へ戻り、敵を引き受ける隊と最後に旗を立てる隊を決め直す。",role};
            return {U"第二章 ／ 洛陽へ",j.Definition().briefing,west ?
                U"孫堅の斥候が林道を案内する。車の１マス東を塞ぎ、護衛の隊列を崩す。":
                U"義勇軍が先に南門前を確保する。孫堅本隊は道が開いたあとに入る。",role};
        }
        if(j.HasSunJian())
        {
            if(finished || j.stage==JourneyStage::Complete)
                return {U"第二章 ／ 陽人の戦い",U"陽人で孫堅と合流し、董卓軍の南の戦線を破った。",
                    U"焼けた洛陽を前に、孫堅と次の役目を決める。",U"孫堅と共闘する軍師"};
            if(j.stage==JourneyStage::Debrief)
                return {U"第二章 ／ 陽人の戦い",U"陽人の辻と孫堅隊の合流を果たせなかった。",U"軍議へ戻り、平地で騎兵を受ける位置と南への援護を見直す。",U"孫堅と共闘する軍師"};
            return {U"第二章 ／ 陽人の戦い",j.Definition().briefing,j.coalitionPlan==CoalitionPlan::Advance ?
                U"曹操の斥候が北の抜け道を教えた。関羽を林の奥から出せる。":
                    j.HasCoalitionGuide() ? U"張邈の案内人が南道を通した。孫堅は合流地点に近い位置から出る。":
                    U"孫堅は南の街道から進む。北の辻と、南から来る隊の行く手を見よう。",U"孫堅と共闘する軍師"};
        }
        if(j.mission==CoalitionMission)
        {
            if(j.HasCoalitionBattle()) return {U"第二章 ／ 汴水の会戦",j.won ?
                (j.coalitionPlan==CoalitionPlan::Protect ? U"曹操と張邈の援軍を西岸へ連れ帰った。":U"曹操と対岸に旗を並べ、徐栄軍の攻勢を崩した。"):
                j.Definition().briefing,j.HasCoalitionGuide() ? U"次の局面は陽人。救って生還させた援軍の道案内が、孫堅との合流を支える。":
                    U"次の局面は陽人。孫堅軍との合流へ向かう。",j.coalitionPlan==CoalitionPlan::Protect ? U"援軍と曹操の救出":U"曹操との共同攻勢"};
            const bool protect=j.coalitionPlan==CoalitionPlan::Protect;
            const auto* plan=CoalitionPlanName(j.coalitionPlan);
            if(j.stage==JourneyStage::Complete || finished)
                return {U"第二章 ／ 酸棗の初戦",protect ? U"両方の烽火が残り、張邈の使者と街道沿いの人々が通れた。":
                    U"董卓軍の前哨が落ち、曹操の先行隊が北橋を通れるようになった。",U"次の局面：陽人へ向かい、孫堅と合流する。",plan};
            if(j.stage==JourneyStage::Debrief)
                return {U"第二章 ／ 酸棗の初戦",protect ? U"街道を守り切れなかった。":U"前哨を取れなかった。",
                    U"出陣前の軍議に戻り、配置を練り直す。",plan};
            return {U"第二章 ／ 酸棗の初戦",j.Definition().briefing,j.Definition().objective,plan};
        }
        if(j.mission==YellowTurbanMission)
        {
            if(j.HasGrandStrategy())
            {
                if(j.stage==JourneyStage::Debrief && !j.won)
                    return {U"第一章 ／ 広宗の会戦",U"広宗の決着をつける前に、義勇軍は戦線を支え切れなかった。",
                        U"軍議から立て直すか、敗戦の結果を引き受けて歴史の先へ進む。",U"皇甫嵩本隊と共闘する軍師"};
                if(finished || j.stage==JourneyStage::Complete)
                {
                    const auto& g=j.history[YellowTurbanMission].review.grand;
                    const bool saved=g.relievedOn>0 && g.leftReturned>0 && g.reliefOfficer>=0;
                    return {U"第一章 完 ／ 黄巾の乱",saved ?
                        U"広宗の本陣を破り、包囲されていた左翼も生還させた。義勇軍の采配が官軍の勝利を支えた。":
                        U"広宗の本陣を破り、官軍の攻勢を勝利へつないだ。黄巾の乱は大きな転機を迎える。",
                        saved ? U"次は反董卓連合。救った左翼の案内で、救援を担った武将の先行配置と士気＋10を得る。":
                            U"次は反董卓連合。洛陽の政変で再び諸侯が集い、曹操と汴水の会戦へ向かう。",
                        U"官軍の決戦を動かした軍師"};
                }
                return {U"第一章 ／ 広宗の会戦",U"皇甫嵩本隊と呼吸を合わせ、張角軍の本陣を攻める。",
                    U"北道から左翼を救うか、中央橋の前陣を急いで本隊を通すか。主力の行き先で戦線が変わる。",
                    U"皇甫嵩本隊と共闘する軍師"};
            }
            if(j.stage==JourneyStage::Complete)
                return {U"第一章 完 ／ 黄巾の乱",U"広宗と下曲陽で張角の一族が率いた蜂起は大きく崩れた。",U"第二章「反董卓連合」へ。洛陽の政変が諸侯を動かす。",U"義勇軍の軍師"};
            if(j.stage==JourneyStage::Debrief && !j.won)
                return {U"第一章 ／ 黄巾の乱",U"広宗の前陣は落ちなかった。",U"直前の軍議へ戻り、どの隊を先に通すか決め直す。",U"鄒靖に従う義勇軍"};
            return {U"第一章 ／ 黄巾の乱",finished ? U"黄巾の前陣を奪い、官軍が前へ出る道を開いた。":U"鄒靖の軍に従い、広宗の前陣を攻める。",finished ?
                U"広宗と下曲陽の戦いを経て、黄巾の乱は大きな転機を迎える。":U"前陣に迫って南翼を動かし、官軍の先行と街道の避難を見極める。",U"鄒靖に従う義勇軍"};
        }
        if(j.stage==JourneyStage::Complete)
            return {U"序章 完 ／ 義勇軍の軍師へ",j.history[0].won && j.history[1].won ? U"民の退路、河港、決戦の両翼。三つの采配が、一人の軍師の実績になった。":U"任された戦いを越え、主人公は義勇軍の正式な軍師として迎えられた。",U"第一章「黄巾の乱」へ。鄒靖の軍に従い、広宗へ向かう。",U"義勇軍の正式な軍師"};
        if(j.mission==0)
        {
            b.phase=U"第一幕 ／ 民の退路から、義勇軍へ";
            b.change=finished ? (j.history[0].rescued ? U"避難車が到着し、生き延びた季安たちが後方を支える。主人公は一戦の作戦を任される。":U"退路が開き、義勇軍が集結。主人公は次の一戦の作戦を任される。"):
                U"黄巾の乱で道を失った民と出会う。退路を作る初陣。";
            b.next=U"次の局面：数日後、河港を急襲。敵の指揮所を奪い、官軍への合流路を開く。";
            if(finished && j.history[0].story.reply==JourneyPledge::Preserve) b.next+=U" 返答に従い、北橋へ回る配置で出陣する。";
            if(finished && j.history[0].story.reply==JourneyPledge::Coordinate) b.next+=U" 返答に従い、南橋で連鎖突破を狙う配置で出陣する。";
            b.standing=finished ? U"一戦の作戦を任される軍師":U"民と出会った、名もない若者";
        }
        else if(j.mission==1)
        {
            b.phase=U"第二幕 ／ 数日後、河港から戦役の主戦線へ";
            b.change=finished ? U"河港を奪取して敵の連絡路を断った。義勇軍は官軍の共同作戦に加わり、主人公は決戦の一方面を任される。":
                j.history[0].won ? U"初陣の働きが認められ、今度は攻める一戦を任される。橋を越え、敵の指揮所へ。":
                U"義勇軍は態勢を立て直し、官軍の河港作戦に加わる。橋を越え、敵の指揮所へ。";
            b.next=U"次の局面：戦役は数週間先の決戦へ。二つの烽火を守り、本隊の包囲を完成させる。";
            if(finished && j.history[1].review.port.JointCapture())
                b.next+=U" 河港でつないだ合図により、守る時間は二指揮に短縮される。";
            b.standing=finished ? U"共同作戦の一方面を預かる軍師":U"河港急襲の作戦責任者";
        }
        else
        {
            b.phase=U"第三幕 ／ 数週間後、本隊の決戦を支える";
            b.change=finished ? U"両翼の烽火をそろえ、本隊の包囲が完成した。主人公は劉備から正式に軍師として迎えられる。":
                (j.history[1].won ? U"河港の制圧を足場に決戦へ進んだ。左右の守備を分担し、本隊の攻撃が決まる時間を作る。":
                    U"官軍は別の道で決戦へ進んだ。左右の守備を分担し、本隊の攻撃が決まる時間を作る。");
            b.next=U"この戦いの先：義勇軍の軍師として迎えられ、黄巾の前陣を攻める役目が待つ。";
            b.standing=finished ? U"義勇軍の正式な軍師":U"決戦の両翼を預かる軍師";
        }
        if(j.mission==1)
        {
            if(j.CurrentPledge()==JourneyPledge::Preserve) b.change+=U" 初陣後の返答で兵を守ると決め、北橋へ回る出陣配置を選んだ。";
            else if(j.CurrentPledge()==JourneyPledge::Coordinate) b.change+=U" 初陣後に皆をつなぐと約束し、南橋からの連鎖突破を狙う配置を選んだ。";
        }
        if(finished && j.history[j.mission].story.pledge!=JourneyPledge::None)
            b.change+=j.history[j.mission].story.pledgeKept ? U" 出陣前の約束も果たし、武将たちの信頼に応えた。":U" だが出陣前の約束は果たしていない。勝利とは別に、その代償が武将との会話に残る。";
        if(j.mission==1 && j.history[0].rescued)
            b.change+=U" 季安たちの先導が急襲を支え、河港戦の期限に２指揮の余裕が生まれた。";
        if(j.mission==2 && j.RequiredHoldTurns()==2)
            b.change+=j.history[1].review.port.JointCapture() ?
                U" 河港で道を開く隊と旗を立てる隊をつないだ合図が本隊に伝わり、守る時間は３指揮から２指揮へ短縮された。":
                U" 前戦での二隊連鎖をもとに本隊との合図が整い、包囲完成までの保持が３指揮から２指揮へ短縮された。";
        if(j.stage==JourneyStage::Debrief && !j.won)
        { b.change=U"任務はまだ達成していない。戦役の先へ進まず、直前の軍議から立て直せる。";b.next=U"次の一手：配置と準備を見直し、同じ戦役へ再挑戦。"; }
        return b;
    }
}
