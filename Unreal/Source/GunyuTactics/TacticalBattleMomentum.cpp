#include "TacticalMissionResponse.h"
namespace gunyumission
{
    gunyuresponse::FRead ReadBattleMomentum(const TArray<FBattleBeat>& Beats)
    {
        gunyuresponse::FRead R;if(Beats.IsEmpty()) return R;
        const auto& A=Beats[0].MissionBefore;const auto& Z=Beats.Last().MissionAfter;const auto& Units=Beats.Last().After;
        if(Z.MomentumBroken==A.MomentumBroken || Z.MomentumSource<0 || Z.MomentumActor<0 || Z.MomentumActor>2 ||
            !Units.IsValidIndex(Z.MomentumActor) || Units[Z.MomentumActor].Id!=Z.MomentumActor || Units[Z.MomentumActor].bEnemy || Units[Z.MomentumActor].Troops<=0) return R;
        int Count=0;FString Names;
        for(int I=3;I<Units.Num() && I<11;++I) if((Z.MomentumSeenAffected&(1<<I)) && Units[I].Id==I && Units[I].bEnemy && Units[I].Troops>0)
        { if(Count<2) { if(!Names.IsEmpty()) Names+=TEXT("・");Names+=Units[I].Name; }++Count; }
        R.Actor=Z.MomentumActor;R.Speaker=Units[R.Actor].Name;R.Caption=Count ? FString::Printf(TEXT("指揮の旗を崩した ／ 捕捉中の%d隊が動揺"),Count):TEXT("敵の指揮の旗を崩した");
        const TCHAR* Lines[]={TEXT("一つの旗を崩したら、向こうの列まで揺れた。軍師、皆でこの機をつかもう！"),TEXT("敵の指揮が乱れた。軍師、残した隊をどこへ進める？"),TEXT("見たか、周りまで腰が引けたぞ！ 軍師、まだ俺たちの番だ！")};
        R.Line=Count ? Lines[R.Actor]:TEXT("軍師、敵の指揮の旗を崩した。次に進める道を見よう！");
        R.Reply=Count ? TEXT("主人公「")+Names+(Count>2 ? TEXT("たちの列が乱れた。"):TEXT("の列が乱れた。"))+TEXT("旗を守る隊も残し、この隙を生かそう！」"):
            TEXT("主人公「一つ、敵の指揮を断った。周囲を確かめ、次の一手につなごう！」");
        R.Weight=1;R.Sound=gunyuresponse::ESound::Combo3;return R;
    }
}
