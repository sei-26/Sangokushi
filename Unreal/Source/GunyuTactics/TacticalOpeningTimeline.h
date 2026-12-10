#pragma once
#include "CoreMinimal.h"
namespace gunyuopening
{
    constexpr float Duration=32.6f,NarrationOffset=.8f,NarrationDuration=27.198f,TitleReveal=29.1f;
    // Phrase starts measured in the unchanged narration master, plus its lead-in.
    constexpr float ActStarts[]={0.f,5.195f,10.357f,14.965f,21.197f,24.2f};
    constexpr int ActCount=6;
    struct FRead
    {
        int Act=0;
        float Progress=0,Fade=0;
        bool bTitle=false;
        FString Era,Heading,Narration;
    };
    class FTimeline
    {
    public:
        void Start() { bActive=true;Elapsed=0; }
        void Finish() { bActive=false; }
        void Advance(float Delta);
        void Seek(float Time);
        FRead Read() const;
        bool IsActive() const { return bActive; }
        float Time() const { return Elapsed; }
    private:
        float Elapsed=0;
        bool bActive=false;
    };
    bool ShouldStart(bool Enabled,bool Smoke,bool Capture,bool Force,bool Disabled);
}
