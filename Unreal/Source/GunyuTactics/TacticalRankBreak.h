#pragma once
#include "TacticalPresentation.h"

namespace gunyubreak
{
    struct FBreak
    {
        FVector Away=FVector::ZeroVector;
        bool bRouted=false;
        bool Active() const {return !Away.IsNearlyZero();}
        float Phase(float P,int Soldier) const
        {
            const float Delay=.009f*(Soldier%7);
            return FMath::SmoothStep(.48f+Delay,.89f+Delay,P);
        }
        // Open a lane along the attack. Surviving units regroup in place.
        FVector Offset(FVector Local,int Soldier,float T) const
        {
            const FVector Side(-Away.Y,Away.X,0);
            const double Across=FVector::DotProduct(Side,Local);
            const double Sign=FMath::Abs(Across)<1 ? (Soldier%2 ? 1.:-1.):FMath::Sign(Across);
            const float Amount=bRouted ? T:4*T*(1-T);
            return (Away*(bRouted ? 92.:24.)+Side*Sign*(bRouted ? 62.:25.))*Amount*(.8f+.08f*(Soldier%6));
        }
    };
    inline FBreak Read(const FBattleBeat* B,const FVisualUnit& Unit,float P)
    {
        if(!B || P<.48f || P>=1 || B->Combo<2 || B->Kind==EBattleCue::Stop || B->Target!=Unit.Id ||
            !Unit.bEnemy || Unit.bTransport || Unit.Loss<=0 || B->Actor<0 || B->Actor>2 ||
            !B->Before.IsValidIndex(B->Actor) || B->Before[B->Actor].Id!=B->Actor ||
            !B->Before.IsValidIndex(Unit.Id) || !B->After.IsValidIndex(Unit.Id)) return {};
        const auto& A=B->Before[Unit.Id];const auto& Z=B->After[Unit.Id];
        if(A.Id!=Unit.Id || Z.Id!=Unit.Id || !A.bEnemy || !Z.bEnemy || A.Troops<=Z.Troops ||
            (Z.Troops>0 && (A.bDisordered || !Z.bDisordered) &&
             !(B->Combo==4 && B->Kind==EBattleCue::Feint))) return {};
        return {(A.Position-B->Before[B->Actor].Position).GetSafeNormal2D(),Z.Troops==0};
    }
}
