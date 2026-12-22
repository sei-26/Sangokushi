#pragma once
#include "TacticalOpeningTimeline.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
class UMediaPlayer;
class UMediaTexture;
class UMediaSoundComponent;
class UTexture2D;
class SOpeningSequence final : public SCompoundWidget
{
public:
    SOpeningSequence();
    SLATE_BEGIN_ARGS(SOpeningSequence) : _World(nullptr),_StartActive(false) {}
        SLATE_ARGUMENT(UWorld*, World)
        SLATE_ARGUMENT(bool, StartActive)
        SLATE_EVENT(FSimpleDelegate, OnFinished)
    SLATE_END_ARGS()
    void Construct(const FArguments&);
    ~SOpeningSequence();
    void Start();
    void Finish();
    void ShowTitle();
    void Advance(float Delta);
    void Seek(float Time);
    void StopAudio();
    void PauseAudio(bool Paused);
    void ToggleAudio();
    bool IsActive() const { return Timeline.IsActive(); }
    bool IsTitle() const { return Timeline.Read().bTitle; }
    bool AssetsReady() const;
    bool VideoReady() const;
    bool AudioPlaying() const;
    bool IsVideoPaused() const;
    float Time() const { return Timeline.Time(); }
    float DecoderTime() const;
    int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
    FReply OnMouseButtonDown(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
private:
    gunyuopening::FTimeline Timeline;
    FSimpleDelegate OnFinished;
    TWeakObjectPtr<UWorld> World;
    TStrongObjectPtr<UMediaPlayer> Player;
    TStrongObjectPtr<UMediaTexture> Texture;
    TStrongObjectPtr<UMediaSoundComponent> Sound;
    TStrongObjectPtr<UTexture2D> Poster;
    FSlateBrush VideoBrush,PosterBrush;
    bool bLoaded=false,bAudioEnabled=true,bPaused=false,bStarted=false,bOpenFailed=false;
    float PendingSeek=-1,LoadAge=0;
    FString MoviePath() const;
    void LoadAssets();
    void ApplySeek();
};
