#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyCampaign.hpp"
#include "JourneyPlanExample.hpp"
#include "JourneyPreludeOpening.hpp"

using namespace frontline;

FString ATacticalField::PatronLabel(bool Guest) const
{
    if(!State) return {};
    const auto& J=State->Journey;
    if(!J.SouthernCampaign() || J.stage!=JourneyStage::Preparation || Invitation(J.mission)==Patron::Liu) return {};
    const Patron P=Guest ? Invitation(J.mission):Patron::Liu;
    const int Trust=J.Affinity(P);
    const TCHAR* Site=J.mission==XiapiMission ? (Guest ? TEXT("北水門"):TEXT("西門")):
        J.mission==GuanduMission ? (Guest ? TEXT("烏巣救援 IF"):TEXT("糧道遮断")):
        J.mission==RunanMission ? (Guest ? TEXT("残兵救出"):TEXT("南峠")):(Guest ? TEXT("南桟橋"):TEXT("中央桟橋"));
    return FString::Printf(TEXT("%s %s　親密 %d/5　%s%s"),J.PatronNow()==P ? TEXT("◆"):TEXT("◇"),
        *JourneyText(PatronName(P)),Trust,Site,Trust>=2 ? TEXT("＋増援"):TEXT(""));
}

void ATacticalField::PickPatron(bool Guest)
{
    if(PatronLabel(Guest).IsEmpty() || IsPlaying()) return;
    auto& J=State->Journey;
    if(!J.ChoosePatron(Guest ? Invitation(J.mission):Patron::Liu)) return;
    State->Report=JourneyText(J.message);Refresh();
}

void ATacticalField::IssueJourney(ETacticalCommand Command)
{
    auto& J = State->Journey;
    const auto PreviousStage=J.stage;const int PreviousMission=J.mission;
    switch (Command)
    {
    case ETacticalCommand::JoinMainForce:
    case ETacticalCommand::ContinuePrelude:
        if(!(Command==ETacticalCommand::JoinMainForce ? J.JoinMainForce():J.ContinuePrelude())) return;
        State->BeforeBattle.reset();State->Orders.clear();State->ChainSignal.Cancel();State->Realtime.Reset();
        State->Selected=0;State->Target=3;State->Input=ETacticalInput::Select;
        break;
    case ETacticalCommand::AcceptSetback:
        if(!J.AcceptCampaignSetback()) return;
        State->BeforeBattle.reset();
        State->Orders.clear();State->ChainSignal.Cancel();State->Realtime.Reset();
        State->Input=ETacticalInput::Select;State->Selected=0;State->Target=3;
        break;
    case ETacticalCommand::Dialogue:
        if (++State->DialogueIndex >= 3) J.Meet();
        break;
    case ETacticalCommand::DifficultyStory:J.SelectDifficulty(JourneyDifficulty::Story);break;
    case ETacticalCommand::DifficultyStandard:J.SelectDifficulty(JourneyDifficulty::Standard);break;
    case ETacticalCommand::PlanExample:J.ApplyPlanExample();break;
    case ETacticalCommand::PlanAmbush: State->PreparationChoice = 0; break;
    case ETacticalCommand::PlanSupplies: State->PreparationChoice = 1; break;
    case ETacticalCommand::PromiseRoad: J.SelectPromise(JourneyPromise::OpenRoad); break;
    case ETacticalCommand::PromiseRescue: J.SelectPromise(JourneyPromise::EscortRefugees); break;
    case ETacticalCommand::RouteRoad:J.SelectConvoyRoute(JourneyConvoyRoute::Road);break;
    case ETacticalCommand::RouteSouthernWood:J.SelectConvoyRoute(JourneyConvoyRoute::SouthernWood);break;
    case ETacticalCommand::TalkLiu: State->Interlocutor = 0; break;
    case ETacticalCommand::TalkGuan: State->Interlocutor = 1; break;
    case ETacticalCommand::TalkZhang: State->Interlocutor = 2; break;
    case ETacticalCommand::StoryReplyPreserve: J.ChooseStoryReply(JourneyPledge::Preserve);break;
    case ETacticalCommand::StoryReplyCoordinate: J.ChooseStoryReply(JourneyPledge::Coordinate);break;
    case ETacticalCommand::CoalitionAdvance:
    case ETacticalCommand::CoalitionProtect:
        if(!J.ChooseCoalitionPlan(Command==ETacticalCommand::CoalitionAdvance ? CoalitionPlan::Advance:CoalitionPlan::Protect)) return;
        State->Orders.clear();State->Selected=0;State->Target=3;State->Input=ETacticalInput::Select;
        break;
    case ETacticalCommand::LuoyangGate:
    case ETacticalCommand::LuoyangDepot:
        if(!J.ChooseLuoyangPlan(Command==ETacticalCommand::LuoyangGate ? LuoyangPlan::SouthGate:LuoyangPlan::WesternDepot)) return;
        State->BeforeBattle.reset();
        State->Orders.clear();State->Selected=0;State->Target=3;State->Input=ETacticalInput::Select;
        break;
    case ETacticalCommand::Reinforce: J.Reinforce(); break;
    case ETacticalCommand::Deploy:
    {
        const int Supporter=RetryDefenseSupporter(J);
        CheckpointJourney(true);
        State->BeforeBattle = std::make_unique<StrategistJourney>(J);
        if(!J.Prepare(State->PreparationChoice, J.enemyPolicy)) { Refresh();return; }
        State->bFirstReplyRevealed=false;
        State->RetryDefenseAid={};
        State->Realtime.Reset();State->bRealtimeInBattle=bRealtimeCommand;
        State->bRealtimeStepping=false;State->bRealtimeChainRequested=false;State->bRealtimePauseAfterPlayback=false;
        State->ChainSignal.Cancel();State->BattleWatch.Reset();State->bWatchPending=State->bWatchPauseAfterPlayback=false;
        if(bRealtimeCommand) State->Realtime.ApplyAssignments(J);
        int ManualOfficer=0,FreeCount=0;
        if(J.campaignFlow && bRealtimeCommand)
            for(int Id=0;Id<3;++Id) if(J.assignments[Id].duty==JourneyDuty::None) { ManualOfficer=Id;++FreeCount; }
        State->Orders.clear();
        State->Selected=Supporter>=0 ? Supporter:FreeCount==1 ? ManualOfficer:0;
        State->OpeningOfficer=Supporter>=0 || FreeCount==1 ? State->Selected:J.mission==2 ? 0:2;
        State->OpeningRevision=J.world.revision;
        State->Target=3;
        State->Input = ETacticalInput::Select; State->bConfirmEndTurn = false;
        break;
    }
    case ETacticalCommand::Retry:
        if(!J.RetryAtCouncil(*State->BeforeBattle)) return;
        State->bFirstReplyRevealed=false;
        State->RetryDefenseAid={};
        if(!bLegacyJourney) J.UpgradeCampaignAtCouncil();
        State->Orders.clear(); State->Selected = 0; State->Target = 3;
        State->Input = ETacticalInput::Select; State->bConfirmEndTurn = false;
        State->Report = PlanExample(J).remembersDefenseRetry ? TEXT("出陣前の兵と物資へ戻しました。手を使い切った守備役の反省から、今回は援護へ回す配置案を確認できます。地図で比べてから採用できます。"):
            J.retryRelief ? TEXT("出陣前の兵と物資へ戻しました。前回の交代を参考に、配置の提案を確認できます。信頼や戦果は持ち越しません。"):
            TEXT("戦い直前の軍議へ戻りました。前回の出陣費用と損耗を戻し、準備方針を見直せます。");
        Refresh(); return;
    default: return;
    }
    const bool AffordableDefault=J.stage==JourneyStage::Preparation &&
        (PreviousStage!=JourneyStage::Preparation || PreviousMission!=J.mission) &&
        State->PreparationChoice==1 && !J.CanPrepare(1) && J.CanPrepare(0);
    if(AffordableDefault) State->PreparationChoice=0;
    State->Report = JourneyText(J.message);
    if(AffordableDefault) State->Report+=TEXT(" 基本の出陣を選択した。予備糧付きの策は物資が不足しているが、このまま出陣できる。");
    Refresh();
    if(Command==ETacticalCommand::StoryReplyPreserve || Command==ETacticalCommand::StoryReplyCoordinate ||
        Command==ETacticalCommand::LuoyangGate || Command==ETacticalCommand::LuoyangDepot) CheckpointJourney(true);
}

void ATacticalField::BuildJourneyPresentation()
{
    const auto& J = State->Journey;
    auto& P = State->HUD.Journey;
    P = {};
    P.bCampaignFlow=J.campaignFlow;
    const auto Beat=CampaignBeat(J);P.CampaignPhase=JourneyText(Beat.phase);P.CampaignChange=JourneyText(Beat.change);P.CampaignNext=JourneyText(Beat.next);P.CampaignStanding=JourneyText(Beat.standing);
    P.CampaignCarryover=ReadCampaignCarryover();
    if(J.CanAcceptCampaignSetback())
        P.SetbackLabel=J.stage==JourneyStage::Preparation ? TEXT("出陣を見合わせて物語へ"):TEXT("この結果を引き受けて物語へ");
    P.bStoryDifficulty=J.difficulty==JourneyDifficulty::Story;P.DifficultyName=JourneyText(DifficultyName(J.difficulty));
    const auto Settings=CombatSettings(J.difficulty);
    P.DifficultyDetail=FString::Printf(TEXT("敵の初期兵力%d％ ／ 期限＋%d指揮 ／ 軍議で変更可"),Settings.enemyPercent,Settings.extraCycles);
    P.bVisible = J.stage != JourneyStage::Battle;
    if (!P.bVisible) return;
    P.bPreparation = J.stage == JourneyStage::Preparation;
    P.bDebrief = J.stage == JourneyStage::Debrief;
    P.bComplete = J.stage == JourneyStage::Complete;
    P.Context = J.SouthernCampaign() ? TEXT("下邳から赤壁まで。烏巣救援は史実IF。軍師の介入、会話、部隊配置と作戦は創作です。"):J.HasXuzhou() ? TEXT("194年・劉備と田楷の徐州救援が背景。二つの橋、包囲の辻、武将の配置・会話・主人公の関与は創作です。"):
        J.mission==YellowTurbanMission ? TEXT("184年・黄巾の乱。広宗郊外での義勇軍の作戦、会話、主人公の関与は創作です。"):
        J.mission==LuoyangMission ? TEXT("191年・孫堅の洛陽入りを背景に、義勇軍の二つの任務と会話を創作しています。"):
        J.HasSunJian() ? TEXT("191年・陽人。孫堅の戦いを背景に、義勇軍の参加と局地戦を創作しています。"):
        J.mission==CoalitionMission ? (J.HasCoalitionBattle() ? TEXT("190年・汴水。史実では曹操が徐栄に敗戦。義勇軍の従軍と戦果はIFです。"):TEXT("190年・反董卓連合。酸棗西での義勇軍の任務は創作です。")):
        TEXT("184年・黄巾の乱を背景とする序章。局地戦・会話・主人公の関与は創作です。");
    const auto& Camp = J.world.cities[0];
    P.Resources = FString::Printf(TEXT("野営地  兵 %d    兵糧 %d    軍資金 %d    信頼 %d"), Camp.troops, Camp.food, Camp.gold, J.trust);
    P.Relationships = FString::Printf(TEXT("共同任務の絆  劉備―関羽 %d / 劉備―張飛 %d / 関羽―張飛 %d"), J.world.Affinity(0, 1), J.world.Affinity(0, 2), J.world.Affinity(1, 2));
    if (J.stage == JourneyStage::Encounter)
    {
        const TCHAR* Names[] = {TEXT("劉備"), TEXT("関羽"), TEXT("張飛")};
        const TCHAR* Lines[] = {
            TEXT("峠で、仲間とはぐれたのか。……その腕で、ここまで来たんだな。\n私たちにも兵は少ない。だが、君を一人で戻すつもりはない。まず、道の話を聞かせてくれ。"),
            TEXT("仇を追う気持ちは捨てろとは言わぬ。だが、次に兵を預かるなら、帰す道も決めておけ。\nお前が見た峠を、地図に描け。今度は私も読む。"),
            TEXT("乱世を終わらせたい、か。でけえ話だな！\nなら、一人で全部背負うなよ。前に出る役は俺がやる。お前は、いつ行けばいいか教えてくれ！")};
        const int Index = FMath::Clamp(State->DialogueIndex, 0, 2);
        P.Heading = TEXT("序章  ―  名もなき軍師"); P.Speaker = Names[Index]; P.Dialogue = Lines[Index]; P.Portrait = Index;
        P.PrimaryLabel = Index < 2 ? TEXT("話を聞く  /  Enter") : TEXT("軍議へ進む  /  Enter");
        if(CanChooseFirstRoad())
        {
            const TCHAR* RoadLines[]={
                TEXT("君の故郷を、今は取り戻せない。だが、あの車には間に合う。追手は私たちに任せて、先の道を読んでくれ。"),
                TEXT("林で待とう。敵を誘い、私を動かす合図を出せ。伏せただけでは勝てぬ。……今度は、私もお前の策を読む。"),
                TEXT("出口へ走るなら、兄者の背中は俺が守る！ 敵を引き離す役は任せろ。軍師、俺をどこへぶつける？")};
            P.Heading=TEXT("序章 ― 最初の采配、誰に託す？");P.Dialogue=RoadLines[Index];
            P.PrimaryLabel=Index<2 ? TEXT("もう少し話を聞く / Enter"):TEXT("皆と相談して決める / Enter");
            // Preview the same preparation rules as adoption, on a copy only.
            auto Candidate=std::make_unique<StrategistJourney>(J);Candidate->Meet();
            for(int Choice=0;Choice<2;++Choice)
            {
                const auto& Plan=PreludeOpening(Choice);auto& Road=P.FirstRoads[Choice];
                Road.Title=JourneyText(Plan.name);Road.Description=JourneyText(Plan.roles);
                Road.Tradeoff=JourneyText(Plan.caution);
                Road.bAffordable=Candidate->CanPrepare(Choice);
                if(!Road.bAffordable)Road.Shortage=TEXT("今はこの準備ができません。皆と相談して調整できます。");
            }
        }
        P.Outcome = TEXT("故郷を失い、独断の復讐にも敗れた若者。道と荷を見てきた知恵を、今度は仲間と使う。誰を信じて策を託すか、その始まりの一戦。");
    }
    else if (P.bPreparation)
    {
        P.Heading = TEXT("軍議  ―  出陣の段取り");
        P.Speaker = State->PreparationChoice == 0 ? TEXT("関羽") : TEXT("劉備");
        P.Portrait = State->PreparationChoice == 0 ? 1 : 0;
        P.Dialogue = State->PreparationChoice == 0
            ? TEXT("伏兵の準備は私が担おう。敵を森林の隣へ引き込めれば、混乱から突破へつなげられる。ただし敵の接近や斥候には注意が要る。")
            : TEXT("長く戦うなら兵糧を厚くしよう。士気も高まるが、野営地の蓄えは減る。伏兵を使うなら、戦場で関羽に準備を命じてほしい。");
        if(J.campaignFlow) P.Dialogue=State->PreparationChoice==0 ? TEXT("関羽を近くの森林へ先に入れ、伏兵を仕込む。地図で指定した場所が２歩以内なら、そこから始められる。動くか、待って誘うかは開戦後に決める。"):
            TEXT("予備糧は配らず取っておこう。戦法の後、必要な時に君の合図で全軍へ回す。戦闘中の「全軍へ補給」で、主力の糧と士気を一度だけ立て直せるよ。");
        P.PrimaryLabel = TEXT("作戦書を確認  /  Enter");
        P.Outcome = FString::Printf(TEXT("期限 %d指揮 / %s"), J.TurnBudget(), *JourneyText(J.Definition().briefing));
        P.bChoosePromise = J.mission == 0; P.bRescue = J.IsRescue();
        P.PromiseText = J.IsRescue() ? TEXT("季安の避難車を東の出口まで護送。護衛600と兵糧900を追加で確保する。先鋒を崩しても護送は終わらない。")
            : TEXT("先鋒を崩すか出口を確保し、退路を開く。避難車を最後まで護送する約束はしない。追加の護衛と兵糧は使わない。");
        if (J.IsRescue()) P.Outcome = FString::Printf(TEXT("期限%d指揮 / 季安の避難車を出口へ。敵将を倒すより、車の進路と護衛の配置が目的になる。"),J.TurnBudget());
        if (J.mission > 0)
            P.Outcome = FString::Printf(TEXT("前戦の帰還兵 %d・損失 %dを引き継いでいます。\n%s"), J.survivors, J.casualties, *P.Outcome);
        BuildPreparationPresentation();
    }
    else if (P.bDebrief)
    {
        P.Heading = J.won ? TEXT("戦後  ―  采配の帰結") : J.withdrawn ? TEXT("撤収  ―  残した兵と、残った約束") : TEXT("敗北  ―  次に変える一手");
        P.Speaker = TEXT("劉備"); P.Portrait = 0;
        P.PrimaryLabel = J.won ? TEXT("戦果を引き継いで次へ  /  Enter") : TEXT("軍議に戻って再挑戦  /  Enter");
        if (!J.won) P.Dialogue = TEXT("ここで責め合っても、退路は開かれない。敵を追うべき時と、目的を守るべき時を見直そう。次は、何を変えて臨む？");
        else if (J.casualties * 4 > J.deployed + J.convoyEscort)
            P.Dialogue = TEXT("道はつながった。だが、戻らなかった者も多い。この勝利の代償を、次の出陣に生かしてほしい。残った兵と糧を頼みに、もう一度策を練ろう。");
        else if (J.bestChain >= 3) P.Dialogue = TEXT("君の一策で、三人の働きが一つにつながった。民だけでなく、兵も多く帰ってきた。その采配を、次の任務でも頼りにしている。");
        else P.Dialogue = TEXT("大切なのは、敵を倒し尽くすことではなく、守るべきものを守ることだ。君が開いた道を、次の任務へつなごう。");
        P.Outcome = FString::Printf(TEXT("%s\n帰還兵 %d / 損失 %d / 最大連鎖 %d / 信頼 %d"), *JourneyText(J.message), J.survivors, J.casualties, J.bestChain, J.trust);
        if (J.Definition().kind == JourneyObjective::Escort) P.Outcome += FString::Printf(TEXT("\n持ち帰った積荷 %d"), J.recoveredCargo);
        for(int I=0;I<3;++I) if(J.assignments[I].duty!=JourneyDuty::None)
            P.Outcome+=TEXT("\n")+JourneyText(J.world.generals[I].name)+TEXT("：")+JourneyText(J.AssignmentStatus(I));
        P.Outcome += J.won ? TEXT("\n生存兵と残りの兵糧は野営地へ精算済み。共に生還した武将の絆が深まる。") : TEXT("\n再挑戦では今回の出陣直前の状態へ戻り、準備を選び直せます。");
    }
    else if (P.bComplete)
    {
        P.Heading = TEXT("序章  ―  三つの策を越えて"); P.Speaker = TEXT("劉備"); P.Portrait = 0;
        P.Dialogue = TEXT("退路を開き、糧を届け、烽火を守り抜いた。君はもう、我らとともに戦った軍師だ。乱世の道は続く。これまでの采配を、忘れずにいてほしい。");
        P.Outcome = FString::Printf(TEXT("序章の３任務を達成。信頼 %d\n仕官先の選択と、この先の歴史戦役は今後の実装です。"), J.trust);
        if(J.CanBeginYellowTurban()) P.PrimaryLabel=TEXT("第一章　黄巾の乱へ ／ Enter");
        else P.PrimaryLabel=TEXT("序章を最初から");
    }
    for (int Index = 0; Index < int(J.history.size()); ++Index)
        if (J.history[Index].completed)
            P.History += J.history[Index].review.resolution==JourneyResolution::JoinedMainForce ?
                FString::Printf(TEXT("第%d戦: 別働任務を本隊へ引き継ぎ（未出陣）\n"),Index+1):J.history[Index].review.resolution==JourneyResolution::Unfought ?
                FString::Printf(TEXT("第%d戦: 出陣見合わせ\n"),Index+1):
                FString::Printf(TEXT("第%d戦: %s / 帰還 %d / 損失 %d\n"), Index + 1,
                J.history[Index].rescued ? TEXT("季安の避難車を護送") : J.history[Index].won ? TEXT("任務達成") : J.history[Index].withdrawn ? TEXT("任務中止・撤収") : TEXT("未達"),
                J.history[Index].survivors, J.history[Index].casualties);
    BuildOfficerConversation();
    BuildOpeningPresentation();
    BuildStoryPresentation();
    BuildEpisodePresentation();
    if(!P.CoalitionEpisode.Lines.IsEmpty())
    {
        const CoalitionPlan Plans[]={CoalitionPlan::Advance,CoalitionPlan::Protect};
        for(int Index=0;Index<2;++Index)
            P.CoalitionChoices[Index]=FString::Printf(TEXT("%d　%s\n%s"),Index+1,
                J.coalitionBattleCampaign ? (Index==0 ? TEXT("曹操と対岸を押す"):TEXT("張邈の援軍を救い、連合軍を連れ帰す")):*JourneyText(CoalitionPlanName(Plans[Index])),
                *JourneyText((J.coalitionBattleCampaign ? CoalitionGrandMission(Plans[Index]):CampaignMissionDefinition(CoalitionMission,false,Plans[Index])).objective));
    }
    if(P.bComplete && J.campaignFlow)
    {
        if(J.mission==YellowTurbanMission) P.Heading=TEXT("第一章 完  ―  黄巾の乱");
        if(J.mission==CoalitionMission) P.Heading=J.HasCoalitionBattle() ? TEXT("第二章  ―  汴水の会戦の記録"):TEXT("第二章  ―  酸棗の初戦の記録");
        if(J.CanBeginYangren()) P.PrimaryLabel=TEXT("陽人の戦いへ ／ Enter");
        if(J.CanChooseLuoyangPlan(LuoyangPlan::SouthGate))
        {
            P.Heading=TEXT("第二章  ―  焼けた洛陽へ");
            P.PrimaryLabel=TEXT("孫堅と次の役目を決める");
            P.LuoyangChoices[0]=TEXT("1　南門を開く\n正面から門前を取り、孫堅本隊を通す");
            P.LuoyangChoices[1]=J.CanChooseLuoyangPlan(LuoyangPlan::WesternDepot) ?
                FString::Printf(TEXT("2　西の荷駄隊を捕らえる\n逃げ道に先回りし、護衛を崩す ／ 捕獲で兵糧＋%d"),WesternDepotFood):
                FString::Printf(TEXT("西の荷駄隊　孫堅の信頼 %d / %d\n陽人で南道を開くか、呂布を抑えると選べる"),J.SunJianTrust(),SunJianFlankTrust);
        }
        if(J.mission==LuoyangMission) {P.Heading=TEXT("第二章 完  ―  反董卓連合");if(J.CanBeginXuzhou()) P.PrimaryLabel=TEXT("第三章 徐州救援へ ／ Enter");}
        if(J.HasXuzhou()) {P.Heading=TEXT("第三章 完  ―  徐州救援");P.PrimaryLabel=TEXT("第四章 下邳へ ／ Enter");}
        if(J.SouthernCampaign())
        {
            P.Heading=JourneyText(J.MissionName());
            P.PrimaryLabel=J.mission==XiapiMission ? TEXT("第五章 官渡へ ／ Enter"):J.mission==GuanduMission ? TEXT("第六章 汝南へ ／ Enter"):
                J.mission==RunanMission ? TEXT("第七章 博望坡へ ／ Enter"):J.mission==BowangMission ? TEXT("第八章 長坂へ ／ Enter"):J.mission==ChangbanMission ? TEXT("第九章 赤壁へ ／ Enter"):TEXT("赤壁の戦いの記録");
        }
        if(!J.won && J.mission<YellowTurbanMission-1)
        {
            P.Heading=P.CampaignPhase;
            P.PrimaryLabel=J.mission==0 ? TEXT("河港の軍議へ / Enter"):TEXT("烽火の軍議へ / Enter");
        }
        P.Dialogue=P.CampaignChange;
        P.Outcome=P.CampaignNext;
    }
    if(J.campaignFlow && P.bPreparation)
    {
        P.PrimaryLabel=TEXT("作戦書へ進む ／ Enter");P.Outcome=P.CampaignChange+TEXT("\n")+P.CampaignNext;
        if(J.mission==1) P.Dialogue=TEXT("今回は河港への急襲。指揮所を占領して官軍の共同作戦へ進む。車の護送はしない。");
    }
    if(J.campaignFlow && P.bDebrief)
    {
        P.Heading=J.won ? TEXT("戦役が動いた ／ 次の局面へ"):TEXT("再挑戦 ／ 次に変える一手");
        P.Dialogue=P.CampaignChange;P.Outcome=P.CampaignNext+TEXT("\n")+P.ReviewFacts;
        if(P.bNeedsReply) P.ReplyPrompt=TEXT("次戦の方針を会話で決める。返答は次戦の方針・約束につながり、実行結果で関係が分かれる。選ばず進むこともできる。");
        P.bFirstReplyHidden=J.shortPrelude && J.mission==0 && P.bNeedsReply && !State->bFirstReplyRevealed;
        if(J.shortPrelude && J.mission==0 && P.bNeedsReply)
            P.ReplyPrompt=TEXT("劉備「君の合図に、皆が応えてくれたね。次の戦いで、何を大事にしたい？」\n約束は選ばず先へ進んでもよい。選んだ場合は、次の実戦の結果で関係が変わる。");
        P.PrimaryLabel=J.won ? (J.mission==2 ? TEXT("正式な軍師として、序章の終幕へ"):
            J.mission==YellowTurbanMission ? TEXT("黄巾の乱の結末へ ／ Enter"):
            J.mission==CoalitionMission ? TEXT("初戦の記録へ ／ Enter"):
            J.HasSunJian() ? TEXT("孫堅と次の役目を決める ／ Enter"):
            J.mission==LuoyangMission ? TEXT("反董卓連合の結末へ ／ Enter"):TEXT("次の戦役へ進む ／ Enter")):TEXT("軍議へ戻って再挑戦");
    }
    P.CampaignRoad=JourneyText(J.CampaignRoad());P.bShortPrelude=J.shortPrelude;
    if(J.SouthernCampaign() && P.bDebrief && J.won) P.PrimaryLabel=TEXT("戦いの結末へ ／ Enter");
    if(J.HasXuzhou() && P.bDebrief && J.won) P.PrimaryLabel=TEXT("徐州救援の終幕へ ／ Enter");
    if(P.bDebrief && J.won && J.HasCoalitionBattle()) P.PrimaryLabel=TEXT("汴水の戦果を記録する ／ Enter");
    if(J.shortPrelude && J.CanJoinMainForce()) P.PrimaryLabel=TEXT("第一章 黄巾の本戦へ ／ Enter");
}
