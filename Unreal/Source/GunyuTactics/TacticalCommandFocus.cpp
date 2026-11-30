#include "TacticalTrial.h"
#include "TacticalState.h"
#include "JourneyLuoyangGate.hpp"
#include "JourneyBattleChoices.hpp"
#include "JourneyCampaignSupport.hpp"
#include "JourneyStrategicResponse.hpp"
#include "JourneyStrategyLegacy.hpp"
using namespace frontline;
void ATacticalField::BuildCommandFocus()
{
    auto& H=State->HUD;const auto& J=State->Journey;
    if(J.stage!=JourneyStage::Battle || IsPlaying()) return;
    if(J.turn==1)
    {
        if(HasBianshuiSupport(J)) H.ArrivalMemory=TEXT("汴水で帰した兵が、南の援護隊に加わっている。");
        else if(HasGuangzongVeterans(J)) H.ArrivalMemory=TEXT("広宗で救った兵が、救援した武将のそばから出陣。");
        else if(HasGuangzongDispatch(J)) H.ArrivalMemory=TEXT("広宗の中央突破を受け、伝令隊が曹操へ同行。通常の鼓舞で支える。");
        else if(HasLuoyangColumn(J)) H.ArrivalMemory=FString::Printf(TEXT("陽人から進んだ孫堅本隊 %d兵が、開門の合図を待つ。"),J.world.armies[5].troops);
    }
    const bool Free=State->Input==ETacticalInput::Select && State->Orders.empty() && !State->ChainSignal.Armed() &&
        !State->bRealtimeChainRequested && !State->bRealtimeStepping;
    auto Add=[&](int Kind,int Army,int Tile,FString Title,FString Detail)
    {
        FTacticalPresentation::FCommandFocus F;F.Kind=Kind;F.Army=Army;F.Tile=Tile;F.Title=MoveTemp(Title);F.Detail=MoveTemp(Detail);
        F.Mission=J.mission;F.Turn=J.turn;F.Revision=J.world.revision;F.bCanUse=Free;H.CommandFocus.Add(MoveTemp(F));
    };
    int Enemy=-1;
    auto Known=[&](int A) { const auto* C=J.intelligence[0].Find(A);return C && C->current && C->observed.troops>0; };
    if(J.HasYangrenStrategy() && J.battleReview.grand.yangren.counterOn && !J.YangrenCounterRepelled() && Known(8)) Enemy=8;
    else if(J.HasYangrenStrategy() && !J.YangrenFirstChargeBroken() && Known(3)) Enemy=3;
    else for(const auto& C:J.intelligence[0].contacts) if(C.current && C.observed.troops>0 && C.observed.tile==H.MissionFocusTile) { Enemy=C.id;break; }
    if(Enemy>=0)
    {
        const auto& C=*J.intelligence[0].Find(Enemy);
        Add(0,Enemy,C.observed.tile,Enemy==8 && J.HasYangrenStrategy() ? TEXT("反撃隊へ指揮する"):TEXT("役目の敵へ指揮する"),
            JourneyText(J.world.generals[C.observed.general].name)+TEXT("を選んで停止。戦法の予約や発動は自分の合図で。"));
    }
    else if(J.HasYangrenStrategy() && J.battleReview.grand.yangren.counterOn && !J.YangrenCounterRepelled())
        Add(3,-1,J.world.armies[5].tile,TEXT("反撃を探す"),TEXT("反撃隊は未捕捉。本隊付近を見て、敵の接近を確認しよう。視界外の実位置は不明。"));
    if((J.HasSunJian() || J.HasGrandBattle() || HasLuoyangColumn(J)) && TacticChain::Living(J.world,5))
        Add(1,5,J.world.armies[5].tile,TEXT("本隊を支える"),TEXT("本隊と近くの味方を見る。敵の追撃に全員を使うか、一隊を護衛に残すかを選ぼう。"));
    if(HasLuoyangColumn(J) && J.world.tiles[J.goal].owner==0)
    {
        const auto Entry=ReadLuoyangEntry(J);
        if(H.CommandFocus.Num()<2 && !Entry.safe) Add(4,-1,LuoyangEntry,TEXT("入城路を見る"),TEXT("道と周囲を確かめる。入城路の安全が確認できれば、待機を重ねず決着する。"));
        H.bColumnAidVisible=J.battleReview.campaign.columnPacing && !Entry.safe;
        H.bColumnAidReady=Free && !State->bAutoBattle && CanGuideColumn(J,State->Selected);
        H.ColumnAidOfficer=State->Selected;H.ColumnAidTurn=J.turn;H.ColumnAidRevision=J.world.revision;
        H.ColumnAidLabel=JourneyText(J.world.generals[J.world.armies[State->Selected].general].name)+
            (H.bColumnAidReady ? TEXT("で露払い／行動・士気8"):
                ReadLuoyangColumn(J).reason!=ColumnStop::Ready ? TEXT("：まず本隊の停止原因を解消しよう"):TEXT("：本隊2マス内の未行動隊で露払い"));
    }
    Add(2,-1,J.goal,J.HasCoalitionBattle() && J.coalitionPlan==CoalitionPlan::Protect ? TEXT("帰還点を見る"):TEXT("旗の場所を見る"),
        TEXT("確保する場所へ注目。選択と停止だけで、移動・戦法・兵糧は使わない。"));
}
bool ATacticalField::UseCommandFocus(const FTacticalPresentation::FCommandFocus& Expected)
{
    const auto Pressed=Expected;if(!Pressed.bCanUse || IsPlaying()) return false;
    Refresh();const auto* Now=State->HUD.CommandFocus.FindByPredicate([&](const auto& F)
    { return F.bCanUse && F.Kind==Pressed.Kind && F.Army==Pressed.Army && F.Tile==Pressed.Tile &&
        F.Turn==Pressed.Turn && F.Mission==Pressed.Mission && F.Revision==Pressed.Revision; });
    if(!Now) return false;
    StopAutoBattle();State->Realtime.paused=true;State->Input=ETacticalInput::Select;
    if(Pressed.Kind==0)
    {
        const auto Plans=ReadJourneyBattleChoices(State->Journey,Pressed.Army);
        if(!Plans.empty() && !Plans.front().orders.empty()) SelectOfficer(Plans.front().orders.front().army);
        SelectAt(Pressed.Tile);
    }
    else
    {
        State->Target=-1;
        if(Pressed.Kind==1 || Pressed.Kind==3)
        {
            int Best=-1,Score=100000;
            for(int A=0;A<3;++A) if(TacticChain::Living(State->Journey.world,A))
            {
                const int S=(State->Journey.chain.spent[A] ? 100:0)+(State->Journey.world.armies[A].tile==State->Journey.goal ? 30:0)+
                    State->Journey.world.MapDistance(State->Journey.world.armies[A].tile,Pressed.Tile);
                if(S<Score) { Best=A;Score=S; }
            }
            if(Best>=0) SelectOfficer(Best);
        }
    }
    State->Report=Pressed.Kind==1 ? TEXT("追撃だけに全員を使わず、本隊の隣へ残す隊も選べる。移動・戦法は自分で指示しよう。"):
        TEXT("今の役目へ注目した。使える戦法と、参加しない仲間を見て一手を選ぼう。");
    Refresh();return true;
}
bool ATacticalField::UseColumnAid(int Officer,int Turn,int Revision)
{
    if(IsPlaying() || State->bAutoBattle || State->bRealtimeStepping || State->bRealtimeChainRequested || !State->Orders.empty() || State->ChainSignal.Armed() || State->Input!=ETacticalInput::Select ||
        State->Selected!=Officer || State->Journey.turn!=Turn || State->Journey.world.revision!=Revision || !GuideColumn(State->Journey,Officer)) return false;
    State->Realtime.paused=true;MarkPlaytest(TEXT("column_aid"));
    State->Report=TEXT("露払いを指示。行動と士気8を使った。再開後の本隊は進める時に最大2歩進む。門前の旗も保とう。");Refresh();return true;
}
