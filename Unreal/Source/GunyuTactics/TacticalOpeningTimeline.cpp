#include "TacticalOpeningTimeline.h"
#include "TacticalOpeningRescue.h"
namespace gunyuopening
{
    bool ShouldStart(bool Enabled,bool Smoke,bool Capture,bool Force,bool Disabled)
    { return !Disabled && (Force || (Enabled && !Smoke && !Capture)); }
    void FTimeline::Advance(float Delta)
    { if(bActive && FMath::IsFinite(Delta) && Delta>0)Elapsed=FMath::Min(Elapsed+Delta,Duration); }
    void FTimeline::Seek(float Time)
    { if(FMath::IsFinite(Time))Elapsed=FMath::Clamp(Time,0.f,Duration); }
    FRead FTimeline::Read() const
    {
        FRead R;R.bTitle=Elapsed>=Duration;
        R.Act=Elapsed>=DecisionEnd ? 4:FMath::Min(3,int(Elapsed/ActDuration));
        const float Begin=R.Act==4 ? DecisionEnd:R.Act*ActDuration;
        const float End=R.Act==4 ? Duration:R.Act==3 ? DecisionEnd:Begin+ActDuration;
        R.Progress=R.bTitle ? 1:FMath::Clamp((Elapsed-Begin)/(End-Begin),0.f,1.f);
        R.Fade=R.bTitle ? 1:FMath::SmoothStep(0.f,.13f,R.Progress)*(1-FMath::SmoothStep(.85f,1.f,R.Progress));
        const TCHAR* Eras[]={TEXT("後漢末 ―― 山河は、まだ一つだった"),TEXT("一八四年 ―― 黄巾の旗が揚がる"),TEXT("乱世 ―― 人は、旗の下に集う"),TEXT("そして、一人の若者がいた"),TEXT("これは、あなたの采配の物語")};
        const TCHAR* Heads[]={TEXT("大陸、動乱の時へ。"),TEXT("民の声が、天下を揺らす。"),TEXT("英雄たちの、譲れぬもの。"),TEXT("名もなき者の、一手。"),TEXT("その一手が、歴史になる。")};
        const TCHAR* Lines[]={TEXT("果てしない山河に、王朝は栄えた。\nだが、その大地に生きる人々の願いは、届かなかった。"),
            TEXT("飢えと憤りが、やがて黄巾の旗となる。\n戦火の中で、人々は明日を託す者を求めた。"),
            TEXT("志も、守るものも、選ぶ道も違う。\nその出会いが、ひとつの時代を動かしていく。"),
            TEXT("歴史に名を刻む剣がある。\nそして、歴史の流れを変える、一手がある。"),
            TEXT("誰を信じ、誰を救い、どこへ進めるか。\n英雄たちの運命をつなぐ、その采配を、あなたに。")};
        R.Era=Eras[R.Act];R.Heading=Heads[R.Act];R.Narration=Lines[R.Act];
        const auto Rescue=ReadRescue(Elapsed);
        if(Rescue.bActive)
        {
            R.Era=TEXT("名もなき軍師 ―― 道を読み、命をつなぐ");
            R.Heading=Rescue.Heading;R.Narration=Rescue.Line;
            // One continuous shot: no inter-act black frame during the maneuver.
            R.Fade=FMath::SmoothStep(RescueStart,RescueStart+.8f,Elapsed)*(1-FMath::SmoothStep(Duration-.9f,Duration,Elapsed));
        }
        return R;
    }
}
