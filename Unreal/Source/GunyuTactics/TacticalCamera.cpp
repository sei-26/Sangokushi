#include "TacticalTrial.h"
#include "TacticalSceneryLayout.h"
#include "Camera/CameraActor.h"
#include "TacticalWidgets.h"
#include "TacticalBattleResponse.h"
#include "TacticalActionFocus.h"
#include "JourneyMission.hpp"
#include "Widgets/SCanvas.h"
#include "Widgets/SBoxPanel.h"
using namespace gunyuui;

FVector ATacticalController::CameraOffset(float Radius) const
{
    const float Yaw=FMath::DegreesToRadians(CameraYaw),Tilt=FMath::DegreesToRadians(CameraElevation);
    return FVector(FMath::Cos(Yaw)*FMath::Cos(Tilt),FMath::Sin(Yaw)*FMath::Cos(Tilt),FMath::Sin(Tilt))*Radius;
}
void ATacticalController::ResetBattleCamera()
{
    CameraYaw=90;CameraElevation=48.f;CameraPreset=0;
    Focus=FVector(1600,1400,0);Distance=4300;
    // Centre the wide front in the space left of the orders and above the report.
    if(Field && Field->Presentation().bGrandBattle)
        Focus=FVector(2370,Field->Presentation().Mission==frontline::CoalitionMission ? 1400:1570,0);
}
void ATacticalController::CycleCameraView()
{
    const bool LeavingVista=CameraPreset==3;
    CameraPreset=(CameraPreset+1)%4;
    if(CameraPreset==3) { BeforeVistaFocus=Focus;VistaMission=Field->Presentation().Mission;Focus=TacticalMap::SceneryLayout(VistaMission).VistaFocus; }
    else if(LeavingVista) Focus=BeforeVistaFocus;
    const float Yaws[]={90,125,90,90},Tilts[]={48.f,40,72,32},Ranges[]={2800,2800,3900,5500};
    CameraYaw=Yaws[CameraPreset];CameraElevation=Tilts[CameraPreset];Distance=Ranges[CameraPreset];
    if(CameraPreset==3) Distance=TacticalMap::SceneryLayout(Field->Presentation().Mission).VistaDistance;
}
void ATacticalController::FocusSelectedOfficer()
{
    const auto& Units=Field->VisualUnits();const int Id=Field->Presentation().Selected;
    if(!Units.IsValidIndex(Id) || Units[Id].Id<0 || Units[Id].Troops<=0) return;
    // Always use the displayed observation, including during a battle animation.
    Focus=Units[Id].Position;Distance=FMath::Min(Distance,2600.f);
}
void ATacticalController::UpdateBattleCamera(float Delta,bool bBlocked)
{
    const auto& Presentation=Field->Presentation();
    if(!Presentation.bGrandBattle || !Presentation.bBattle) GrandCameraMission=-1;
    else if(GrandCameraMission!=Presentation.Mission)
    {
        ResetBattleCamera();GrandCameraMission=Presentation.Mission;
    }
    // Reframe a newly reached battle once. Panning within its vista is preserved.
    if(CameraPreset==3 && VistaMission!=Field->Presentation().Mission)
    {
        VistaMission=Field->Presentation().Mission;
        const auto Layout=TacticalMap::SceneryLayout(VistaMission);
        Focus=Layout.VistaFocus;Distance=Layout.VistaDistance;
    }
    const bool OverUI=IsPointerOverInterface();
    if(!bBlocked)
    {
        if(WasInputKeyJustPressed(EKeys::K) || WasInputKeyJustPressed(EKeys::J) || WasInputKeyJustPressed(EKeys::U) || WasInputKeyJustPressed(EKeys::P) ||
            WasInputKeyJustPressed(EKeys::Home) || IsInputKeyDown(EKeys::Left) || IsInputKeyDown(EKeys::Right) || IsInputKeyDown(EKeys::Up) || IsInputKeyDown(EKeys::Down) ||
            (!OverUI && (WasInputKeyJustPressed(EKeys::MiddleMouseButton) || WasInputKeyJustPressed(EKeys::MouseScrollUp) || WasInputKeyJustPressed(EKeys::MouseScrollDown))))
            Field->DismissGrandMoment();
        if(WasInputKeyJustPressed(EKeys::O)) bTacticCinema=!bTacticCinema;
        if(WasInputKeyJustPressed(EKeys::K)) CycleCameraView();
        if(WasInputKeyJustPressed(EKeys::J)) FocusSelectedOfficer();
        if(WasInputKeyJustPressed(EKeys::U)) FocusMissionObjective();
        if(WasInputKeyJustPressed(EKeys::P)) FocusSelectedDuty();
        if(WasInputKeyJustPressed(EKeys::Home)) ResetBattleCamera();
        if(!OverUI && WasInputKeyJustPressed(EKeys::MouseScrollUp)) Distance-=220;
        if(!OverUI && WasInputKeyJustPressed(EKeys::MouseScrollDown)) Distance+=220;
        float X=0,Y=0;const bool HasCursor=GetMousePosition(X,Y);
        if(!OverUI && WasInputKeyJustPressed(EKeys::MiddleMouseButton) && HasCursor)
        { bOrbitDragging=true;PreviousOrbitCursor=FVector2D(X,Y); }
        if(bOrbitDragging && IsInputKeyDown(EKeys::MiddleMouseButton) && HasCursor)
        {
            const FVector2D Motion=FVector2D(X,Y)-PreviousOrbitCursor;PreviousOrbitCursor=FVector2D(X,Y);
            CameraYaw+=Motion.X*.18f;CameraElevation-=Motion.Y*.12f;CameraPreset=-1;
        }
        else bOrbitDragging=false;
        const float Angle=FMath::DegreesToRadians(CameraYaw),Speed=FMath::Min(Delta,.1f)*Distance*.45f;
        const FVector Forward(-FMath::Cos(Angle),-FMath::Sin(Angle),0),Right(FMath::Sin(Angle),-FMath::Cos(Angle),0);
        if(IsInputKeyDown(EKeys::Left)) Focus-=Right*Speed;
        if(IsInputKeyDown(EKeys::Right)) Focus+=Right*Speed;
        if(IsInputKeyDown(EKeys::Up)) Focus+=Forward*Speed;
        if(IsInputKeyDown(EKeys::Down)) Focus-=Forward*Speed;
    }
    else bOrbitDragging=false;
    Distance=FMath::Clamp(Distance,800.f,5500.f);
    CameraElevation=FMath::Clamp(CameraElevation,32.f,76.f);CameraYaw=FMath::UnwindDegrees(CameraYaw);
    Focus.X=FMath::Clamp(Focus.X,200.,3000.);Focus.Y=FMath::Clamp(Focus.Y,200.,2400.);
    ViewDistance=FMath::FInterpTo(ViewDistance,Distance,FMath::Min(Delta,.1f),10.f);
    FVector ViewFocus=Focus;float Radius=ViewDistance,Tilt=CameraElevation;
    ApplyTacticCamera(ViewFocus,Radius,Tilt);
    ApplyGrandMomentCamera(ViewFocus,Radius,Tilt);
    float PresentedYaw=CameraYaw;
    const auto Action=Field->ReadActionFocus();const auto Cinema=Field->ReadTacticCinema();
    if(bTacticCinema && !bSaveMenuOpen && !bBattleLogOpen && !bMarchPlanOpen && !bTacticPickerOpen && Action.bActive && Action.bHasTarget)
    {
        const auto& Units=Field->VisualUnits();
        const FVector Facing=Units[Action.Target].Position-Units[Action.Actor].Position;
        if(!Facing.IsNearlyZero()) PresentedYaw+=FMath::FindDeltaAngleDegrees(CameraYaw,Facing.Rotation().Yaw+65)*Cinema.CameraWeight;
    }
    const float Yaw=FMath::DegreesToRadians(PresentedYaw),Elevation=FMath::DegreesToRadians(Tilt);
    const FVector Offset(FMath::Cos(Yaw)*FMath::Cos(Elevation)*Radius,FMath::Sin(Yaw)*FMath::Cos(Elevation)*Radius,FMath::Sin(Elevation)*Radius);
    BattleCamera->SetActorLocation(ViewFocus+Offset);BattleCamera->SetActorRotation((-Offset).Rotation());
    Field->SetActionView(BattleCamera->GetActorLocation());
    UpdateTacticLens();
    const auto Cue=Field->ReadTacticCinema();
    if(CinematicIntro) CinematicIntro->SetRenderOpacity(Cue.Intro);
    if(CinematicResult) CinematicResult->SetRenderOpacity(Cue.Impact);
    if(CinematicRelay) CinematicRelay->SetRenderOpacity(gunyuresponse::Read(Field->CurrentBeat(),Field->VisualUnits(),Field->BeatProgress()).Weight);
    if(MissionMomentPanel) MissionMomentPanel->SetRenderOpacity(Field->ReadMissionResponse().Weight);
    if(GrandMomentPanel) GrandMomentPanel->SetRenderOpacity(Field->ReadGrandMoment().Weight);
    LabelLayoutFrame=MAX_uint64;
}
void ATacticalController::BuildCameraInterface(TSharedRef<SCanvas> Canvas)
{
    auto Controls=SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight()[SNew(SHorizontalBox)
          + SHorizontalBox::Slot().FillWidth(1).Padding(0,0,6,0)[Button([this]
            { const TCHAR* Names[]={TEXT("標準"),TEXT("臨場"),TEXT("俯瞰"),TacticalMap::SceneryLayout(Field->Presentation().Mission).ViewName};return FString(TEXT("視点 "))+(CameraPreset<0 ? TEXT("自由") : Names[CameraPreset])+TEXT(" / K"); },[this] { CycleCameraView(); },[] { return true; },true)]
          + SHorizontalBox::Slot().FillWidth(1)[Button([this]
            {
                const auto& U=Field->VisualUnits();const int Id=Field->Presentation().Selected;
                return U.IsValidIndex(Id) && U[Id].Troops>0 ? U[Id].Name+TEXT("へ寄る J"):FString(TEXT("選択隊へ J"));
            },[this] { FocusSelectedOfficer(); },[this]
            {
                const auto& U=Field->VisualUnits();const int Id=Field->Presentation().Selected;
                return U.IsValidIndex(Id) && U[Id].Id>=0 && U[Id].Troops>0;
            },true)]]
        + SVerticalBox::Slot().AutoHeight().Padding(0,4,0,0)[SNew(SHorizontalBox)
          + SHorizontalBox::Slot().FillWidth(1).Padding(0,0,6,0)[Button([] { return TEXT("全景 Home"); },[this] { ResetBattleCamera(); },[] { return true; },true)]
          + SHorizontalBox::Slot().FillWidth(1)[Button([this] { return bTacticCinema ? TEXT("演出ON O") : TEXT("演出OFF O"); },[this] { bTacticCinema=!bTacticCinema; },[] { return true; },true)]]
        + SVerticalBox::Slot().AutoHeight().Padding(0,5,0,0)[Label([] { return TEXT("中ドラッグで回転 ／ ホイールで拡大"); },11)];
    auto Panel=SNew(STacticalChrome).Padding(8)
        .Visibility_Lambda([this] { return Field->Presentation().bBattle && !Field->IsPlaying() && !bTacticPickerOpen ? EVisibility::Visible : EVisibility::Collapsed; })[Controls];
    InputPanels.Add(Panel);Canvas->AddSlot().Position_Lambda([this] { return Field->bRealtimeCommand && bDetailedBattle ? FVector2D(gunyulayout::CommandOrigin.X-332,174):FVector2D(gunyulayout::CommandOrigin.X,704); })
        .Size_Lambda([this] { return FVector2D(Field->bRealtimeCommand && bDetailedBattle ? 316:gunyulayout::CommandSize.X,104); })[Panel];
}
