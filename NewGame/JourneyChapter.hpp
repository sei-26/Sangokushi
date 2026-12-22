#pragma once
#include "JourneyMission.hpp"

namespace frontline
{
    struct JourneyChapter
    {
        int mission, year;
        const char32_t* name;
        const char32_t* introduction;
    };
    inline constexpr std::array<JourneyChapter,9> JourneyChapters{{
        {YellowTurbanMission,184,U"黄巾の乱",U"広宗で大軍を動かす。孤立した左翼を救うか、敵の中央を割るか。"},
        {CoalitionMission,190,U"反董卓連合",U"曹操と渡る汴水。先陣を切る作戦から、陽人、洛陽へ進む。"},
        {XuzhouMission,194,U"徐州救援",U"かつての味方、曹操が徐州を囲んだ。田楷の旗を城まで届けよう。"},
        {XiapiMission,198,U"下邳",U"呂布が奪った城へ。劉備と西門を開くか、曹操と北の水門を攻めるか。"},
        {GuanduMission,200,U"官渡",U"関羽が戻る。劉備と曹軍の糧道を断つか、袁紹と烏巣を救うか。"},
        {RunanMission,201,U"汝南",U"袁紹の軍が崩れた。南に退路を開くか、北に残された兵を迎えに行くか。"},
        {BowangMission,202,U"博望坡",U"劉備は荊州へ。霧の林道で、追ってくる夏侯惇を迎え撃つ。"},
        {ChangbanMission,208,U"長坂",U"曹操の騎兵が迫る。民が渡りきるまで、張飛と橋を守り抜け。"},
        {ChibiMission,208,U"赤壁",U"劉備と孫権、どちらの旗を預かるか。黄蓋の火船を送り、旗艦を奪え。"}
    }};
}
