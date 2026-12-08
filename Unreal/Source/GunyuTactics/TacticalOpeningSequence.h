#pragma once
#include "TacticalOpeningTimeline.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
class UAudioComponent;
class UTexture2D;
class USoundWave;
class SOpeningSequence final : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SOpeningSequence) : _World(nullptr),_StartActive(false) {}
        SLATE_ARGUMENT(UWorld*, World)
        SLATE_ARGUMENT(bool, StartActive)
        SLATE_EVENT(FSimpleDelegate, OnFinished)
    SLATE_END_ARGS()
    void Construct(const FArguments&);
    void Start();
    void Finish();
    void Advance(float Delta);
    void Seek(float Time) { Timeline.Seek(Time); }
    void StopAudio();
    void PauseAudio(bool Paused);
    void ToggleAudio();
    bool IsActive() const { return Timeline.IsActive(); }
    bool IsTitle() const { return Timeline.Read().bTitle; }
    bool AssetsReady() const;
    bool AudioPlaying() const;
    float Time() const { return Timeline.Time(); }
    int32 RescueCueCount() const { return PlayedRescueCues; }
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
private:
    gunyuopening::FTimeline Timeline;
    FSimpleDelegate OnFinished;
    TWeakObjectPtr<UWorld> World;
    TWeakObjectPtr<UAudioComponent> Audio;
    TStrongObjectPtr<USoundWave> Score;
    TArray<TStrongObjectPtr<USoundWave>> RescueSounds;
    TArray<TWeakObjectPtr<UAudioComponent>> CueAudio;
    TArray<TStrongObjectPtr<UTexture2D>> Textures;
    TArray<FSlateBrush> Brushes;
    bool bLoaded=false,bAudioEnabled=true;
    float AudioAge=0;
    uint8 CueMask=0;
    int32 PlayedRescueCues=0;
    void LoadAssets();
    void AdvanceRescueAudio(float Before,float After);
};
