#pragma once
#include <algorithm>
#include "CampaignTypes.hpp"

namespace frontline
{
    inline constexpr int YellowTurbanMission=3;
    inline constexpr int GuangzongRoad=10+11*Width;
    inline constexpr int GuangzongReserve=12+9*Width;
    inline constexpr int GuangzongWindow=4; // Includes the command in which the alarm is raised.
    inline constexpr int CoalitionMission=4;
    inline constexpr int YangrenMission=5;
    inline constexpr int LuoyangMission=6;
    inline constexpr int XuzhouMission=7;
    inline constexpr int XiapiMission=8, GuanduMission=9, RunanMission=10;
    inline constexpr int BowangMission=11, ChangbanMission=12, ChibiMission=13;
    enum class Patron { Liu, Cao, Yuan, Sun };
    inline Patron Invitation(int m)
    {
        return m==XiapiMission ? Patron::Cao:m==GuanduMission || m==RunanMission ? Patron::Yuan:
            m==ChibiMission ? Patron::Sun:Patron::Liu;
    }
    inline const char32_t* PatronName(Patron p)
    {return p==Patron::Cao ? U"曹操":p==Patron::Yuan ? U"袁紹":p==Patron::Sun ? U"孫権":U"劉備";}
    inline constexpr int XuzhouPass=10+7*Width;
    inline constexpr int XuzhouArrival=12+7*Width;
    inline constexpr int YangrenRally=11+9*Width;
    inline constexpr int SunJianStart(bool guided) { return (guided ? 8:6)+10*Width; }
    enum class CoalitionPlan { None, Advance, Protect };
    enum class LuoyangPlan { None, SouthGate, WesternDepot };
    inline constexpr int SunJianFlankTrust=4;
    inline constexpr int WesternDepotFood=1000;
    inline constexpr int DepotColumnStart=10+7*Width;
    inline constexpr int DepotEscape=14+7*Width;
    inline bool IsDepotRoadTile(int tile) { return tile>=DepotColumnStart && tile<=DepotEscape; }
    inline const char32_t* LuoyangPlanName(LuoyangPlan plan)
    {
        return plan==LuoyangPlan::WesternDepot ? U"西の荷駄陣を突く":U"南門を開く";
    }
    inline bool CanOccupyObjective(const Army& unit)
    { return unit.troops>=150 && unit.morale>=25; }
    inline const char32_t* CoalitionPlanName(CoalitionPlan plan)
    {
        if(plan==CoalitionPlan::Advance) return U"曹操の先行隊に協力";
        if(plan==CoalitionPlan::Protect) return U"張邈の街道を守る";
        return U"協力先を選ぶ";
    }
	enum class JourneyObjective
	{
		Breakout,
		Escort,
		HoldPositions,
        CaptureCamp
	};
	struct JourneyMission
	{
		const char32_t* title;
		const char32_t* objective;
		const char32_t* briefing;
		JourneyObjective kind;
		int limit, goal, secondGoal, requiredProgress;
		std::array<int, 5> positions;
	};
    inline const JourneyMission& LuoyangMissionDefinition(LuoyangPlan plan,bool intercept=false)
    {
        static const JourneyMission gate{U"洛陽南郊 ／ 孫堅本隊を通せ",
            U"南門前に一隊を入れ、付近の敵を退けて本隊を通す",
            U"城壁沿いの広い道から進む。正面の守備を引き離し、南門前に一隊を入れよう。",
            JourneyObjective::CaptureCamp,10,11+5*Width,-1,0,
            {{8+8*Width,7+7*Width,9+9*Width,11+5*Width,13+8*Width}}};
        static const JourneyMission depot{U"洛陽西郊 ／ 撤収前に荷駄陣を奪え",
            U"西の荷駄陣を占領し、兵糧1,000を持ち帰る",
            U"近道から敵のすぐ近くへ出る。北と南から敵を引き離し、撤収前に荷駄陣を取る。",
            JourneyObjective::CaptureCamp,8,10+7*Width,-1,0,
            {{8+7*Width,8+6*Width,8+8*Width,10+7*Width,11+9*Width}}};
        static const JourneyMission pursuit{U"洛陽西郊 ／ 撤収する荷駄隊を捕らえよ",
            U"荷駄隊の一つ東を塞ぎ、護衛を引き離すか混乱させる",
            U"荷駄隊は東の撤収口へ向かう。林から一隊を先回りさせ、もう一隊で護衛の列を崩そう。",
            JourneyObjective::CaptureCamp,8,DepotEscape,-1,0,
            {{8+7*Width,8+6*Width,9+8*Width,10+6*Width,DepotColumnStart}}};
        if(intercept) return pursuit;
        return plan==LuoyangPlan::WesternDepot ? depot:gate;
    }
	// Scenario data is deliberately independent of rendering and engine APIs.
	inline const JourneyMission& MissionDefinition(int index)
	{
		static const std::array<JourneyMission, 3> missions{
		    {{U"第一策 / 民の退路を開け",
		      U"先鋒を崩す、または安全な退路の出口を確保",
		      U"誘導・伏兵・突破を学ぶ戦い。先鋒の兵450以下か士気30以下でも退路を開ける。",
		      JourneyObjective::Breakout,
		      8,
		      12 + 10 * Width,
		      -1,
		      0,
		      {{9 + 10 * Width, 8 + 9 * Width, 8 + 10 * Width, 10 + 10 * Width, 14 + 11 * Width}}},
		     {U"第二策 / 糧車を守り抜け",
		      U"糧車を東端へ護送し、積荷1,200以上を残す",
		      U"川は橋でのみ渡れる。北橋で回り込み、南橋の橋頭堡を崩して糧車の道を空けよう。",
		      JourneyObjective::Escort,
		      12,
		      12 + 11 * Width,
		      -1,
		      1200,
		      {{9 + 10 * Width, 8 + 9 * Width, 8 + 10 * Width, 12 + 11 * Width, 12 + 7 * Width}}},
		     {U"第三策 / 二つの烽火を守れ",
		      U"二つの烽火を同時に確保し、３指揮を耐える",
		      U"川の南北にある二つの烽火を３指揮維持。橋を使って救援。固守（兵500以上・士気40以上）なら隣接敵１隊まで維持"
		      U"。",
		      JourneyObjective::HoldPositions,
		      12,
		      7 + 6 * Width,
		      8 + 9 * Width,
		      3,
		      {{7 + 7 * Width, 7 + 5 * Width, 8 + 9 * Width, 11 + 9 * Width, 10 + 5 * Width}}}}};
		return missions[std::clamp(index, 0, 2)];
	}
    inline const JourneyMission& CampaignMissionDefinition(int index,bool northApproach=false,CoalitionPlan plan=CoalitionPlan::None,bool legacyMap=false)
    {
        static const JourneyMission xiapi{U"第四章　下邳 ／ 同じ旗の下で",
            U"西門を確保し、呂布の包囲を破る",U"水路の間から西門へ。城門を押さえ、隣の敵を退ける。",
            JourneyObjective::CaptureCamp,18,9+7*Width,-1,0,
            {{5+7*Width,6+5*Width,6+9*Width,9+7*Width,11+6*Width}}};
        static const JourneyMission guandu{U"第五章　官渡 ／ 烏巣の火",
            U"曹軍の補給路を断つ",U"汝南から曹軍の背後へ。南道の糧道を押さえると、北へ向かう敵を止められる。",
            JourneyObjective::CaptureCamp,20,10+9*Width,-1,0,
            {{6+7*Width,6+5*Width,6+9*Width,9+7*Width,11+5*Width}}};
        static const JourneyMission runan{U"第六章　汝南 ／ 置き去りの旗",
            U"荊州へ続く南の峠を確保する",U"南の峠に一隊を送り、荊州へ退く仲間の道を開ける。",
            JourneyObjective::CaptureCamp,18,9+9*Width,-1,0,
            {{5+7*Width,6+5*Width,6+9*Width,9+8*Width,11+5*Width}}};
        if(index==XiapiMission) return xiapi;
        if(index==GuanduMission) return guandu;
        if(index==RunanMission) return runan;
        static const JourneyMission bowang{U"第七章　博望坡 ／ 消えた旗",
            U"夏侯惇の前衛を崩すか、林の出口を確保する",
            U"林から飛び出す夏侯惇を連鎖で倒すか、背後の出口を一隊で押さえる。",
            JourneyObjective::CaptureCamp,16,10+6*Width,-1,0,
            {{6+6*Width,6+5*Width,7+8*Width,9+6*Width,12+8*Width}}};
        static const JourneyMission changban{U"第八章　長坂 ／ 最後の一人",
            U"橋の西詰を連続２指揮守る",
            U"西詰に一隊を置き、隣接する曹軍を退ける。二度続けて守れば民が渡り切る。",
            JourneyObjective::CaptureCamp,18,8+7*Width,-1,2,
            {{6+7*Width,6+5*Width,7+8*Width,10+7*Width,11+5*Width}}};
        static const JourneyMission chibi{U"第九章　赤壁 ／ 一点の火",
            U"火船の桟橋を確保し、北の旗艦へ火を放つ",
            U"まず中央の桟橋を押さえる。黄蓋が火を放ったら北東の旗艦へ一隊を入れる。",
            JourneyObjective::CaptureCamp,24,8+7*Width,11+5*Width,0,
            {{5+7*Width,6+5*Width,6+9*Width,9+7*Width,11+5*Width}}};
        if(index==BowangMission) return bowang;
        if(index==ChangbanMission) return changban;
        if(index==ChibiMission) return chibi;
        if(index==XuzhouMission)
        {
            static const JourneyMission relief{U"徐州救援 ／ かつての友の旗",
                U"包囲の辻を確保し、田楷の援軍を郯城の入口へ届ける",
                U"北の林橋か南の渡しから包囲を崩す。辻を保ち、田楷の進路を空ける。曹操の本陣撃破は不要。",
                JourneyObjective::CaptureCamp,22,XuzhouPass,XuzhouArrival,0,
                {{5+7*Width,6+5*Width,6+9*Width,XuzhouPass,11+9*Width}}};
            return relief;
        }
        static const JourneyMission port{U"第二策 / 河港の指揮所を奪え",
            U"川を渡り、敵の指揮所を安全に占領する",
            U"北橋で回り込むか南橋から突破。敵を退け、指揮所へ一隊を入れて確保すれば決着。護送と残敵掃討は不要。",
            JourneyObjective::CaptureCamp,10,12+11*Width,-1,0,
            {{9+10*Width,8+9*Width,8+10*Width,12+11*Width,12+7*Width}}};
        static const JourneyMission north=[] { auto m=port;m.positions[0]=9+8*Width;m.positions[1]=8+8*Width;m.positions[2]=9+9*Width;return m; }();
        static const JourneyMission guangzong{U"広宗の戦い ／ 黄巾の前陣を奪え",
            U"黄巾の前陣に一隊を入れ、周囲の敵を退けて確保する",
            U"前陣に迫って南翼を動かし、敵が戻る前に前陣を取るか、民の街道へ一隊を送る。",
            JourneyObjective::CaptureCamp,11,12+8*Width,-1,0,
            {{8+9*Width,8+8*Width,9+10*Width,12+8*Width,12+11*Width}}};
        if(index==YellowTurbanMission) return guangzong;
        if(index==YangrenMission)
        {
            static const JourneyMission yangren{U"陽人の戦い ／ 孫堅と合流せよ",
                U"陽人の辻を確保し、南から進む孫堅隊と合流する",
                U"森で呂布の騎兵を足止めし、陽人の辻へ一隊を入れる。南から来る孫堅隊の行く手も空けよう。",
                JourneyObjective::CaptureCamp,12,11+8*Width,-1,0,
                {{8+8*Width,7+7*Width,8+9*Width,12+7*Width,13+10*Width}}};
            static const JourneyMission scouted=[] { auto m=yangren; m.positions[1]=8+6*Width;return m; }();
            return plan==CoalitionPlan::Advance ? scouted:yangren;
        }
        if(index==CoalitionMission)
        {
            static const JourneyMission advance{U"酸棗の先陣 ／ 董卓軍の前哨を奪え",
                U"渡河して敵の前哨を占領する",
                U"北橋の先にある敵の前哨へ一隊を入れる。南橋へ別の隊を回せば、反撃を引き受けられる。",
                JourneyObjective::CaptureCamp,11,12+6*Width,-1,0,
                {{9+6*Width,8+6*Width,9+9*Width,12+6*Width,12+10*Width}}};
            static const JourneyMission protect{U"酸棗の街道 ／ 二つの烽火を守れ",
                U"街道の二つの烽火を同時に２指揮守る",
                U"街道の南北に守備を置き、二つの烽火を同時に２指揮維持する。東の林から来る敵の足を止めよう。",
                JourneyObjective::HoldPositions,10,9+6*Width,9+10*Width,2,
                {{8+6*Width,8+8*Width,8+10*Width,12+10*Width,12+6*Width}}};
            static const JourneyMission oldProtect=[] { auto m=protect;
                m.briefing=U"街道の南北に守備を置き、二つの烽火を同時に２指揮維持する。渡河してくる敵の足を止めよう。";return m; }();
            if(plan==CoalitionPlan::Protect) return legacyMap ? oldProtect:protect;
            return advance;
        }
        return index==1 ? (northApproach ? north:port):MissionDefinition(index);
    }
} // namespace frontline
