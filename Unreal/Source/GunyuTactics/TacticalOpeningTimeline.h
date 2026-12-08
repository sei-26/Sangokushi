#pragma once
#include "CoreMinimal.h"
namespace gunyuopening
{
    constexpr float Duration=44.f,ActDuration=7.2f,DecisionEnd=29.6f;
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
