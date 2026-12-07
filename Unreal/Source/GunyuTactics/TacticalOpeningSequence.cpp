#include "TacticalOpeningSequence.h"
#include "TacticalWidgets.h"
#include "Engine/Texture2D.h"
#include "Sound/SoundWave.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
#include "Rendering/DrawElements.h"
using namespace gunyuui;
void SOpeningSequence::Construct(const FArguments& A)
{
    World=A._World;OnFinished=A._OnFinished;SetCanTick(false);
    SetVisibility(TAttribute<EVisibility>::CreateLambda([this] { return IsActive() ? EVisibility::Visible:EVisibility::Collapsed; }));
    auto Movie=[this] { return !IsTitle() ? EVisibility::HitTestInvisible:EVisibility::Collapsed; };
    auto Title=[this] { return IsTitle() ? EVisibility::Visible:EVisibility::Collapsed; };
    auto Canvas=SNew(SCanvas);
    Canvas->AddSlot().Position(FVector2D(100,115)).Size(FVector2D(1380,38))
      [SNew(SBox).Visibility_Lambda(Movie)[Label([this] { return Timeline.Read().Era; },20,Gold)]];
    Canvas->AddSlot().Position(FVector2D(100,164)).Size(FVector2D(1380,110))
      [SNew(SBox).Visibility_Lambda(Movie)[Label([this] { return Timeline.Read().Heading; },46)]];
    Canvas->AddSlot().Position(FVector2D(100,660)).Size(FVector2D(1370,138))
      [SNew(SBox).Visibility_Lambda(Movie)[SNew(STextBlock).Font(gunyustyle::Font(30)).LineHeightPercentage(1.2f).ColorAndOpacity(Ink)
        .AutoWrapText(true).Text_Lambda([this] { return FText::FromString(Timeline.Read().Narration); })]];
    auto Identity=SNew(SVerticalBox).Visibility_Lambda(Title)
      + SVerticalBox::Slot().AutoHeight()[Label([] { return TEXT("群雄戦線"); },112,Gold)]
      + SVerticalBox::Slot().AutoHeight().Padding(8,0)[Label([] { return TEXT("名もなき軍師"); },38)]
      + SVerticalBox::Slot().AutoHeight().Padding(8,32)[Label([] { return TEXT("その一手が、歴史になる。"); },27)];
    Canvas->AddSlot().Position(FVector2D(124,230)).Size(FVector2D(1250,340))[Identity];
    Canvas->AddSlot().Position(FVector2D(136,650)).Size(FVector2D(760,58))
      [SNew(SHorizontalBox).Visibility_Lambda(Title)
       + SHorizontalBox::Slot().FillWidth(1)[Button([] { return TEXT("本編へ / Enter"); },[this] { Finish(); },[] { return true; },false,24)]
       + SHorizontalBox::Slot().FillWidth(1).Padding(18,0)[Button([] { return TEXT("もう一度見る"); },[this] { Start(); },[] { return true; },false,20)]];
    Canvas->AddSlot().Position(FVector2D(100,820)).Size(FVector2D(180,42))
      [Button([this] { return bAudioEnabled ? TEXT("音 ON"):TEXT("音 OFF"); },[this] { ToggleAudio(); },[] { return true; },false,18)];
    Canvas->AddSlot().Position(FVector2D(1160,820)).Size(FVector2D(340,42))
      [SNew(SBox).Visibility_Lambda([this] { return IsTitle() ? EVisibility::Collapsed:EVisibility::Visible; })
       [Button([] { return TEXT("スキップして本編へ / Esc"); },[this] { Finish(); },[] { return true; },false,18)]];
    Canvas->AddSlot().Position(FVector2D(310,829)).Size(FVector2D(780,30))
      [SNew(SBox).Visibility_Lambda(Title)[Label([] { return TEXT("史実を題材にした、名もなき軍師の物語。"); },14)]];
    ChildSlot[Canvas];if(A._StartActive)Start();
}
void SOpeningSequence::LoadAssets()
{
    if(bLoaded)return;bLoaded=true;
    const TCHAR* Paths[]={TEXT("/Game/Art/Opening/T_OpeningEmpireV1.T_OpeningEmpireV1"),
      TEXT("/Game/Art/Novel/T_CommandTentV2.T_CommandTentV2"),TEXT("/Game/Art/Novel/T_NightCampV2.T_NightCampV2"),
      TEXT("/Game/Art/Officers/T_LiuCutinV1.T_LiuCutinV1"),TEXT("/Game/Art/Officers/T_GuanCutinV1.T_GuanCutinV1"),
      TEXT("/Game/Art/Officers/T_ZhangCutinV1.T_ZhangCutinV1"),TEXT("/Game/Art/Novel/T_StrategistStandingV1.T_StrategistStandingV1")};
    for(int I=0;I<7;++I)
    {
        auto* Texture=LoadObject<UTexture2D>(nullptr,Paths[I]);Textures.Emplace(Texture);
        if(Texture)Texture->SetForceMipLevelsToBeResident(120.f);
        FSlateBrush B;B.SetResourceObject(Texture);B.DrawAs=ESlateBrushDrawType::Image;
        B.ImageSize=I<3 ? FVector2D(1672,941):FVector2D(1024,1536);Brushes.Add(MoveTemp(B));
    }
    Score.Reset(LoadObject<USoundWave>(nullptr,TEXT("/Game/Audio/S_OpeningDawnV1.S_OpeningDawnV1")));
}
bool SOpeningSequence::AssetsReady() const
{
    if(Textures.Num()!=7 || !Score.IsValid() || Score->GetDuration()<40)return false;
    for(const auto& T:Textures)if(!T.IsValid())return false;return true;
}
void SOpeningSequence::Start()
{
    StopAudio();LoadAssets();Timeline.Start();AudioAge=0;
    if(bAudioEnabled && Score.IsValid() && World.IsValid())
        Audio=UGameplayStatics::SpawnSound2D(World.Get(),Score.Get(),0.f);
}
bool SOpeningSequence::AudioPlaying() const
{ return Audio.IsValid() && Audio->IsPlaying(); }
void SOpeningSequence::Finish()
{
    if(!IsActive())return;Timeline.Finish();StopAudio();OnFinished.ExecuteIfBound();
}
void SOpeningSequence::StopAudio()
{ if(Audio.IsValid())Audio->FadeOut(.25f,0);Audio.Reset(); }
void SOpeningSequence::PauseAudio(bool Paused)
{ if(Audio.IsValid())Audio->SetPaused(Paused); }
void SOpeningSequence::ToggleAudio()
{
    bAudioEnabled=!bAudioEnabled;
    if(!bAudioEnabled)StopAudio();
    else if(IsActive() && Score.IsValid() && World.IsValid() && AudioAge<42)
        Audio=UGameplayStatics::SpawnSound2D(World.Get(),Score.Get(),0.f,1.f,AudioAge);
}
void SOpeningSequence::Advance(float Delta)
{
    if(!IsActive() || !FMath::IsFinite(Delta) || Delta<=0)return;
    Timeline.Advance(Delta);AudioAge+=Delta;
    if(Audio.IsValid())
    {
        const float Envelope=FMath::SmoothStep(0.f,1.3f,AudioAge)*(1-FMath::SmoothStep(36.f,42.f,AudioAge));
        Audio->SetVolumeMultiplier(.35f*Envelope);if(AudioAge>=42)StopAudio();
    }
}
int32 SOpeningSequence::OnPaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,FSlateWindowElementList& E,int32 L,const FWidgetStyle& Style,bool Enabled) const
{
    const auto R=Timeline.Read();const FVector2f Size=G.GetLocalSize();const auto* White=FCoreStyle::Get().GetBrush("WhiteBrush");
    auto Box=[&](int Layer,const FSlateBrush* Brush,FVector2f P,FVector2f Extent,FLinearColor Color)
    { FSlateDrawElement::MakeBox(E,L+Layer,G.ToPaintGeometry(Extent,FSlateLayoutTransform(P)),Brush,ESlateDrawEffect::None,Color); };
    Box(0,White,{0,0},Size,FLinearColor::Black);
    const float Zoom=1.06f+.055f*(Timeline.Time()/gunyuopening::Duration);
    const float VisualTime=Timeline.Time()+(R.bTitle ? FMath::Max(0.f,AudioAge-gunyuopening::Duration):0.f);
    const float Pan=FMath::Sin(VisualTime*.035f)*32;
    const int Background=R.Act==3 && !R.bTitle ? 2:0;
    if(Brushes.IsValidIndex(Background))Box(1,&Brushes[Background],{(Size.X-Size.X*Zoom)*.5f-Pan,(Size.Y-Size.Y*Zoom)*.5f},Size*Zoom,FLinearColor::White);
    if(!R.bTitle && R.Act==2)for(int I=0;I<3;++I)
        if(Brushes.IsValidIndex(I+3))Box(2,&Brushes[I+3],{180.f+I*410,210.f+10*FMath::Sin(R.Progress*2+I)}, {430,645},FLinearColor::White);
    if(!R.bTitle && R.Act==3 && Brushes.IsValidIndex(6))Box(2,&Brushes[6],{970.f-R.Progress*28,65},{520,780},FLinearColor::White);
    TArray<FSlateGradientStop> Shade;
    Shade.Emplace(FVector2f(0,0),FLinearColor(0,0,0,.25f));Shade.Emplace(FVector2f(0,Size.Y*.63f),FLinearColor(0,0,0,.12f));Shade.Emplace(FVector2f(0,Size.Y),FLinearColor(0,0,0,.95f));
    // Slate names the orientation of the stops: horizontal stops shade top to bottom.
    FSlateDrawElement::MakeGradient(E,L+3,G.ToPaintGeometry(),MoveTemp(Shade),Orient_Horizontal);
    if(R.bTitle)
    {
        TArray<FSlateGradientStop> ShadeTitle;
        ShadeTitle.Emplace(FVector2f(0,0),FLinearColor(0,0,0,.48f));ShadeTitle.Emplace(FVector2f(Size.X*.7f,0),FLinearColor(0,0,0,.08f));ShadeTitle.Emplace(FVector2f(Size.X,0),FLinearColor::Transparent);
        FSlateDrawElement::MakeGradient(E,L+3,G.ToPaintGeometry(),MoveTemp(ShadeTitle),Orient_Vertical);
    }
    for(int I=0;I<32;++I)
    {
        const float X=FMath::Fmod(I*137.f+VisualTime*(5+I%3),1600.f);
        const float Y=FMath::Fmod(I*89.f-VisualTime*9+1800.f,900.f);
        Box(4,White,{X,Y},{1.5f+I%2,2.5f+I%3},FLinearColor(1.f,.65f,.25f,.13f+.1f*FMath::Sin(I+VisualTime)));
    }
    Box(5,White,{0,0},{Size.X,64},FLinearColor(0,0,0,.91f));Box(5,White,{0,Size.Y-58},{Size.X,58},FLinearColor(0,0,0,.91f));
    Box(6,White,{0,0},Size,FLinearColor(0,0,0,1-R.Fade));
    FWidgetStyle ChildStyle=Style;ChildStyle.BlendColorAndOpacityTint(FLinearColor(1,1,1,R.Fade));
    return SCompoundWidget::OnPaint(Args,G,Cull,E,L+7,ChildStyle,Enabled);
}
