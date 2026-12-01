#include "JourneyStrategyLegacy.hpp"
#include "JourneyStrategicResponse.hpp"
namespace frontline
{
    std::array<int,3> StrategyTrustDelta(const JourneyBattleReview& r,bool won)
    {
        std::array<int,3> d{};const auto& g=r.grand;
        if(!r.strategyConsequences || !g.ordersEnabled || g.approach==GrandApproach::None) return d;
        const bool saved=g.relievedOn && g.leftReturned>0;
        if(g.approach==GrandApproach::RelieveLeft)
        {
            if(won && saved) {d={4,3,1};if(g.reliefOfficer>=0 && g.reliefOfficer<3) d[g.reliefOfficer]+=1;}
            else if(saved) d={1,1,0};
            else d={-3,-2,-1};
        }
        else
        {
            if(won && g.openedOn && g.ralliedOn) d={g.leftReturned>0 ? 1:-2,2,4};
            else d={0,-1,-2};
            if(saved) {d[0]+=2;if(g.reliefOfficer>=0 && g.reliefOfficer<3) d[g.reliefOfficer]+=1;}
        }
        return d;
    }
    bool EarnedGuangzongDispatch(const StrategistJourney& j)
    {
        const auto& h=j.history[YellowTurbanMission];const auto& g=h.review.grand;
        return h.completed && h.won && h.review.strategyConsequences && g.ordersEnabled &&
            g.approach==GrandApproach::CentralAssault && g.openedOn && g.ralliedOn && GuangzongVeteranOfficer(j)<0;
    }
    bool HasGuangzongDispatch(const StrategistJourney& j)
    {
        return j.HasCoalitionBattle() && EarnedGuangzongDispatch(j) && j.world.armies.size()>7 &&
            j.world.generals[j.world.armies[7].general].name==U"広宗の伝令隊";
    }
    std::u32string StrategyLegacyOutcome(const JourneyBattleReview& r,bool won)
    {
        if(!r.strategyConsequences || r.grand.approach==GrandApproach::None) return {};
        const auto& g=r.grand;
        if(g.approach==GrandApproach::RelieveLeft)
            return g.relievedOn && g.leftReturned>0 ? (won ? U"北を救う采配を果たし、生還した兵との協力を得た":U"北の旗は帰ったが、会戦の勝利には届かなかった"):
                g.leftReturned>0 ? U"北の兵は持ちこたえたが、救援を届ける約束は果たせなかった":U"北を救うと決めたが、生還までつなげられなかった";
        if(!won || !g.openedOn || !g.ralliedOn) return U"中央を押す采配は、会戦の勝利まで届かなかった";
        return g.relievedOn && g.leftReturned>0 ? U"中央突破と北の救援を両立した":
            g.leftReturned>0 ? U"中央を開き本隊を通した。次戦では官軍の伝令が協力する":
            U"中央突破で伝令隊の協力を得た。北の旗を失った悔いも残った";
    }
    std::u32string StrategyLegacyMemory(const StrategistJourney& j,int officer)
    {
        if(officer<0 || officer>3) return {};
        const auto& h=j.history[YellowTurbanMission];const auto& g=h.review.grand;
        if(!h.completed || !h.review.strategyConsequences || g.approach==GrandApproach::None) return {};
        if(officer==3) return h.won ? std::u32string(U"選んだ進路は、次の戦いにも残る。")+
            (g.leftReturned>0 ? U"勝ちも、持ちこたえた仲間の働きも引き受ける。":U"勝ちも、帰れなかった北の旗も引き受ける。")+
            U"次は残す一隊まで、皆と決めよう。":
            U"選んだ進路の責任は、俺も負う。皆の話を聞こう。次に進む時は、届かなかった一手を皆と直す。";
        const bool saved=g.relievedOn && g.leftReturned>0;
        if(g.approach==GrandApproach::RelieveLeft)
        {
            if(!saved) return officer==0 ? U"広宗では北へ行くと決めたのに、帰る旗をつなげなかった。今度は、着いた後まで一緒に考えたい。":
                officer==1 ? U"救援は到着して終わりではない。広宗の北で残したことを、今度の帰路で果たす。":U"北へ回すと決めた時、俺は中央を急ぎたかった。だが、決めた役は最後まで合わせるべきだったな。";
            return officer==0 ? U"広宗で北の兵が帰った時、君を信じてよかったと思った。次も最後の旗まで見ていてほしい。":
                officer==1 ? U"広宗では救うと決め、帰るところまで果たした。今度は私が、その足場を引き受ける。":U"広宗じゃ待つのがもどかしかった。だが、帰った連中の顔を見たら、急ぐだけが策じゃねえって分かったぜ。";
        }
        if(!h.won) return officer==2 ? U"広宗では押せと俺も言った。軍師だけの失敗にする気はねえ。次は、押した後の旗まで合わせようぜ。":
            officer==0 ? U"広宗の中央へ賭けたことは覚えている。次は、苦しくなった兵を戻す一手も決めておこう。":U"広宗の速さを、今度は帰る順番までつなげる。";
        if(officer==0) return saved ? U"広宗では中央を押しながら北も救ったね。今度は、帰る兵の順を私も引き受けよう。":g.leftReturned>0 ? U"広宗の北で、兵も自分たちで持ちこたえた。中央の勝ちだけでなく、あの働きも次へ連れて行こう。":
            U"広宗の中央の勝ちが皆を前へ進めたことは分かる。でも北の旗は、今も忘れられない。今度は帰路に一隊、残してほしい。";
        return officer==1 ? U"広宗では本隊を通す道が勝ちを決めた。今度も、進む隊と足場を残す隊を分ける。":
            U"広宗で押せと言ったのは俺だ。お前が本隊まで通したから勝てた。次は、急ぐ役も戻す役も合わせてくれ！";
    }
}
