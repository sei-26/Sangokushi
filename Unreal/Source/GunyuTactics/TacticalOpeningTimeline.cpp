#include "TacticalOpeningTimeline.h"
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
        for(int I=1;I<ActCount;++I)if(Elapsed>=ActStarts[I])R.Act=I;
        const float End=R.Act+1<ActCount ? ActStarts[R.Act+1]:Duration;
        R.Progress=FMath::Clamp((Elapsed-ActStarts[R.Act])/(End-ActStarts[R.Act]),0.f,1.f);
        R.Fade=R.bTitle ? 1:FMath::SmoothStep(0.f,.65f,Elapsed);
        R.Era=TEXT("後漢末 ／ 一八四年");R.Heading=TEXT("天下、乱れる。");
        struct FCaption { float Time; const TCHAR* Text; };
        const FCaption Captions[]={
            {.8f,TEXT("時は、西暦一八四年。後漢末。")},
            {5.195f,TEXT("漢王朝の威光は衰え、")},
            {7.115f,TEXT("飢えた民は、黄巾の旗の下に立ち上がった。")},
            {10.357f,TEXT("天下を覆う戦火は、\n名もなき若者からも、故郷を奪った。")},
            {14.965f,TEXT("仇を討てば、取り戻せる。")},
            {16.930f,TEXT("そう信じて仕掛けた策は敗れ、\n仲間さえ、見失った。")},
            {21.197f,TEXT("劉備、関羽、張飛。")},
            {23.586f,TEXT("やがて出会う三人と、若者は、\nまだ見ぬ天下へ踏み出す。")},
            {27.981f,TEXT("一人への復讐を、時代を変える志へ。")},
            {31.282f,TEXT("故郷を奪われる乱世を、自らの策で終わらせる。")}};
        for(const auto& C:Captions)if(Elapsed>=C.Time)R.Narration=C.Text;
        if(R.bTitle)R.Narration.Reset();
        return R;
    }
}
