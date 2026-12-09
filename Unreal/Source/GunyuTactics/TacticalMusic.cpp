#include "TacticalMusic.h"
#include "TacticalPresentation.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/ConfigCacheIni.h"

EGunyuMusic ReadMusicScene(const FTacticalPresentation& P)
{
    if(P.Journey.bDebrief || P.bComplete || P.Journey.bComplete)
        return P.bWon ? EGunyuMusic::Encounter:EGunyuMusic::Council;
    if(P.bBattle)
        return P.bGrandBattle && P.Mission!=0 ? EGunyuMusic::GrandBattle:EGunyuMusic::Battle;
    return P.Journey.bPreparation ? EGunyuMusic::Council:EGunyuMusic::Encounter;
}
namespace
{
    const TCHAR* Names[]={TEXT("絢爛華麗 / 南雲莉翠"),TEXT("Shenxian / PeriTune"),TEXT("Wuxia3 / PeriTune"),TEXT("霊華ノ封刃 / Tak_mfk")};
    const TCHAR* Keys[]={TEXT("Kenran"),TEXT("Shenxian"),TEXT("Wuxia3"),TEXT("Reika")};
    constexpr float Crossfade=2.5f;
    constexpr const TCHAR* ConfigSection=TEXT("Gunyu.Music");
}
struct FGunyuMusic::FImpl
{
    TWeakObjectPtr<UWorld> World;
    TStrongObjectPtr<USoundWave> Waves[4];
    TStrongObjectPtr<UAudioComponent> Voices[2];
    int Track[2]={-1,-1},Active=-1,Starts=0;
    float Age[2]={0,0},Weight[2]={0,0},Volume=.6f,Envelope=1;
    bool bEnabled=true;
    EGunyuMusic Scene=EGunyuMusic::Silence;
    void Save()
    {
        GConfig->SetBool(ConfigSection,TEXT("Enabled"),bEnabled,GGameUserSettingsIni);
        GConfig->SetFloat(ConfigSection,TEXT("Volume"),Volume,GGameUserSettingsIni);
        GConfig->Flush(false,GGameUserSettingsIni);
    }
    bool Start(int Slot,int Song,float Offset=0)
    {
        if(!World.IsValid() || !Waves[Song].IsValid())return false;
        if(Voices[Slot].IsValid()){Voices[Slot]->Stop();Voices[Slot]->DestroyComponent();Voices[Slot].Reset();}
        auto* Audio=UGameplayStatics::SpawnSound2D(World.Get(),Waves[Song].Get(),0.f,1.f,Offset,nullptr,false,false);
        if(!Audio)return false;
        Voices[Slot].Reset(Audio);Track[Slot]=Song;Age[Slot]=Offset;Weight[Slot]=0;Active=Slot;++Starts;
        return true;
    }
};
FGunyuMusic::FGunyuMusic(UWorld* World):Impl(MakeUnique<FImpl>())
{
    Impl->World=World;
    GConfig->GetBool(ConfigSection,TEXT("Enabled"),Impl->bEnabled,GGameUserSettingsIni);
    GConfig->GetFloat(ConfigSection,TEXT("Volume"),Impl->Volume,GGameUserSettingsIni);
    Impl->Volume=FMath::Clamp(Impl->Volume,.2f,1.f);
    for(int I=0;I<4;++I)
    {
        const FString Path=FString::Printf(TEXT("/Game/Audio/SelectedMusic/S_Music_%s.S_Music_%s"),Keys[I],Keys[I]);
        Impl->Waves[I].Reset(LoadObject<USoundWave>(nullptr,*Path));
    }
    if(!Ready())UE_LOG(LogTemp,Warning,TEXT("GUNYU_MUSIC: supplied tracks missing; run import_selected_music.py"));
}
FGunyuMusic::~FGunyuMusic()
{
    for(auto& Voice:Impl->Voices)if(Voice.IsValid()){Voice->Stop();Voice->DestroyComponent();}
}
void FGunyuMusic::Update(EGunyuMusic Scene,float Delta,bool Duck,bool Suspended)
{
    auto& M=*Impl;
    if(!FMath::IsFinite(Delta) || Delta<0)return;
    const bool Pause=Suspended || Scene==EGunyuMusic::Silence;
    for(auto& V:M.Voices)if(V.IsValid())V->SetPaused(Pause);
    if(Pause)return;
    const float D=FMath::Min(Delta,.25f);
    const int Song=static_cast<int>(Scene);
    if(Song<0 || Song>=4)return;
    if(M.Scene!=Scene || M.Active<0)
    {
        int Reuse=-1;
        for(int I=0;I<2;++I)if(M.Track[I]==Song && M.Voices[I].IsValid() && M.Voices[I]->IsPlaying())Reuse=I;
        if(Reuse>=0)M.Active=Reuse;
        else
        {
            const int Slot=M.Weight[0]<=M.Weight[1] ? 0:1;
            if(!M.Start(Slot,Song))return;
        }
        M.Scene=Scene;
    }
    // A second voice overlaps the natural end with the next play of the same track.
    if(M.Active>=0 && M.Age[M.Active]>=M.Waves[Song]->Duration-Crossfade)
        M.Start(1-M.Active,Song);
    M.Envelope=FMath::FInterpConstantTo(M.Envelope,Duck ? .42f:1.f,D,Duck ? 3.f:.7f);
    for(int I=0;I<2;++I)
    {
        if(!M.Voices[I].IsValid())continue;
        M.Age[I]+=Delta;
        M.Weight[I]=FMath::FInterpConstantTo(M.Weight[I],I==M.Active ? 1.f:0.f,D,1.f/Crossfade);
        M.Voices[I]->SetVolumeMultiplier(M.bEnabled ? M.Volume*M.Envelope*M.Weight[I]:0.f);
        if(I!=M.Active && M.Weight[I]<=0)
        {M.Voices[I]->Stop();M.Voices[I]->DestroyComponent();M.Voices[I].Reset();M.Track[I]=-1;}
    }
}
void FGunyuMusic::Toggle(){Impl->bEnabled=!Impl->bEnabled;Impl->Save();}
void FGunyuMusic::CycleVolume(){Impl->Volume=Impl->Volume>=.99f ? .2f:FMath::Min(1.f,Impl->Volume+.2f);Impl->Save();}
FString FGunyuMusic::SettingsLabel() const {return FString::Printf(TEXT("BGM %s"),Impl->bEnabled ? TEXT("ON"):TEXT("OFF"));}
FString FGunyuMusic::NowPlaying() const
{return Impl->Scene==EGunyuMusic::Silence ? TEXT("場面に合わせて演奏"):Names[static_cast<int>(Impl->Scene)];}
bool FGunyuMusic::Ready() const {for(const auto& W:Impl->Waves)if(!W.IsValid() || W->Duration<30)return false;return true;}
int FGunyuMusic::PlayingCount() const {int N=0;for(const auto& V:Impl->Voices)if(V.IsValid() && V->IsPlaying())++N;return N;}
int FGunyuMusic::StartCount() const{return Impl->Starts;}
float FGunyuMusic::Gain() const {float G=0;for(const auto& V:Impl->Voices)if(V.IsValid())G+=V->VolumeMultiplier;return G;}
float FGunyuMusic::Position() const {return Impl->Active<0 ? 0:Impl->Age[Impl->Active];}
bool FGunyuMusic::Enabled() const{return Impl->bEnabled;}
int FGunyuMusic::VolumePercent() const{return FMath::RoundToInt(Impl->Volume*100);}
EGunyuMusic FGunyuMusic::Current() const{return Impl->Scene;}
void FGunyuMusic::SeekNearEndForQA()
{
    if(Impl->Active<0)return;
    const int Song=static_cast<int>(Impl->Scene);
    Impl->Start(Impl->Active,Song,Impl->Waves[Song]->Duration-Crossfade-.5f);
    Impl->Weight[Impl->Active]=1;
}
