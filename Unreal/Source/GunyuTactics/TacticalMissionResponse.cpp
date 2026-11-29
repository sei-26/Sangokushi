#include "TacticalMissionResponse.h"
#include "TacticalMissionSignals.h"
#include "JourneyMission.hpp"
namespace gunyumission
{
    gunyuresponse::FRead Read(const FBattleBeat* B,gunyuresponse::FRead RetryDefense)
    {
        gunyuresponse::FRead R;
        if(!B || B->Kind!=EBattleCue::Enemy || !B->MissionBefore.bBattle || !B->MissionAfter.bBattle) return R;
        const auto& A=B->MissionBefore;const auto& Z=B->MissionAfter;
        const auto Credit=ReadCredit(B);if(!Credit.Line.IsEmpty()) return Credit;
        const auto Defense=ReadDefense(B);if(!Defense.Line.IsEmpty()) return Defense;
        if(!RetryDefense.Line.IsEmpty()) return RetryDefense;
        auto Living=[&](int Id)
        {
            return B->Before.IsValidIndex(Id) && B->After.IsValidIndex(Id) && B->Before[Id].Id==Id && B->After[Id].Id==Id &&
                !B->Before[Id].bEnemy && !B->After[Id].bEnemy && B->Before[Id].Troops>0 && B->After[Id].Troops>0;
        };
        if(Z.GuidedSteps>A.GuidedSteps && Z.GuideOfficer>=0 && Z.GuideOfficer<3 && Living(Z.GuideOfficer))
        {
            R.Actor=Z.GuideOfficer;R.Speaker=B->After[R.Actor].Name;R.Caption=TEXT("残した一隊が、入城を進めた");
            const TCHAR* Lines[]={TEXT("軍師、こちらは任せて。本隊が通るまで、前を見ているよ。"),TEXT("前路を引き受ける。軍師、門の旗は任せた。"),TEXT("おう、道はこっちだ！ 軍師、最後の一隊まで通すぞ！")};
            R.Line=Lines[R.Actor];R.Reply=TEXT("主人公「その一歩を待っていた！ 本隊、続け！」");R.Sound=gunyuresponse::ESound::Support;R.Weight=1;return R;
        }
        if(A.VeteranOfficer>=0 && A.VeteranOfficer<3 && A.VeteranOfficer==Z.VeteranOfficer &&
           Z.VeteranReadyDay>A.VeteranReadyDay && Living(7) && Living(Z.VeteranOfficer))
        {
            R.Actor=Z.VeteranOfficer;R.Speaker=B->After[R.Actor].Name;
            if(A.VeteranOrigin==frontline::CoalitionMission && Z.VeteranOrigin==frontline::CoalitionMission)
            {
                R.Caption=TEXT("汴水の旗が応える ／ 援護隊の鼓舞");
                const TCHAR* Replies[3]={TEXT("あの橋を一緒に帰った兵だ。軍師、今度は彼らの合図が戦線を支えてくれている。"),
                    TEXT("汴水の旗が応えた。軍師、あの帰路を開いた采配が、ここでも生きている。"),
                    TEXT("あの橋の連中だ！ 軍師、今度は俺たちが励まされちまったな！")};
                R.Line=Replies[R.Actor];R.Reply=TEXT("援護隊「ここは俺たちも支える！」");
                R.Sound=gunyuresponse::ESound::Support;R.Weight=1;return R;
            }
            R.Caption=TEXT("広宗の旗が応える ／ 義兵の鼓舞");
            const TCHAR* Lines[3]={TEXT("あの時の旗だ。軍師、今は私たちを支えてくれている。"),
                TEXT("あの北の旗が、我らを支えている。軍師、お前の一手が返ってきたぞ。"),
                TEXT("広宗の連中だ！ おい軍師、今度は俺が励まされちまったぞ！")};
            R.Line=Lines[R.Actor];R.Reply=TEXT("義兵「今度は俺たちが支える！」");
            R.Sound=gunyuresponse::ESound::Support;R.Weight=1;return R;
        }
        int Event=-1,Preferred=0,Partner=-1;
        if(A.Convoy>=0 && Z.Convoy>A.Convoy && Z.Total>0 && A.Total==Z.Total && Living(5) &&
           !B->Before[5].Position.Equals(B->After[5].Position))
        {
            if(A.Convoy==0) Event=0;
            else if(A.Convoy*2<A.Total && Z.Convoy*2>=Z.Total) Event=1;
        }
        else if(A.Held>=0 && Z.Held>=0 && Z.Required>0 && A.Required==Z.Required)
        {
            Preferred=1;
            if(A.Held==0 && Z.Held>0) Event=2;
            else if(A.Held>0 && Z.Held==0) Event=3;
            if(Event==2 && Z.DefenseChecks.Num()==2)
            {
                const auto Signals=ReadSignals(B,B->After,1.f);
                for(int Wing=0;Wing<2;++Wing)
                    if(Signals.Wings[Wing].Kind==ESignal::WingHeld)
                    {
                        Preferred=Signals.Wings[Wing].Actor;
                        const auto& Other=Z.DefenseChecks[1-Wing];
                        if(Other.bSecured && Other.Turn==A.CommandTurn && Other.Guard>=0 && Other.Guard<3)
                            Partner=Other.Guard;
                        break;
                    }
            }
        }
        if(Event<0) return R;
        for(int Id:{Preferred,0,1,2}) if(Living(Id)) { R.Actor=Id;break; }
        if(R.Actor<0) return {};
        R.Speaker=B->After[R.Actor].Name;
        const TCHAR* Lines[4][3]={
            {TEXT("車が動いた！ 軍師、その道をつないでくれ！"),TEXT("車が進んだ。軍師、この道を守ろう。"),TEXT("動いたぞ！ 軍師、俺が道を開ける！")},
            {TEXT("ここまで来た。皆、最後まで一緒に行こう。"),TEXT("道半ばだ。軍師、次の一手を頼む。"),TEXT("半分だ！ ここからも俺たちの出番だな！")},
            {TEXT("二つの火がつながった。皆、ここを守ろう！"),TEXT("両翼が応えた。軍師、ここから守り抜く。"),TEXT("両方ついたぞ！ 軍師、俺はここを守る！")},
            {TEXT("火が途切れた。皆、もう一度つなごう。"),TEXT("火が途切れた。軍師、二つの守りを取り戻そう。"),TEXT("途切れちまった！ 軍師、守りを立て直そうぜ！")}};
        R.Line=Lines[Event][R.Actor];
        if(Event<=1) R.Caption=FString::Printf(TEXT("%s %d/%d / %s"),Z.bRescue ? TEXT("季安の護送"):TEXT("糧車の護送"),Z.Convoy,Z.Total,Event==0 ? TEXT("車が動き始めた"):TEXT("道半ばまで来た"));
        else R.Caption=Event==2 ? FString::Printf(TEXT("烽火 %d/%d / 両翼を維持"),Z.Held,Z.Required):TEXT("烽火の守りが途切れた");
        R.Sound=Event==3 ? gunyuresponse::ESound::None:gunyuresponse::ESound::Support;
        for(int Id:{Partner,2,0,1}) if(Id!=R.Actor && Living(Id)) { R.ReplyActor=Id;break; }
        if(R.ReplyActor>=0)
        {
            const TCHAR* Replies[4][3]={
                {TEXT("皆の道だ。最後まで守ろう！"),TEXT("前路は私が見る。皆、続け。"),TEXT("おう！ 車の連中、ついてこい！")},
                {TEXT("その先も、君と共に。"),TEXT("残る道も、気を抜くな。"),TEXT("まだまだ行けるぜ！")},
                {TEXT("皆の火を、消させはしない。"),TEXT("守備を保て。軍師の合図を待つ。"),TEXT("こっちも任せとけ！")},
                {TEXT("次の策を聞こう。皆で立て直す。"),TEXT("守る場所を、もう一度そろえよう。"),TEXT("分かった。今度は合わせる！")}};
            R.Reply=B->After[R.ReplyActor].Name+TEXT("「")+Replies[Event][R.ReplyActor]+TEXT("」");
        }
        R.Weight=1;return R;
    }
}
