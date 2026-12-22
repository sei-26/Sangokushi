#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyBattlefield.hpp"
#include "JourneyCouncilStage.hpp"

void ATacticalField::BuildPreparationMap()
{
    using namespace frontline;
    const auto& J=State->Journey;auto& Map=State->HUD.Journey.Map;
    Map={};Map.Name=JourneyText(BattlefieldDefinition(J.Battlefield()).name);
    Map.Objective=(J.IsRescue() ? FString(TEXT("季安の車を出口へ送り届ける")):JourneyText(J.ObjectiveBrief()))+FString::Printf(TEXT(" ／ 期限%d指揮"),J.TurnBudget());
    const auto Brief=BuildCouncilBattleBrief(J);
    if(Brief.title)
        for(const auto& Assignment:Brief.roles)
            Map.CouncilRoles.Add({Assignment.tile,JourneyText(Assignment.title),JourneyText(Assignment.advice)});
    for(int Y=1;Y<StrategistJourney::Rows-1;++Y) for(int X=1;X<StrategistJourney::Columns-1;++X)
    {
        const int Tile=Campaign::At(X,Y);
        Map.Cells.Add({Tile,uint8(J.PlanningTerrain(Tile))});
    }
    const auto Starts=J.PreparationPositions(State->PreparationChoice);
    for(int I=0;I<3;++I) Map.Starts.Add({Starts[I],I});
    if(J.HasConvoy())
    {
        Map.Starts.Add({J.ConvoyPath().front(),-1});
        for(int Tile:J.ConvoyPath()) Map.ConvoyRoute.Add(Tile);
    }
    for(int I=0;I<3;++I)
        Map.Duties.Add({J.assignments[I].tile,I,int(J.assignments[I].duty),JourneyText(J.AssignmentStatus(I))});
    Map.Blocked={Campaign::At(2,J.mission==2 ? 6:10),Campaign::At(14,3)};
    Map.bChooseRoute=J.IsRescue();Map.bSouthern=J.convoyRoute==JourneyConvoyRoute::SouthernWood;
    auto Add=[&](int Tile,const TCHAR* Name,const FString& Description,std::initializer_list<FString> Hints)
    { FPlanningSite Site;Site.Tile=Tile;Site.Name=Name;Site.Description=Description;for(const auto& H:Hints) Site.Hints.Add(H);Map.Sites.Add(MoveTemp(Site)); };
    if(J.SouthernCampaign())
    {
        Add(J.goal,J.mission==XiapiMission ? (J.PatronNow()==Patron::Cao ? TEXT("北の水門"):TEXT("西門")):
            J.mission==GuanduMission ? (J.PatronNow()==Patron::Yuan ? TEXT("烏巣"):TEXT("曹軍の糧道")):
            J.mission==RunanMission ? (J.PatronNow()==Patron::Yuan ? TEXT("北の谷"):TEXT("南の峠")):
            J.mission==BowangMission ? TEXT("林道の出口"):J.mission==ChangbanMission ? TEXT("当陽橋"):TEXT("火船の桟橋"),JourneyText(J.Definition().briefing),{});
        if(J.mission==ChibiMission) Add(J.Definition().secondGoal,TEXT("旗艦"),TEXT("火計の後に確保する"),{});
    }
    else if(J.HasXuzhou())
    {
        Add(XuzhouPass,TEXT("包囲の辻"),TEXT("安全を確保して一隊を置く。占領後も田楷の本隊が郯城へ着くまで保持する。"),{});
        Add(XuzhouArrival,TEXT("郯城への援軍到着点"),TEXT("田楷の本隊が入る場所。このマスと東へ続く進路を空ける。曹操本陣の撃破は不要。"),{});
        Add(Campaign::At(8,5),TEXT("北の林橋"),TEXT("西岸の林で関羽の伏兵を仕込み、敵を引きつける道。橋の東は平地。誰を一番に渡すかは自由で、実際の渡河は戦後にも残る。"),{});
        Add(Campaign::At(8,9),TEXT("南の渡し"),TEXT("西岸の平地で隊を合わせ、北へ敵を引く間に辻へ向かう道。橋を渡す隊と、入城時に旗を持つ隊を考えよう。一方の橋だけでも任務は果たせる。"),{});
        Add(Campaign::At(4,7),TEXT("田楷の援軍"),TEXT("辻が開くと郯城へ進む。壊滅させず、最後まで城へ届ける。"),{});
    }
    else if(J.HasCoalitionBattle())
    {
        const bool Retreat=J.coalitionPlan==CoalitionPlan::Protect;
        Add(J.Definition().goal,Retreat ? TEXT("西岸の帰還地点"):TEXT("曹操と合流する前陣"),JourneyText(J.ObjectiveBrief()),{});
        Add(Campaign::At(10,5),TEXT("曹操の先行隊"),TEXT("曹操は対岸で戦っている。壊滅する前に合流するか、援軍の包囲を開いて一緒に帰す。"),{});
        Add(Campaign::At(9,9),TEXT("張邈の援軍"),TEXT("南の包囲隊を崩して、生きた援軍の隣へ主力を届ける。救出では援軍を先に橋へ通す。"),{});
        Add(Campaign::At(7,4),TEXT("北橋"),TEXT("曹操の前陣へ向かう渡河点。橋の先へ進める隊と、南へ回す隊を分けて考える。"),
            {TEXT("曹操と攻めるなら、渡った先の合流点まで一隊を通そう。"),TEXT("橋の上で止まるな。味方が続く道を空けよ。"),TEXT("北と南、俺たちがどっちを開くか決めようぜ！")});
        Add(CoalitionBridge,TEXT("南橋"),Retreat ? TEXT("救援後は援軍が先、曹操が続く帰路。主力は西岸の帰還地点を確保し、橋の西の出口を空ける。"):
            TEXT("南の援軍へ向かう渡河点。攻勢でも包囲を崩して援軍へ届けば、生還兵が次戦を支える。"),
            {Retreat ? TEXT("救援しただけでは終わらない。二隊を通し、西岸を確保しよう。残敵掃討は要らない。"):TEXT("前陣への合流と、南の救援。誰にどちらを任せるか考えよう。"),
             TEXT("帰路を味方で塞ぐな。橋を抜けた一つ先で支えよ。"),TEXT("援軍が先か。なら、渡る間の敵は俺が引き受ける！")});
    }
    else if(J.Definition().kind==JourneyObjective::HoldPositions)
    {
        for(int I=0;I<2;++I)
            Add(I==0 ? J.Definition().goal:J.Definition().secondGoal,I==0 ? TEXT("北の烽火"):TEXT("南の烽火"),
                FString::Printf(TEXT("両方を同時に%d指揮守る。固守は兵500・士気40以上で、隣接敵１隊まで耐えられる。"),J.RequiredHoldTurns()),
                {TEXT("片方だけ守っても役目は果たせない。残る隊を先に決めよう。"),TEXT("救援に出るなら、元いた場所の守りも確かめよ。"),TEXT("呼ばれりゃ走るぜ。でも両方を空っぽにするなよ！")});
    }
    else if(J.HasYangrenStrategy())
    {
        Add(J.Definition().goal,TEXT("義勇軍が守る辻"),TEXT("主力一隊が安全に確保する地点。孫堅の合流点は南隣。合流で終わらず、騎兵反撃を退けるまで辻を守る。敵本陣の掃討は不要。"),
            {TEXT("辻を守る隊と、孫堅の行く手を開く隊を分けよう。"),TEXT("合流点を味方で塞ぐな。旗を残すのはこちらの辻だ。"),TEXT("孫堅殿が着いてからが勝負か。反撃を受ける隊も残そうぜ！")});
        Add(YangrenRally,TEXT("空けておく合流点"),TEXT("南道から孫堅本隊が到着する場所。主力は北隣の辻を守り、このマスと孫堅の前路を空ける。"),
            {TEXT("森で先鋒を崩して呼ぶか、一緒に押すかは開戦後に選ぼう。"),TEXT("近くの敵と混乱は本隊の足を止める。南道を見よ。"),TEXT("俺が前を開く。合流する場所まで塞がねえようにな！")});
        Add(Campaign::At(8,7),TEXT("先鋒を迎える森"),TEXT("先鋒の騎兵を受け止める森林。森で先鋒を崩す方針では、その成果を待って孫堅が前進する。反撃隊の位置を示す場所ではない。"),
            {TEXT("森で引き受ける隊と、辻へ向かう隊を決めておこう。"),TEXT("騎兵を平地で追うな。地形を使って戦法をつなげ。"),TEXT("森へ引くのか、孫堅殿と押すのか。開戦で合図をくれ！")});
        Add(SunJianStart(J.HasCoalitionGuide()),TEXT("孫堅隊の出陣位置"),J.HasCoalitionGuide() ?
            TEXT("張邈の案内で前から出陣する。街道は南の合流点へ続く。"):TEXT("孫堅本隊は南の街道から進む。反撃の時も生きて守り抜く隊。"),{});
    }
    else if(J.HasSunJian())
    {
        Add(J.Definition().goal,TEXT("陽人の辻"),TEXT("一隊を入れ、隣接する敵を退けて確保する。"),
            {TEXT("孫堅が来るまで旗を残そう。"),TEXT("北の林から呂布を引きつける。"),TEXT("南の敵は俺が引き受けるぞ！")});
        Add(YangrenRally,TEXT("孫堅の合流地点"),TEXT("孫堅隊は南から自動で進む。合流地点に味方の隊を置かず、進路を空けておく。"),{});
        Add(SunJianStart(J.HasCoalitionGuide()),TEXT("孫堅隊の出陣位置"),
            J.HasCoalitionGuide() ? TEXT("張邈の案内で峠の手前から出陣する。"):TEXT("孫堅隊は南の街道を進む。"),{});
    }
    else if(J.mission==CoalitionMission)
        Add(J.Definition().goal,TEXT("董卓軍の前哨"),TEXT("北橋を渡り、隣接する敵を退けて一隊を入れる。"),
            {TEXT("先行隊へ合図を送れる場所だ。"),TEXT("前哨の守備を引き離そう。"),TEXT("俺を通す橋を決めてくれ！")});
    else if(J.HasGrandStrategy())
    {
        Add(J.Definition().goal,TEXT("維持する前陣"),TEXT("中央橋か南渡しから主力を通して安全に確保する。占領だけでは終わらず、本隊と合流して敵本陣を崩すまで前陣を残す。"),
            {TEXT("旗を立てる隊と、本隊を通す隊を分けよう。"),TEXT("前陣の確保を残し、北の救援にも道をつなぐ。"),TEXT("前陣を取って終わりじゃねえ。本陣まで一緒に押すぞ！")});
        Add(GrandLeftAnchor,TEXT("北で耐える左翼"),TEXT("北陣を撃破するか捕捉中に士気25以下へ崩し、生きた左翼の隣、または左翼が北の林付近にいる間に林道へ主力を届けると救援。勝利時の生還が次戦の支援に残る。"),
            {TEXT("本隊を北へ回しても、救援には私たちの一隊が要る。"),TEXT("北陣を崩すだけでなく、生きた左翼へ届こう。"),TEXT("中央を押すなら、北へ回る隊を残すか決めようぜ。")});
        Add(GrandNorthPass,TEXT("北の林道"),TEXT("川の北を回る救援路。本隊もここへ向かうが、本隊が着くだけでは救援成功にならない。主力の一隊で左翼へ道をつなぐ。"),{});
        Add(Campaign::At(8,8),TEXT("中央橋"),TEXT("本隊の中央強行軍が通る橋。主力を橋の先へ通し、橋と出口で味方を詰まらせない。"),{});
        Add(Campaign::At(8,11),TEXT("南渡し"),TEXT("南から前陣の側面へ回る渡河点。中央の混雑を避けて通る隊を決めよう。"),{});
    }
    else if(J.mission==YellowTurbanMission)
    {
        Add(J.Definition().goal,TEXT("黄巾の前陣"),TEXT("ここへ迫ると黄巾の南翼が街道へ向かう。敵が戻る前に前陣を取れば、官軍がその先へ進む。占領で決着。"),
            {TEXT("占領したら、追う隊にも戻る合図を。"),TEXT("南翼が出たら正面の守りが薄くなる。"),TEXT("敵の旗が動いた時が攻め時だ！")});
        Add(GuangzongRoad,TEXT("民の街道"),TEXT("南翼が向かったら、近くの敵を退けて一隊を置く。民が避難し、次戦で脇道を案内してくれる。"),
            {TEXT("ここにいる民にも、退く場所が要る。"),TEXT("攻める隊と別に、街道に届く一隊を残す。"),TEXT("先に前陣を取れば、残った民を助ける間もなく決着だ。")});
    }
    else if(J.HasDepotInterception())
    {
        Add(DepotColumnStart,TEXT("荷駄隊の出発地点"),TEXT("敵は２指揮に１マス、まっすぐ東へ進む。先回りして道を塞ごう。"),{});
        Add(DepotEscape,TEXT("東の撤収口"),TEXT("荷駄隊がここに着く前に、車の１マス東を塞ぎ、護衛を混乱させるか３マス以上引き離す。"),{});
        for(int Tile=DepotColumnStart;Tile<=DepotEscape;++Tile) Map.ConvoyRoute.Add(Tile);
    }
    else if(J.mission==LuoyangMission)
    {
        const bool West=J.luoyangPlan==LuoyangPlan::WesternDepot;
        Add(J.Definition().goal,West ? TEXT("西の荷駄陣"):TEXT("洛陽の南門前"),
            West ? TEXT("隣接敵を退けて一隊を入れる。勝利すると兵糧1,000を野営地に加える。"):
                TEXT("隣接敵を退けて一隊を入れる。孫堅本隊は義勇軍の合図を待つ。"),
            {TEXT("最後に入る隊を残しておこう。"),TEXT("敵を左右どちらかへ引き離せ。"),TEXT("陣を取ったら、深追いはやめるぜ。")});
        if(West)
            Add(J.Definition().positions[1],TEXT("孫堅の斥候が通した林"),TEXT("関羽の出陣地点。荷駄陣の近くへ出られるので、隣接する前に伏兵を仕込もう。"),{});
    }
    else if(J.Definition().kind==JourneyObjective::CaptureCamp)
        Add(J.Definition().goal,TEXT("河港の指揮所"),TEXT("一隊を入れ、隣接する敵を退けて安全に占領すると決着。全滅させたり護送車を待ったりする必要はない。"),
            {TEXT("ここを取れば、本隊が動ける。追撃する隊と占領する隊を決めよう。"),TEXT("斬った数で終わる戦いではない。最後にここへ入るのは誰だ。"),TEXT("橋は俺が抜く！ その後、旗を立てる奴も呼んどけよ！")});
    else
        Add(J.IsRescue() ? Campaign::At(12,11):J.Definition().goal,J.mission==1 ? TEXT("糧車の搬入先"):J.HasConvoy() ? TEXT("護送の出口"):TEXT("退路の出口"),
            J.HasConvoy() ? TEXT("車がここへ着くまで護送は続く。味方で出口を塞がず、敵を寄せつけない配置を考える。"):
                TEXT("安全に確保するか、先鋒を崩して道を開く。撃破だけに頼らない勝ち方も考えられる。"),
            {TEXT("最後に誰がここを空けるかまで、決めておこう。"),TEXT("追撃と任務の達成は同じではない。出口への道を残せ。"),TEXT("突っ込んだ後に戻る役も要るんだな。合図を頼むぜ！")});
    if(J.mission==CoalitionMission && !J.legacyBattlefield)
    {
        const auto& Support=J.GuangzongSupport();
        if(Support.swift)
            Add(Starts[2],TEXT("鄒靖の援兵"),TEXT("広宗で前陣をすばやく取った。援兵が後ろを支え、張飛隊はここから前に出られる。"),{});
        if(Support.roadOfficer>=0)
            Add(Starts[1],TEXT("地元の案内"),TEXT("広宗で助けた人の案内がある。関羽隊はここから脇道を使える。"),{});
    }
    int Bridge=0;
    for(const auto& Cell:Map.Cells)
        if(Cell.Terrain==uint8(Terrain::Bridge) && !J.HasCoalitionBattle() && !J.HasGrandStrategy())
        {
            const bool Defense=J.Definition().kind==JourneyObjective::HoldPositions;
            const TCHAR* Name=Defense ? (Bridge==0 ? TEXT("西の橋"):TEXT("東の橋")) : (Bridge==0 ? TEXT("北橋"):TEXT("南橋"));
            Add(Cell.Tile,Name,Defense ? TEXT("川の両岸へ援護を送る道。橋に留まる隊と、通り抜ける隊が重ならないように考える。"):
                J.mission==CoalitionMission ? (Bridge==0 ? TEXT("前哨に近い渡河点。占領する隊を通す。"):TEXT("反撃隊の正面に出る渡河点。北橋へ向かう隊を援護できる。")):
                J.Definition().kind==JourneyObjective::CaptureCamp ? TEXT("河港へ攻め入る渡河点。北から回るか、南から突破するか。渡河後に指揮所へ向かう隊を決める。"):
                Bridge==0 ? TEXT("護送路とは別の渡河点。北へ回す隊と、車の側に残す隊を分けて考えられる。"):
                    TEXT("糧車の通る橋。味方が止まっていても車は進めない。渡った後の配置まで考える。"),
                {Defense ? TEXT("橋へ全員を集めると、烽火の守りが空く。分担しよう。"):
                    J.HasConvoy() ? TEXT("車が渡るまで、誰が道を空けるか考えよう。"):
                    TEXT("先に渡る隊と、指揮所へ旗を立てる隊を決めよう。橋の出口も空けておこう。"),
                 TEXT("橋の先を見よ。渡り始める時と、退く時の道も要る。"),
                 TEXT("狭い所は一隊ずつだ。行く順番を決めようぜ！")});
            ++Bridge;
        }
    if(J.mission==0 || (J.mission==YellowTurbanMission && !J.HasGrandStrategy()))
    {
        Add(J.Definition().positions[1],TEXT("伏兵の森"),J.campaignFlow ? FString(TEXT("関羽の通常出陣位置。先遣伏兵なら、ここから陸路２歩以内の森へ開戦前に入れる。関羽を選び、森林と伏兵を指定しよう。")):FString(TEXT("関羽の出陣位置。森林で伏兵を準備し、敵を近づける配置を考える。敵が動かない場合の手も残す。")),
            {TEXT("敵の目を引くなら、戻る場所も残しておきたい。"),TEXT("森で備える。敵が寄らぬ時の手も考えておけ。"),TEXT("敵が崩れたら俺だ。飛び出す道は空けとけよ！")});
        if(J.IsRescue())
            Add(Campaign::At(9,12),TEXT("南の林道"),TEXT("街道を避ける護送路。案内料120と、１区間多くかかる時間を比べて選ぶ。"),
                {TEXT("遠回りでも、最後まで送り届ける道を選ぼう。"),TEXT("余分な一指揮が要る。糧と、前路の守りを確かめよ。"),TEXT("林道を行くなら、車の前を空ける役も忘れるなよ！")});
    }
}
