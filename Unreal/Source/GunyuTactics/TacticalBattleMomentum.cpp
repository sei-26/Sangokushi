#include "TacticalMissionResponse.h"
namespace gunyumission
{
    gunyuresponse::FRead ReadBattleMomentum(const TArray<FBattleBeat>& Beats)
    {
        gunyuresponse::FRead R;if(Beats.IsEmpty()) return R;
        const auto& A=Beats[0].MissionBefore;const auto& Z=Beats.Last().MissionAfter;const auto& Units=Beats.Last().After;
        if(Z.MomentumBroken==A.MomentumBroken || Z.MomentumSource<0 || Z.MomentumActor<0 || Z.MomentumActor>2 ||
            !Units.IsValidIndex(Z.MomentumActor) || Units[Z.MomentumActor].Id!=Z.MomentumActor || Units[Z.MomentumActor].bEnemy || Units[Z.MomentumActor].Troops<=0) return R;
        R.Actor=Z.MomentumActor;R.Speaker=Units[R.Actor].Name;R.Caption=Z.MomentumSeenAffected ? TEXT("指揮の旗を崩した ／ 敵の戦線が揺らぐ"):TEXT("敵の指揮の旗を崩した");
        const TCHAR* Lines[]={TEXT("一つの旗を崩したら、向こうの列まで揺れた。軍師、皆でこの機をつかもう！"),TEXT("敵の指揮が乱れた。軍師、残した隊をどこへ進める？"),TEXT("見たか、周りまで腰が引けたぞ！ 軍師、まだ俺たちの番だ！")};
        R.Line=Z.MomentumSeenAffected ? Lines[R.Actor]:TEXT("軍師、敵の指揮の旗を崩した。次に進める道を見よう！");R.Reply=TEXT("主人公「いまが動く時だ。旗を守る隊も残し、開いた側から進もう！」");
        R.Weight=1;R.Sound=gunyuresponse::ESound::Combo3;return R;
    }
}
