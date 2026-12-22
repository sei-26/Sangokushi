#include "TacticalOpeningSequence.h"
#include "TacticalWidgets.h"
#include "Engine/Texture2D.h"
#include "MediaPlayer.h"
#include "MediaTexture.h"
#include "MediaSoundComponent.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Rendering/DrawElements.h"
using namespace gunyuui;
SOpeningSequence::SOpeningSequence()=default;
void SOpeningSequence::Construct(const FArguments& A)
{
    World=A._World;OnFinished=A._OnFinished;SetCanTick(false);
    SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return IsActive() ? EVisibility::Visible:EVisibility::Collapsed; }));
    auto Title=[this] { return IsTitle() ? EVisibility::Visible:EVisibility::Collapsed; };
    auto Canvas=SNew(SCanvas);
    auto TitleText=[](const TCHAR* Text,int Size,FLinearColor Color)
    {
        auto TextWidget=Label([Text] { return FString(Text); },Size,Color);
        TextWidget->SetShadowOffset(FVector2D(1,2));
        TextWidget->SetShadowColorAndOpacity(FLinearColor(0,0,0,.85f));
        return TextWidget;
    };
    auto Identity=SNew(SVerticalBox)
      .Visibility_Lambda([this] { return Time()>=gunyuopening::TitleReveal ? EVisibility::HitTestInvisible:EVisibility::Collapsed; })
      + SVerticalBox::Slot().AutoHeight()[TitleText(TEXT("群雄戦線"),86,Gold)]
      + SVerticalBox::Slot().AutoHeight().Padding(6,4)[TitleText(TEXT("名もなき軍師"),30,Ink)]
      + SVerticalBox::Slot().AutoHeight().Padding(6,28)[TitleText(TEXT("この乱世を、\n自らの策で終わらせる。"),25,Ink)];
    Canvas->AddSlot().Position(FVector2D(940,235)).Size(FVector2D(560,340))
      [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("NoBrush")).Padding(0)
       .ColorAndOpacity_Lambda([this] { return FLinearColor(1,1,1,FMath::SmoothStep(gunyuopening::TitleReveal,gunyuopening::TitleReveal+.7f,Time())); })[Identity]];
    Canvas->AddSlot().Position(FVector2D(900,650)).Size(FVector2D(620,58))
      [SNew(SHorizontalBox).Visibility_Lambda(Title)
       + SHorizontalBox::Slot().FillWidth(1)[Button([] { return TEXT("本編へ"); },[this] { Finish(); },[] { return true; },false,24)]
       + SHorizontalBox::Slot().FillWidth(1).Padding(18,0)[Button([] { return TEXT("もう一度見る"); },[this] { Start(); },[] { return true; },false,20)]];
    Canvas->AddSlot().Position(FVector2D(100,820)).Size(FVector2D(180,42))
      [Button([this] { return bAudioEnabled ? TEXT("音 ON"):TEXT("音 OFF"); },[this] { ToggleAudio(); },[] { return true; },false,18)];
    Canvas->AddSlot().Position(FVector2D(1160,35)).Size(FVector2D(340,42))
      [SNew(SBox).Visibility_Lambda([this] { return IsTitle() ? EVisibility::Collapsed:EVisibility::Visible; })
       [Button([] { return TEXT("タイトルへ / Esc"); },[this] { Finish(); },[] { return true; },false,18)]];
    Canvas->AddSlot().Position(FVector2D(100,730)).Size(FVector2D(1380,55))
      [SNew(SBox).Visibility_Lambda([this] { return !IsTitle() && !VideoReady() ? EVisibility::HitTestInvisible:EVisibility::Collapsed; })
       [Label([this] { return bOpenFailed || LoadAge>10 ? TEXT("映像を読み込めませんでした。本編へ進めます。"):TEXT("序幕を読み込んでいます……"); },22)]];
    ChildSlot[Canvas];if(A._StartActive)Start();
}
SOpeningSequence::~SOpeningSequence()
{
    if(Player.IsValid())Player->Close();
    if(Sound.IsValid()){Sound->Stop();Sound->DestroyComponent();}
}
FString SOpeningSequence::MoviePath() const
{ return FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("Movies/OriginOpeningV1.mp4")); }
void SOpeningSequence::LoadAssets()
{
    if(bLoaded)return;bLoaded=true;
    Poster.Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Art/Opening/T_OpeningEmpireV1.T_OpeningEmpireV1")));
    PosterBrush.SetResourceObject(Poster.Get());PosterBrush.DrawAs=ESlateBrushDrawType::Image;
    Player.Reset(NewObject<UMediaPlayer>());
    Player->PlayOnOpen=false;Player->SetLooping(false);
    Texture.Reset(NewObject<UMediaTexture>());
    Texture->AutoClear=false;Texture->SetMediaPlayer(Player.Get());Texture->UpdateResource();
    VideoBrush.SetResourceObject(Texture.Get());VideoBrush.DrawAs=ESlateBrushDrawType::Image;VideoBrush.ImageSize=FVector2D(1280,720);
    if(World.IsValid())
    {
        Sound.Reset(NewObject<UMediaSoundComponent>(World.Get()));
        Sound->SetMediaPlayer(Player.Get());Sound->RegisterComponentWithWorld(World.Get());
        Sound->SetVolumeMultiplier(bAudioEnabled ? 1.f:0.f);
    }
}
bool SOpeningSequence::AssetsReady() const
{ return Poster.IsValid() && Player.IsValid() && Texture.IsValid() && IFileManager::Get().FileSize(*MoviePath())>1000; }
bool SOpeningSequence::VideoReady() const
{ return Player.IsValid() && Player->IsReady() && Player->GetNumTracks(EMediaPlayerTrack::Video)>0; }
float SOpeningSequence::DecoderTime() const
{ return Player.IsValid() ? float(Player->GetTime().GetTotalSeconds()):0; }
bool SOpeningSequence::IsVideoPaused() const
{ return Player.IsValid() && Player->IsPaused(); }
bool SOpeningSequence::AudioPlaying() const
{ return bAudioEnabled && !bPaused && !IsTitle() && Player.IsValid() && Player->IsPlaying() && Sound.IsValid() && Sound->IsPlaying(); }
void SOpeningSequence::Start()
{
    StopAudio();LoadAssets();Player->Close();Timeline.Start();
    PendingSeek=-1;LoadAge=0;bPaused=bStarted=bOpenFailed=false;
    bOpenFailed=!Player->OpenFile(MoviePath());
    if(Sound.IsValid()){Sound->SetVolumeMultiplier(bAudioEnabled ? 1.f:0.f);Sound->Start();}
}
void SOpeningSequence::ShowTitle()
{
    PendingSeek=-1;
    Timeline.Seek(gunyuopening::Duration);
    StopAudio();
    if(Player.IsValid()) Player->Close();
}
void SOpeningSequence::Finish()
{
    if(!IsActive())return;Timeline.Finish();StopAudio();
    if(Player.IsValid())Player->Close();
    OnFinished.ExecuteIfBound();
}
void SOpeningSequence::StopAudio()
{ if(Sound.IsValid())Sound->Stop(); }
void SOpeningSequence::PauseAudio(bool Paused)
{
    bPaused=Paused;
    if(!Player.IsValid() || !VideoReady() || IsTitle())return;
    if(Paused){if(Player->IsPlaying())Player->Pause();}
    else if(bStarted && PendingSeek<0 && !Player->IsPlaying())Player->Play();
}
void SOpeningSequence::ToggleAudio()
{
    bAudioEnabled=!bAudioEnabled;
    // Mute the one muxed soundtrack without restarting video or speech.
    if(Sound.IsValid())Sound->SetVolumeMultiplier(bAudioEnabled ? 1.f:0.f);
}
void SOpeningSequence::ApplySeek()
{
    if(PendingSeek<0 || !VideoReady())return;
    if(Player->Seek(FTimespan::FromSeconds(FMath::Min(PendingSeek,gunyuopening::Duration-.1f))))
    {
        Timeline.Seek(PendingSeek);PendingSeek=-1;bStarted=true;
        if(bPaused || IsTitle())Player->Pause();else Player->Play();
    }
}
void SOpeningSequence::Seek(float Time)
{
    if(!FMath::IsFinite(Time))return;
    const float Clamped=FMath::Clamp(Time,0.f,gunyuopening::Duration);
    if(!FMath::IsNearlyEqual(Clamped,Timeline.Time(),.001f) || !bStarted)PendingSeek=Clamped;
    ApplySeek();
}
void SOpeningSequence::Advance(float Delta)
{
    if(!IsActive() || !FMath::IsFinite(Delta) || Delta<=0)return;
    LoadAge+=Delta;
    if(Sound.IsValid())Sound->UpdatePlayer();
    if(Player.IsValid() && Player->HasError())bOpenFailed=true;
    if(IsTitle() || !VideoReady())return;
    ApplySeek();
    if(!bStarted && !bPaused){bStarted=Player->Play();}
    if(bPaused)return;
    const float MediaTime=DecoderTime();
    // The decoder owns time. Loading, pauses and stalls cannot desynchronise speech.
    if(MediaTime>=gunyuopening::Duration-.15f || (Time()>gunyuopening::Duration-1 && MediaTime<Time()-1) ||
        (bStarted && !Player->IsPlaying() && !Player->IsPaused() && Time()>gunyuopening::Duration-1))
    { Timeline.Seek(gunyuopening::Duration);Player->Pause();StopAudio(); }
    else Timeline.Seek(MediaTime);
}
int32 SOpeningSequence::OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,FSlateWindowElementList& E,int32 L,const FWidgetStyle& Style,bool Enabled) const
{
    const FVector2f Size=G.GetLocalSize();const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    auto Box=[&](int Z,const FSlateBrush* B,FVector2f P,FVector2f Ext,FLinearColor C)
    { FSlateDrawElement::MakeBox(E,L+Z,G.ToPaintGeometry(Ext,FSlateLayoutTransform(P)),B,ESlateDrawEffect::None,C); };
    Box(0,White,{0,0},Size,FLinearColor::Black);
    if(VideoReady() && bStarted)
        Box(1,&VideoBrush,{0,0},Size,FLinearColor::White);
    else if(Poster.IsValid())
    {
        const float Scale=FMath::Max(Size.X/Poster->GetSizeX(),Size.Y/Poster->GetSizeY());
        const FVector2f Ext(Poster->GetSizeX()*Scale,Poster->GetSizeY()*Scale);
        Box(1,&PosterBrush,(Size-Ext)*.5f,Ext,FLinearColor::White);
        Box(2,White,{0,0},Size,FLinearColor(0,0,0,IsTitle() ? .48f:.7f));
    }
    // Captions and date are authored into the film. Controls live below their safe area.
    if(IsTitle())Box(3,White,{0,805},{Size.X,95},FLinearColor(0,0,0,.55f));
    return SCompoundWidget::OnPaint(Args,G,Cull,E,L+4,Style,Enabled);
}
