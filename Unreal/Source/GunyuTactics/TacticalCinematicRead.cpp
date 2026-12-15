#include "TacticalTrial.h"
#include "TacticalCinematicStyle.h"
#include "TacticalChainFinish.h"
#include "TacticalState.h"
FTacticCinematicRead ATacticalField::ReadTacticCinema() const
{
    FTacticCinematicRead R;const auto* B=CurrentBeat();
    if(!B || !gunyucinema::IsTactic(B->Kind) || !B->Before.IsValidIndex(B->Actor) || B->Before[B->Actor].Id<0) return R;
    const float P=BeatProgress();
    R.bVisible=true;R.Actor=B->Actor;R.Target=B->Target;R.Officer=B->Before[B->Actor].Name;
    R.Tactic=gunyucinema::Name(B->Kind);R.Voice=B->CouncilVoice.IsEmpty() ? gunyucinema::Voice(B->Kind):B->CouncilVoice;R.Accent=gunyucinema::Color(B->Kind);
    R.Chain=B->ChainStep>0 ? FString::Printf(TEXT("連鎖 / 第%d手%s"),B->ChainStep,B->bSignature ? TEXT(" ・ 固有戦法") : TEXT("")) : TEXT("部隊の行動");
    R.Intro=FMath::SmoothStep(0.f,.07f,P)*(1-FMath::SmoothStep(.28f,.43f,P));
    R.CameraWeight=FMath::SmoothStep(.06f,.28f,P)*(1-FMath::SmoothStep(.82f,.99f,P));
    R.bResolved=P>=.48f;R.bHit=R.bResolved && B->Kind!=EBattleCue::Stop;
    if(B->Combo==4 && B->Kind==EBattleCue::Feint)
    {R.Tactic=TEXT("追撃");R.Voice=TEXT("ここで迎え撃つ！");}
    R.Impact=R.bResolved ? FMath::SmoothStep(.48f,.53f,P)*(1-FMath::SmoothStep(.81f,.98f,P)) : 0;
    // The next officer is already part of the player's queued plan. Never read
    // the next kind, success, reason or After snapshot for this handoff.
    if(B->Kind!=EBattleCue::Stop && R.bResolved && State->Beats.IsValidIndex(State->BeatIndex+1))
    {
        const auto& Next=State->Beats[State->BeatIndex+1];const int Id=Next.Actor;
        if(Id>=0 && Id<3 && VisualUnits().IsValidIndex(Id) && VisualUnits()[Id].Id==Id && VisualUnits()[Id].Troops>0)
        { R.NextActor=Id;R.NextOfficer=VisualUnits()[Id].Name;R.Relay=FMath::SmoothStep(.81f,.90f,P)*(1-FMath::SmoothStep(.97f,1.f,P)); }
    }
    if(R.bResolved && B->Kind!=EBattleCue::Stop && B->Combo>0)
        R.Chain=FString::Printf(TEXT("%dコンボ / 火力%d％%s"),B->Combo,B->ComboPercent,B->bSignature ? TEXT(" ・ 固有"):TEXT(""));
    if(!R.bResolved) return R; // Never report future damage or state changes before impact.
    if(B->Kind==EBattleCue::Stop) { R.Primary=TEXT("連鎖停止");R.Secondary=TEXT("条件を作り直し、次の指揮へ");return R; }
    if(B->Kind==EBattleCue::Rally)
    {
        int Count=0,Gain=0;
        for(int I=0;I<B->Before.Num();++I)
            if(B->After.IsValidIndex(I) && B->Before[I].Id>=0 && !B->Before[I].bEnemy && B->Before[I].Troops>0 && gunyucinema::SupportChanged(B->Before[I],B->After[I]))
            { ++Count;Gain+=FMath::Max(0,B->After[I].Morale-B->Before[I].Morale); }
        R.Primary=Gain>0 ? FString::Printf(TEXT("士気 +%d"),Gain) : TEXT("鼓舞");R.Secondary=FString::Printf(TEXT("味方%d隊 / 士気合計 +%d / 次撃へ"),Count,Gain);return R;
    }
    if(!B->Before.IsValidIndex(B->Target) || !B->After.IsValidIndex(B->Target) || B->Before[B->Target].Id<0 || B->After[B->Target].Id<0) return R;
    const auto& A=B->Before[B->Target];const auto& Z=B->After[B->Target];
    const int Loss=FMath::Max(0,A.Troops-Z.Troops),Morale=FMath::Max(0,A.Morale-Z.Morale);
    if(B->Kind==EBattleCue::Lure)
    {
        R.Primary=A.Position.Equals(Z.Position) ? TEXT("誘導不成立") : TEXT("敵を引き出した");
        const int BaitLoss=B->After.IsValidIndex(B->Actor) ? FMath::Max(0,B->Before[B->Actor].Troops-B->After[B->Actor].Troops) : 0;
        R.Secondary=FString::Printf(TEXT("囮兵 -%d / 次の手へつなぐ"),BaitLoss);return R;
    }
    R.Primary=Loss>0 ? FString::Printf(TEXT("−%d"),Loss) : TEXT("損害なし");
    R.Secondary=TEXT("敵兵損耗");
    if(Morale>0) R.Secondary+=FString::Printf(TEXT(" / 士気 −%d"),Morale);
    if(!A.bDisordered && Z.bDisordered) R.Secondary+=TEXT(" / 混乱");
    else if(!A.bPressured && Z.bPressured) R.Secondary+=TEXT(" / 隙");
    if(A.bGuarded && !Z.bGuarded) R.Secondary+=TEXT(" / 固守解除");
    if(!A.Position.Equals(Z.Position)) R.Secondary+=TEXT(" / 押し返し");
    if(State->BeatIndex==State->Beats.Num()-1 && B->Combo>=2)
    {
        const auto End=gunyufinish::Read(State->Beats);
        if(End.Kind!=gunyufinish::EResult::None)
        {
            R.Secondary=FString::Printf(TEXT("%s　／　連鎖合計 −%d兵"),*End.Caption(),End.Loss);
            if(End.Kind==gunyufinish::EResult::Defeated) R.Accent=FLinearColor(1.f,.76f,.24f);
        }
    }
    return R;
}
