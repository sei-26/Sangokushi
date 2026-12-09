#pragma once
#include "CoreMinimal.h"
class UWorld;
struct FTacticalPresentation;
enum class EGunyuMusic : int8 { Silence=-1, Encounter, Council, Battle, GrandBattle };
EGunyuMusic ReadMusicScene(const FTacticalPresentation&);

// Presentation-only audio. Never owns or advances campaign state.
class FGunyuMusic
{
public:
    explicit FGunyuMusic(UWorld*);
    ~FGunyuMusic();
    void Update(EGunyuMusic Scene,float Delta,bool Duck,bool Suspended);
    void Toggle();
    void CycleVolume();
    FString SettingsLabel() const;
    FString NowPlaying() const;
    bool Ready() const;
    int PlayingCount() const;
    int StartCount() const;
    float Gain() const;
    float Position() const;
    bool Enabled() const;
    int VolumePercent() const;
    EGunyuMusic Current() const;
    void SeekNearEndForQA();
private:
    struct FImpl;
    TUniquePtr<FImpl> Impl;
};
