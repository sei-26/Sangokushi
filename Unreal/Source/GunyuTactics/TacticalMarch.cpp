#include "TacticalTrial.h"
#include "TacticalState.h"
using namespace frontline;

void ATacticalField::AppendWaypointAt(int Tile)
{
    if (!bRealtimeCommand || IsPlaying() || State->Journey.stage!=JourneyStage::Battle) return;
    State->Realtime.paused=true;State->bRealtimeStepping=false;
    const bool Added=State->Realtime.AppendWaypoint(State->Journey,State->Selected,Tile);
    State->Report=Added ? TEXT("行軍地点を追加。最大４地点を順番に通る。Vで到着後の指示を設定できる。") :
        TEXT("地点を追加できません。最大４地点・連続した同一地点は禁止。川・都市を避け、伏兵予定の到着地は森林を選ぼう。");
    if (Added) State->Input=ETacticalInput::Select;
    Refresh();
}
void ATacticalField::IssueMarchPlan(ETacticalCommand Command)
{
    auto& RT=State->Realtime;RT.paused=true;State->bRealtimeStepping=false;
    if (Command==ETacticalCommand::RealtimeUndoWaypoint)
    {
        RT.UndoWaypoint(State->Selected);
        State->Report=TEXT("最後の行軍地点を取り消した。到着後は待機に戻る。残る地点がなければ行軍を解除。");
    }
    else
    {
        const auto Current=RT.orders[State->Selected].arrival;
        const auto Next=Current==JourneyArrival::Wait ? JourneyArrival::Hold : Current==JourneyArrival::Hold ? JourneyArrival::Ambush : JourneyArrival::Wait;
        if (!RT.SetArrival(State->Journey,State->Selected,Next)) RT.SetArrival(State->Journey,State->Selected,JourneyArrival::Wait);
        State->Report=TEXT("到着後の指示を変更。固守・伏兵準備は移動の余力を使い、到着の次の更新から行う。連鎖が成立する場合は発動を優先する。");
    }
    Refresh();
}
void ATacticalField::BuildMarchPresentation()
{
    auto& H=State->HUD;H.ArrivalLabel=TEXT("行軍先の指定なし");
    if (!bRealtimeCommand || !H.bBattle) return;
    // SyncRealtime has already traced the observed route for each order, including every waypoint.
    for(int Id=0;Id<H.Officers.Num();++Id)
    {
        auto& Officer=H.Officers[Id];
        const auto& Command=State->Realtime.orders[Id];
        if(!Officer.bLiving || Command.kind!=JourneyDirective::March) continue;
        const auto& Read=State->OrderReads[Id];
        auto& M=Officer.March;
        M.Destination=Command.waypoints.empty() ? Command.destination:Command.waypoints.back();
        M.Steps=FMath::Max(0,int(Read.route.size())-1);
        M.bComplete=Read.complete && Read.status!=JourneyRouteStatus::NoRoute;
        M.Arrival=Command.arrival==JourneyArrival::Hold ? TEXT("固守"):Command.arrival==JourneyArrival::Ambush ? TEXT("伏兵準備"):TEXT("待機");
        M.Badge=M.bComplete ? FString::Printf(TEXT("%dマス → %s"),M.Steps,*M.Arrival):
            FString(M.Steps>0 ? TEXT("途中で停止"):TEXT("進路なし"));
        const FString Place=M.Destination==H.GoalTile ? H.GoalLabel:M.Destination==H.SecondGoalTile ? H.SecondGoalLabel:
            FString::Printf(TEXT("地点 (%d, %d)"),M.Destination%Width,M.Destination/Width);
        Officer.Duty+=TEXT("\n行軍先　")+Place+TEXT(" ／ 到着後に")+M.Arrival;
        if(!M.bComplete) Officer.Duty+=TEXT("\n目的地までの経路が未確定です。");
    }
    const auto& RT=State->Realtime;const auto& Order=RT.orders[State->Selected];
    if (Order.kind!=JourneyDirective::March)
    {
        const bool Guarded=State->Journey.guarding[State->Selected],Hidden=State->Journey.chain.concealed[State->Selected];
        H.MarchSummary=Order.kind==JourneyDirective::Hold ? (Guarded ? TEXT("固守中。右クリックで新しい行軍先を指定できます。"):TEXT("固守の指示あり。まだ守りを固めていません。")) :
            Order.kind==JourneyDirective::Ambush ? (Hidden ? TEXT("潜伏中。戦法の指示を待っています。"):TEXT("伏兵の準備を指示。地形・移動の余力・敵の接近で成否が決まります。")) :
            TEXT("行軍指示なし。右クリックで目的地、Shift＋右クリックで経由地を追加。");
        if (Order.kind==JourneyDirective::Hold) H.ArrivalLabel=Guarded ? TEXT("固守中"):TEXT("固守待ち");
        if (Order.kind==JourneyDirective::Ambush) H.ArrivalLabel=Hidden ? TEXT("潜伏中"):TEXT("伏兵準備待ち");
        return;
    }
    const auto& M=H.Officers[State->Selected].March;
    if(M.Destination<0) return;
    for(int Tile:State->OrderReads[State->Selected].route) H.MarchRoute.Add(Tile);
    const int Last=int(Order.waypoints.size());
    H.MarchSummary=M.bComplete ? FString::Printf(TEXT("あと%dマス。最後の地点に着いたら%s。"),M.Steps,*M.Arrival):
        FString(M.Steps>0 ? TEXT("途中までしか進めません。経由地と目的地を確認してください。"):TEXT("次の地点へ進めません。目的地か経由地を変更してください。"));
    H.ArrivalLabel=TEXT("到着後：")+M.Arrival;
    for(int Index=0;Index<=Last;++Index)
    {
        FMarchPointPresentation Point;Point.Tile=Index==0 ? Order.destination:Order.waypoints[Index-1];
        const auto TileTerrain=State->Journey.world.tiles[Point.Tile].terrain;
        const TCHAR* Name=TileTerrain==Terrain::Forest ? TEXT("森林") : TileTerrain==Terrain::Mountain ? TEXT("山地") : TileTerrain==Terrain::Bridge ? TEXT("橋") : TEXT("平地");
        Point.Label=FString::Printf(TEXT("%d　%s　%s (%d, %d)"),Index+1,Index==Last ? TEXT("目的地"):TEXT("経由地"),Name,Point.Tile%Width,Point.Tile/Width);
        if(Point.Tile==H.GoalTile) Point.Label+=TEXT("　")+H.GoalLabel;
        else if(Point.Tile==H.SecondGoalTile) Point.Label+=TEXT("　")+H.SecondGoalLabel;
        H.MarchPoints.Add(MoveTemp(Point));
    }
}
