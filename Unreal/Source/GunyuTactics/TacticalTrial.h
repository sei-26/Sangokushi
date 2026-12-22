#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Actor.h"
#include "InputCoreTypes.h"
#include "TacticalPresentation.h"
#include "TacticalActivity.h"
#include "TacticalMapLabelLayout.h"
#include <vector>
#include <cstdint>
#include "TacticalTrial.generated.h"

class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class ACameraActor;
struct FJourneyState;
namespace gunyuinfantry { struct FBatches; }
struct FChainReview;
struct FChainDesk;
namespace frontline { class StrategistJourney; struct JourneyWatchSnapshot; }
namespace gunyuresponse { struct FRead; }
namespace gunyumission { struct FSignals; }
namespace TacticalMap { struct FSurface; }
namespace gunyufocus { struct FRead; }
struct FJourneyDeleter
{
    void operator()(FJourneyState* Value) const;
};

UCLASS()
class GUNYUTACTICS_API ATacticalField : public AActor
{
    GENERATED_BODY()
public:
    ATacticalField();
    virtual ~ATacticalField() override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void OnConstruction(const FTransform& Transform) override;
#if WITH_EDITOR
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
    UPROPERTY(EditAnywhere, Category="Trial|Scenario", meta=(ClampMin="0", ClampMax="2"))
    int32 FirstMission = 0;
    UPROPERTY(EditAnywhere, Category="Trial|Scenario", meta=(ClampMin="0", ClampMax="2"))
    int32 EnemyPolicy = 0;
    UPROPERTY(EditAnywhere, Category="Trial|Scenario")
    bool bStartWithCouncil = true;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> TerrainMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> WaterMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> FortressMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> DistantMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> AllyMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> EnemyMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> FoliageMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> ObjectiveMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> FoliageMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> RockMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> ArmourMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> WarHelmetMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> ShieldMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> InfantryClothMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> InfantryHeadMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> CommanderBeardMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> CommanderCapeMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> GrassMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> GateRoofMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> SpearheadMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> CommanderSwordMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> CommanderGlaiveMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> CommanderSerpentMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> CartWheelMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> StandardMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UMaterialInterface> RockMaterial;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> PalisadeMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> WatchtowerMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> TentMesh;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    TObjectPtr<class UStaticMesh> SupplyCrateMesh;
    void SelectAt(int Tile);
    void CommandAt(int Tile);
    void AppendWaypointAt(int Tile);
    void Action(FKey Key);
    void Issue(ETacticalCommand Command);
    bool CanIssue(ETacticalCommand Command) const;
    FString PatronLabel(bool Guest) const;
    void PickPatron(bool Guest);
    FString TacticReservationBlockReason(int Candidate=-2) const;
    void SelectOfficer(int Index);
    void PreferOpeningOfficer(int Officer);
    void DismissOpeningOrder();
    void SelectTactic(int Id);
    void EditOrder(int Index, int Direction);
    void ClickTile(int Tile);
    const FTacticalPresentation& Presentation() const;
    FString Summary() const;
    FString Detail() const;
    bool SmokeTest();
    bool PlaybackSmokeTest();
    bool JourneySmokeTest();
    bool StoryPromiseSmokeTest();
    bool TacticRepertoireSmokeTest();
    bool ComboSmokeTest();
    bool TacticAvailabilitySmokeTest();
    bool BattlefieldTacticsSmokeTest();
    void PrepareBattlefieldPreview(int Variant);
    bool EnemyDoctrineSmokeTest();
    void PrepareEnemyDoctrinePreview(int Variant);
    bool GuardControlSmokeTest();
    bool TacticTargetSmokeTest();
    void PrepareTacticTargetPreview(int Variant);
    bool SelectNextTacticTarget();
    bool CanCompareTacticPositions() const;
    bool UseCommandFocus(const FTacticalPresentation::FCommandFocus& Expected);
    bool UseColumnAid(int Officer,int Turn,int Revision);
    bool UseCampaignCouncil(const FTacticalPresentation::FCouncilProposal& Expected);
    void TogglePlaytest();
    void FinishPlaytest();
    void SamplePlaytest(float Delta,bool bInMenu);
    void MarkPlaytest(const FString& Kind);
    FString PlaytestStatus() const;
    bool CanRatePlaytest() const;
    int PlaytestFeedback(int Question) const;
    bool RatePlaytest(int Question,int Answer);
    bool PrepareStrategyExperiencePreview(int View);
    bool StrategyExperienceSmokeTest();
    bool PrepareXuzhouPreview(int View);
    bool XuzhouSmokeTest();
    bool BeginTacticPositionComparison();
    void SelectTacticPosition(int Tile);
    bool CommitTacticPosition();
    bool TacticPositionSmokeTest();
    void PrepareTacticPositionPreview(int Variant);
    void SelectReliefOfficer(int Officer);
    bool CommitRelief();
    bool CanStopReliefDeparture() const;
    bool CanQueueReliefApproach() const;
    bool QueueReliefApproach();
    bool CanQueueGuardedReliefApproach() const;
    bool QueueGuardedReliefApproach();
    bool CoordinatedReliefSmokeTest();
    void PrepareCoordinatedReliefPreview(int Variant);
    bool ReliefApproachSmokeTest();
    void PrepareReliefApproachPreview(int Variant);
    void StopReliefDeparture();
    bool ReliefReadinessSmokeTest();
    void PrepareReliefReadinessPreview(int Variant);
    bool ReliefSmokeTest();
    void PrepareReliefPreview(int Variant);
    void PrepareReliefStoryPreview(int Variant);
    void PrepareGuardControlPreview(bool bSpent);
    void PrepareTacticAvailabilityPreview(bool bUsedSignature);
    void PrepareBattleStoryPreview(bool bCostly);
    bool EnemyReadSmokeTest();
    bool VisualGeometrySmokeTest();
    bool MapDetailSmokeTest();
    bool BackdropSmokeTest();
    bool InfantryMotionSmokeTest();
    bool ActivityReadSmokeTest();
    bool SpectacleSmokeTest();
    bool ChainReviewSmokeTest();
    bool HasChainReview() const;
    FChainReview ReadChainReview() const;
    bool RealtimeSmokeTest();
    bool AutoBattleSmokeTest();
    bool GrandBattleSmokeTest();
    bool EpicCampaignSmokeTest();
    bool CanChoosePreludePlan() const;
    bool CanChooseFirstRoad() const;
    bool ChooseFirstRoad(int Choice);
    void RevealFirstReply();
    bool UseFirstStrike(int ExpectedVersion,int ExpectedTarget);
    bool FirstExperienceSmokeTest();
    bool AmbushCallSmokeTest();
    bool PrepareAmbushCallPreview(bool bReady);
    bool StrategicDepthSmokeTest();
    bool PrepareStrategicDepthPreview(int Phase);
    FString PreludePlanLabel(int Choice) const;
    bool ChoosePreludePlan(int Choice);
    int PreludeOpeningOfficer() const;
    FCouncilStageExchange ReadPreludeCouncil(int Choice) const;
    bool CoalitionGrandSmokeTest();
    bool CanFireManualTactics() const;
    bool FireManualTactics();
    FGrandMoment ReadGrandMoment() const;
    void DismissGrandMoment();
    bool GrandMomentSmokeTest();
    bool PrepareGrandMomentPreview(int Kind);
    void BuildCoalitionBattlePresentation();
    bool PrepareEpicPreludePreview(int Phase);
    bool PrepareGrandBattlePreview(int Mission,int Phase,int Approach=0);
    bool CanUseGrandApproach() const;
    bool UseGrandApproach(int Index);
    bool IssueMissionMarch(const FTacticalPresentation::FMissionMarch& Expected);
    bool MissionMarchSmokeTest();
    bool PrepareDecisionPausePreview(bool bAlerts);
    void BuildDecisionBrief();
    bool UseDecisionBrief(const FTacticalPresentation::FDecisionBrief& Expected,bool bTakeover,int Officer=-1);
    bool DecisionBriefSmokeTest();
    bool PrepareDecisionBriefPreview(int Kind);
    bool PrepareCampaignArcPreview(int Phase);
    bool CampaignArcSmokeTest();
    bool CommandFocusSmokeTest();
    bool PacingDecisionSmokeTest();
    bool WarCampaignSmokeTest();
    bool PrepareWarCampaignPreview(int Phase);
    bool PreparePacingDecisionPreview(int Phase);
    bool PrepareCommandFocusPreview(int Phase);
    bool BattleChoicesSmokeTest();
    bool UseBattleChoice(int Index,int ExpectedVersion);
    bool UseSupportChoice(int Index,int ExpectedVersion);
    bool SupportChoicesSmokeTest();
    bool SupportActionsSmokeTest();
    bool SupportCombinationSmokeTest();
    bool IsAutoBattle() const;
    void StopAutoBattle();
    bool ChainSignalSmokeTest();
    bool BattleWatchSmokeTest();
    bool MarchPlanSmokeTest();
    bool OpeningUpgradeSmokeTest();
    bool SaveSessionSmokeTest();
    bool ChainPresentationSmokeTest();
    bool TacticCinemaSmokeTest();
    FCouncilStageExchange ReadCouncilExchange(int Voice,int Decision=0) const;
    FString PlanningDutyProblem(int Officer,int Tile,int Kind) const;
    bool AssignPlanningDuty(int Officer,int Tile,int Kind);
    bool ExportSession(std::vector<std::uint8_t>&) const;
    bool ImportSession(const std::vector<std::uint8_t>&);
    void CheckpointJourney(bool bForce=false);
    void PrepareOpeningPreview(bool bDebrief);
    void PrepareMarchPreview();
    void PrepareBattleWatchPreview();
    void AdvanceRealtime(float Delta);
    bool RealtimePaused() const;
    void ToggleThreatOverlay();
    void AdvancePresentation(float Delta);
    bool IsPlaying() const;
    gunyuresponse::FRead ReadMissionResponse() const;
    gunyumission::FSignals ReadMissionSignals() const;
    bool MissionMomentsSmokeTest();
    bool MissionCreditSmokeTest();
    bool DefenseSmokeTest();
    const TArray<FVisualUnit>& VisualUnits() const;
    const FBattleBeat* CurrentBeat() const;
    float BeatProgress() const;
    FString CueTitle() const;
    FString CueReason() const;
    FUnitActivity ReadUnitActivity(int Id) const;
    FTacticCinematicRead ReadTacticCinema() const;
    gunyufocus::FRead ReadActionFocus() const;
    void SetActionView(FVector Camera);
    bool ActionReadabilitySmokeTest();
    static FVector TileLocation(int Tile);
    float SurfaceHeight(FVector Point) const;
    FVector SurfaceLocation(int Tile) const;
    int PickSurfaceTile(FVector Origin, FVector Direction) const;
    UPROPERTY(EditAnywhere, Category="Trial|Presentation", meta=(ClampMin="0.5", ClampMax="2.0"))
    float PlaybackSpeed = 1.0f;
    UPROPERTY(EditAnywhere, Category="Trial|Presentation", meta=(ClampMin="0", ClampMax="1"))
    float EffectsVolume = 0.45f;
    UPROPERTY(EditAnywhere, Category="Trial|Presentation")
    bool bReadableFoliage = true;
    UPROPERTY(EditAnywhere, Category="Trial|Art")
    bool bReadableStandards = true;
    UPROPERTY(EditAnywhere, Category="Trial|Scenario")
    bool bRealtimeCommand = false;
    UPROPERTY(EditAnywhere, Category="Trial|Scenario")
    bool bStartOnStandardDifficulty = false;
    UPROPERTY(EditAnywhere, Category="Trial|Scenario")
    bool bLegacyJourney = false;
    UPROPERTY(EditAnywhere,Category="Trial|Campaign")
    bool bGrandHistoricalBattles = true;
    UPROPERTY(EditAnywhere, Category="Trial|Scenario")
    bool bPauseOnBattleAlert = true;
private:
    TUniquePtr<FJourneyState, FJourneyDeleter> State;
    friend struct FChainDesk;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Ground;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Soldiers;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Enemies;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Trees;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Trunks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rocks;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Grass;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Buildings;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Roofs;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Houses;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Palisades;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Watchtowers;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Tents;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SupplyCrates;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Stonework;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CityWalls;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CityTimber;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CityRoofs;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> FieldBanners;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> FoliageInstance;
    TWeakObjectPtr<class UMaterialInterface> FoliageInstanceSource;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Markers;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Helmets;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Armour;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> WarHelmets;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Shields;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Weapons;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Faces;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SculptedHeads;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CommanderBeards;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CommanderCapes;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Dust;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Limbs;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Spearheads;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CommanderSwords;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CommanderGlaives;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CommanderSerpents;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CartWheels;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> CavalryHorses;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Standards;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Effects;
    UPROPERTY() TObjectPtr<class UAudioComponent> CueAudio;
    TArray<FVisualUnit> ObserveUnits() const;
    void QueueAction(EBattleCue Kind, int Actor, int Target, const TArray<FVisualUnit>& Before,FMissionProgress MissionBefore={});
    void QueueChain(const TArray<FVisualUnit>& Before,FMissionProgress MissionBefore={});
    void DispatchQueuedChain();
    void BeginPlayback();
    void FinishPlayback(bool bShowMissionResponse=true);
    void PublishMissionSignals();
    FMissionProgress CaptureMissionProgress() const;
    void PublishGrandMoment();
    void PublishDecisionMoment();
    FString ReadCampaignCarryover() const;
    void AttachMissionCredit(FBattleBeat&);
    void PublishMissionResponse();
    static int RetryDefenseSupporter(const frontline::StrategistJourney& Council);
    void RememberRetryDefenseAid(const FBattleBeat& Beat);
    gunyuresponse::FRead ReadRetryDefensePayoff(const FBattleBeat& Beat) const;
    void RenderUnits();
    void BuildFollowingRanks(gunyuinfantry::FBatches& Body) const;
    FString ReadPlaybackReport() const;
    void RenderStandards();
    void BuildTerrain();
    void BuildMapScenery();
    void BuildYangrenScenery(TacticalMap::FSurface& Surface);
    void BuildFortressBackdrop();
    void BuildVillageBackdrop();
    void BuildRiverPort();
    void BuildSceneryWater();
    void BuildMountainBackdrop();
    void BuildBackdropGround();
    float BackdropGroundHeight(FVector P) const;
    float SceneryFloor(FVector P) const;
    void BuildFortifications();
    void UpdateFoliageReadability();
    void BuildMapWater();
    void UpdateRoadTopology();
    float RoadDistance(FVector Point) const;
    void BuildRoadRuts(TacticalMap::FSurface& Land);
    void UpdateLandscapeTopology();
    void RenderEffects();
    void PlayCueSound(bool bImpact);
    void Refresh();
    void StartTrial();
    bool IsRealtimeAction(ETacticalCommand Command) const;
    bool CanRealtimeIssue(ETacticalCommand Command) const;
    void IssueRealtime(ETacticalCommand Command);
    void RunRealtimeCycle(bool bSingleStep);
    void SyncRealtime();
    void UpdateRealtimePresentation();
    bool BeginAutoCycle();
    void RecordBattleWatch(const frontline::JourneyWatchSnapshot& Before);
    void PublishBattleNotices();
    void BuildBattleWatchPresentation();
    void SyncChainSignal();
    void IssueChainSignal();
    bool DispatchReadySignal();
    bool SignalHasPendingMarch() const;
    void BuildMarchPresentation();
    void BuildMissionMarch();
    void BuildBattlePhases();
    void BuildCommandFocus();
    void BuildCampaignCouncil();
    void BuildDutyProgress();
    bool BuildDutyTraffic();
    bool CanResumeDuty() const;
    void ResumeDuty();
    void IssueMarchPlan(ETacticalCommand Command);
    void BuildPresentation();
    void BuildMissionPresentation();
    void BuildGrandStrategyPresentation();
    void BuildYangrenStrategyPresentation();
    void BuildPortAssaultPresentation();
    void BuildOpeningOrder();
    void BuildDefensePresentation();
    void BuildBattleChoices();
    bool BuildSupportActionChoices();
    void BuildSupportChoices();
    void BuildTacticsPresentation();
    void BuildTacticAvailability();
    FTacticTargetPresentation ReadTacticTarget(int Target) const;
    void BuildTacticTargets();
    FTacticPositionCell ReadTacticPosition(int Tile) const;
    void BuildTacticPositions();
    int ReliefSource() const;
    FReliefOfficerRead ReadReliefOfficer(int Officer) const;
    void BuildReliefPresentation();
    void FillReliefReadiness(FReliefOfficerRead&) const;
    void BuildReliefReadiness();
    FReliefApproachRead ReadReliefApproach(int Officer) const;
    void BuildReliefApproach();
    FString ReliefDirective(int Officer) const;
    bool HasGuardOrder() const;
    void ReleaseGuardOrder();
    void BuildGuardPresentation();
    void RetargetObservedEnemy();
    void BuildEnemyPresentation();
    void BuildCommandGuide();
    void BuildJourneyPresentation();
    void BuildOfficerConversation();
    void BuildStoryPresentation();
    void BuildEpisodePresentation();
    void BuildFirstStrike();
    void BuildPreparationPresentation();
    void BuildPreparationMap();
    bool BattleStorySmokeTest();
    void BuildOpeningPresentation();
    void IssueJourney(ETacticalCommand Command);
};

UCLASS()
class GUNYUTACTICS_API ATacticalController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void PlayerTick(float Delta) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditAnywhere,Category="Presentation|Opening")
    bool bShowOpening=true;
private:
    TSharedPtr<class SOpeningSequence> OpeningSequence;
    TSharedPtr<class FGunyuMusic> Music;
    void UpdateMusic(float Delta);
    bool TickMusicQA(float Delta);
    int MusicQAStage=0,MusicQAStarts=0;
    double MusicQAStamp=0;
    float MusicQAPosition=0;
    std::vector<std::uint8_t> MusicQABefore;
    bool bOpeningReleased=false;
    bool bOpeningReplay=false;
    int ChapterSelection=0;
    FString ChapterNotice;
    void BuildChapterMenu(TSharedRef<class SCanvas>);
    void StartSelectedChapter();
    bool ChapterSmokeTest();
    int OpeningFrames=0;
    int OpeningQAStage=0;
    double OpeningQAStart=0,OpeningQAStamp=0;
    float OpeningQAFrozen=0;
    std::vector<std::uint8_t> OpeningQABefore;
    void BuildOpeningInterface(TSharedRef<class SCanvas>);
    void StartOpening();
    bool TickOpening(float Delta);
    bool OpeningSmokeTest();
    bool TickOpeningMovieQA(float Delta);
    UPROPERTY() TObjectPtr<ATacticalField> Field;
    UPROPERTY() TObjectPtr<ACameraActor> BattleCamera;
    TSharedPtr<class SWidget> Overlay;
    TArray<TSharedPtr<class SWidget>> InputPanels;
    UPROPERTY() TObjectPtr<class UTexture2D> PortraitSheet;
    TArray<TSharedPtr<struct FSlateBrush>> PortraitBrushes,FaceBrushes;
    void BuildInterface();
    void AddBattlePanel(TSharedRef<class SCanvas>,FVector2D,FVector2D,TSharedRef<class SWidget>,float Inset=12);
    void BuildMapLabels(TSharedRef<class SCanvas>);
    void BuildTacticTargetInterface(TSharedRef<class SCanvas>);
    bool FocusNextTacticTarget();
    bool TacticTargetInterfaceSmokeTest();
    void BuildTacticPositionInterface(TSharedRef<class SCanvas>);
    void OpenTacticPositionComparison();
    bool TacticPositionInterfaceSmokeTest();
    TSharedRef<class SWidget> ReliefChoicesWidget();
    bool ReliefInterfaceSmokeTest();
    bool ReliefStorySmokeTest();
    bool DefenseAftermathSmokeTest();
    bool DefenseRetrySmokeTest();
    bool DefenseRetryPayoffSmokeTest();
    bool PrepareDefenseRetryPayoffCapture(int Variant);
    bool ReliefAdviceSmokeTest();
    void PrepareReliefAdviceCapture(int Variant);
    void BuildBattleHeader(TSharedRef<class SCanvas>);
    void BuildCameraInterface(TSharedRef<class SCanvas>);
    void BuildTacticCinema(TSharedRef<class SCanvas>);
    void BuildTacticRelay(TSharedRef<class SCanvas>);
    void BuildMissionMomentInterface(TSharedRef<class SCanvas>);
    void UpdateTacticLens();
    FVector2D TacticResultPosition() const;
    void ApplyTacticCamera(FVector& ViewFocus,float& ViewRadius,float& ViewTilt) const;
    int HoveredBattleChoice=-1,HoveredBattleChoiceVersion=-1;
    TSharedPtr<FChainDesk> ChainDesk;
    void BuildChainDesk(TSharedRef<class SCanvas> Canvas);
    void OpenChainDesk();
    bool ChainDeskQA(int Steps,bool Test);
    bool bTacticCinema=true;
    TSharedPtr<class SWidget> CinematicIntro,CinematicResult,CinematicRelay;
    TSharedPtr<class SWidget> MissionMomentPanel;
    TSharedPtr<class SWidget> GrandMomentPanel;
    UPROPERTY() TArray<TObjectPtr<class UTexture2D>> CutinTextures;
    TArray<TSharedPtr<struct FSlateBrush>> CutinBrushes;
    void LoadCutinPortraits();
    TSharedRef<class SWidget> CutinPortraitWidget(TFunction<int()> Id,float Width,float Height);
    void UpdateBattleCamera(float Delta,bool bBlocked);
    void CycleCameraView();
    void FocusSelectedOfficer();
    void FocusMissionObjective();
    bool ShowOpeningOrder() const;
    void OpenFirstCommand();
    TSharedRef<class SWidget> OpeningOrderCard();
    bool OpeningOrderSmokeTest();
    int SelectedDutyTile() const;
    void FocusSelectedDuty();
    void FocusDutyObstacle();
    void FocusBattleTile(int Tile);
    TSharedRef<SWidget> CommandFocusWidget();
    TSharedRef<SWidget> CampaignCouncilWidget();
    bool MissionFocusSmokeTest();
    bool DutyProgressSmokeTest();
    bool DutyResponseSmokeTest();
    bool DutyAftermathSmokeTest();
    bool PrepareDutyAftermathPreview(int Variant,bool bSummary);
    bool PrepareDutyResponseCase(int Variant);
    bool PrepareDutyResponseCapture(int Variant);
    bool PrepareDutyProgressPreview(int Variant);
    void ResetBattleCamera();
    bool CameraPresentationSmokeTest();
    FVector CameraOffset(float Radius) const;
    void LayoutMapLabels();
    FVector2D GoalLabelPosition(int Index) const;
    FVector2D GoalLabelSize(int Index) const;
    FVector2D UnitLabelSize(int Index) const;
    bool LabelLayoutSmokeTest(bool bExerciseInput);
    FString GoalDutyStatus(int Index) const;
    FString UnitMapStatus(int Index) const;
    void SelectMapUnit(int Index);
    void PickRosterOfficer(int Index);
    int PointedUnit() const;
    TArray<TWeakPtr<class SWidget>> MapUnitCards;
    TWeakPtr<class SWidget> RosterCards[3];
    TArray<FVector2D> UnitLabelPositions;
    TArray<TSharedPtr<class SWidget>> UnitLabelContents;
    TArray<FVector2D> GoalLabelPositions;
    TArray<gunyumaplabel::FLeader> MapLabelLeaders;
    uint64 LabelLayoutFrame=MAX_uint64;
    TSharedRef<class SWidget> MapLabelLeaderOverlay();
    TSharedRef<class SWidget> BattleActivityOverlay();
    void BuildRosterInterface(TSharedRef<class SCanvas>);
    void BuildCommandInterface(TSharedRef<class SCanvas>);
    TSharedRef<class SWidget> DecisionBriefWidget();
    TSharedRef<class SWidget> AutoCommandWidget();
    TSharedRef<class SWidget> BattlePhasesWidget();
    TSharedRef<class SWidget> BuildBattleChoicesInterface();
    TSharedRef<class SWidget> BuildGrandOrderInterface();
    TSharedRef<class SWidget> GrandAdvanceOverlay(bool bRelief=false);
    TSharedRef<class SWidget> BuildSupportChoicesInterface();
    TSharedRef<class SWidget> ChainPlannerWidget();
    TSharedRef<class SWidget> ChainPlanOverlay();
    FString UnitChainNumber(int Index) const;
    void BuildBattleFeed(TSharedRef<class SCanvas>);
    bool bEnemyDetailsOpen=false;
    void BuildChainReviewInterface(TSharedRef<class SCanvas> Canvas);
    TSharedRef<class SWidget> ChainReviewRow(int Index);
    void ToggleChainReview();
    void CloseChainReview();
    void UpdateChainReviewInput();
    bool ChainReviewInterfaceSmokeTest();
    void PrepareChainReviewCapture();
    bool bChainReviewOpen=false;
    TSharedPtr<FChainReview> ChainReviewSnapshot;
    void BuildSaveInterface(TSharedRef<class SCanvas> Canvas);
    void BuildCampaignChronicle(TSharedRef<class SCanvas> Canvas);
    void ToggleCampaignChronicle();
    bool CampaignChronicleSmokeTest();
    bool bCampaignChronicleOpen=false;
    void ToggleSaveMenu();
    void RefreshSaveSlots();
    void RequestSaveAction(int Slot,bool bLoad);
    void ConfirmSaveAction();
    bool bSaveMenuOpen=false;
    int PendingSaveSlot=-1;
    bool bPendingLoad=false;
    FString SaveStatus;
    TArray<FString> SaveSlotLabels;
    TArray<bool> SaveSlotAvailable,SaveSlotExists;
    void BuildRealtimeInterface(TSharedRef<class SCanvas> Canvas);
    void BuildBattleWatchInterface(TSharedRef<class SCanvas> Canvas);
    void BuildMarchInterface(TSharedRef<class SCanvas> Canvas);
    void ToggleMarchPlan();
    void FocusMarchPoint(int Index);
    TSharedRef<class SWidget> MarchRouteOverlay(bool bConvoy=false);
    TSharedRef<class SWidget> OpeningRouteChoices();
    void ToggleBattleLog();
    void FocusBattleNotice(int Index);
    void BuildJourneyInterface(TSharedRef<class SCanvas> Canvas);
    TSharedRef<class SWidget> StoryConversationWidget();
    void BuildEpisodeInterface(TSharedRef<class SCanvas> Canvas);
    void LoadNovelArt();
    TSharedRef<class SWidget> NovelBackdropWidget(TFunction<bool()> Night);
    TSharedRef<class SWidget> NovelPortraitWidget(TFunction<int()> Speaker,float Width,float Height);
    void BuildNovelHistory(TSharedRef<class SCanvas> Canvas);
    void BuildNovelPlan(TSharedRef<class SCanvas> Canvas);
    void BuildCouncilScene(TSharedRef<class SCanvas> Canvas);
    void BuildEnsemblePortraits(TSharedRef<class SCanvas> Canvas,bool Council);
    bool CouncilSceneVisible() const;
    bool IsEnsembleEpisode() const;
    void OpenCouncilVoice(int Voice,int Decision=0);
    void OpenCouncilMap();
    void ChooseCouncilDecision(int Decision);
    void AdvanceCouncilScene(float Delta);
    void NextCouncilLine();
    FDialoguePresentation CurrentCouncilLine() const;
    FString CouncilReaction(int Officer) const;
    FString VisibleCouncilText() const;
    FString CouncilChoiceLabel(int Index) const;
    void CouncilChoice(int Index);
    bool CouncilSceneSmokeTest();
    bool bCouncilLedger=false;
    int CouncilTopic=-1,CouncilPage=0,CouncilCachePlan=-1;
    bool bCouncilCacheRescue=false,bCouncilCacheSouth=false;
    float CouncilElapsed=0,CouncilStageTime=0,CouncilLineTime=0;
    float CouncilPresence[3]={0,0,0};
    FCouncilStageExchange CouncilExchange;

    void OpenNovelPlan();
    TSharedRef<class SWidget> BuildPlanningMap();
    void TogglePlanningMap();
    void SelectPlanningTile(int Tile);
    void TogglePlanningRoute();
    FString PlanningTitle() const;
    FString PlanningDescription() const;
    FString PlanningHint(int Officer) const;
    bool PlanningMapSmokeTest();
    bool PlanningDutySmokeTest();
    TSharedRef<class SWidget> BuildPlanningDuties();
    TSharedRef<class SWidget> BuildPlanningExample();
    TSharedRef<class SWidget> BuildDifficultyChoice();
    void ApplyPlanningExample();
    void OpenPlanningExample();
    bool PlanAdviceSmokeTest();
    bool AccessibilitySmokeTest();
    bool bPlanningExample=false;
    void SetPlanningDuty(int Kind);
    int PlanningOfficer=0;
    bool bPlanningLocationChosen=false;
    FString PlanningNotice;
    void SelectPlanningOfficer(int Officer);
    FString PlanningDutyReason(int Kind) const;
    FString PlanningOrder(int Officer) const;
    FString PlanningExecution() const;
    TArray<int> PlanningPreviewRoute() const;
    bool PlanningGuideSmokeTest();
    bool bPlanningDuties=false;
    bool bNovelMap=false;
    int PlanningTile=-1;
    TSharedPtr<class SPlanningMap> PlanningWidget;
    void SelectNovelPlan(int Index);
    void DeployNovelPlan();
    bool NovelFlowSmokeTest();
    bool PreparationReadSmokeTest();
    bool PreparationMeaningSmokeTest();
    bool bNovelAdvice=false,bNovelDetails=false;
    bool bDetailedBattle=false,bCommandHints=true;
    FLinearColor NovelPortraitTone(int Speaker) const;
    const struct FSlateBrush* NovelPortraitBrush(int Speaker) const;
    const struct FSlateBrush* HistoricalPortraitBrush(int Speaker) const;
    UPROPERTY() TObjectPtr<class UTexture2D> HistoricalPortraitTexture;
    TArray<TSharedPtr<struct FSlateBrush>> HistoricalPortraitBrushes;
    UPROPERTY() TArray<TObjectPtr<class UTexture2D>> ReactionTextures;
    TArray<TSharedPtr<struct FSlateBrush>> ReactionBrushes;
    UPROPERTY() TArray<TObjectPtr<class UTexture2D>> ConversationTextures;
    TArray<TSharedPtr<struct FSlateBrush>> ConversationBrushes;
    bool bNovelPlan=false,bNovelPersonal=false;
    float NovelStageTime=0,NovelLineTime=0;
    int NovelPreviousSpeaker=-1;
    void AdvanceNovel(float Delta);
    void ReadNextNovel();
    void OpenOfficerNovel();
    void ChooseNovelReply(bool Preserve);
    FString VisibleNovelText() const;
    static FString SafeNovelPrefix(const FString& Text,int Count);
    bool NovelTextComplete() const;
    FString NovelHistoryText(int Index) const;
    bool NovelInterfaceSmokeTest();
    int NovelOfficer() const;
    UPROPERTY() TArray<TObjectPtr<class UTexture2D>> NovelBackgrounds;
    TArray<TSharedPtr<struct FSlateBrush>> NovelBackgroundBrushes;
    bool bNovelHistory=false,bNovelInstant=false;
    float NovelElapsed=0;
    void OpenEpisode(bool bCoalition=false);
    bool CanOpenCoalitionFromEpilogue() const;
    bool CanChooseCoalitionFromNovel() const;
    bool CanChooseLuoyangFromNovel() const;
    bool CoalitionStorySmokeTest();
    bool PrepareCoalitionStoryPreview(int Page);
    bool PrepareYangrenPreview(int View);
    bool LuoyangSmokeTest();
    bool PrepareLuoyangPreview(int View);
    bool YangrenSmokeTest();
    bool PrepareBattlefieldLayoutCapture(int Variant);
    void OpenJourneyEntry();
    void ResolveCampaignSetback();
    bool CampaignPacingSmokeTest();
    void CloseEpisode();
    void StepEpisode(int Direction);
    bool UpdateEpisodeInput();
    void HandleEpisodeKey(FKey Key);
    bool EpisodeInterfaceSmokeTest();
    FDialoguePresentation CurrentEpisodeLine() const;
    FJourneyEpisodePresentation EpisodeSnapshot;
    bool bCoalitionEpisode=false;
    FString EpisodeSeenKey;
    int EpisodePage=0;
    bool bEpisodeOpen=false;
    void BuildEncounterInterface(TSharedRef<class SCanvas> Canvas);
    void BuildTacticInterface(TSharedRef<class SCanvas> Canvas);
    void BuildEnemyInterface(TSharedRef<class SCanvas> Canvas);
    TSharedRef<class SWidget> TacticPickerButton();
    TSharedRef<class SWidget> ManualTacticsWidget();
    bool ShowManualTactics() const;
    void ToggleTacticPicker();
    void BuildGrandMomentInterface(TSharedRef<class SCanvas>);
    TSharedRef<class SWidget> GrandMomentOverlay();
    bool ManualTacticsSmokeTest();
    void ChoosePreludeOpening(int Choice);
    bool PreludeOpeningSmokeTest();
    bool PreparePreludeOpeningPreview(int Phase,int Choice);
    void ChooseEncounterRoad(int Choice);
    bool PrepareFirstExperiencePreview(int Phase,int Road=0);
    void ApplyGrandMomentCamera(FVector&,float&,float&) const;
    TSharedRef<class SWidget> PortraitWidget(TFunction<int()> Id, float Width, float Height);
    bool IsPointerOverInterface() const;
    FVector2D LabelPosition(int Index) const;
    FVector2D MapLabelPosition(FVector World, FVector2D Size) const;
    FVector Focus = FVector(2250, 1800, 0);
    FVector BeforeVistaFocus=FVector(2250,1800,0);
    float Distance = 2800,ViewDistance=2800;
    float CameraYaw=90,CameraElevation=48.f;
    int CameraPreset=0, VistaMission=-1;
    int GrandCameraMission=-1;
    bool bOrbitDragging=false;
    FVector2D PreviousOrbitCursor;
    int Frames = 0;
    double FrameSeconds = 0;
    int FrameSamples = 0;
    bool bTacticPickerOpen = false;
    bool bInterfaceVisible = true;
    bool bBattleLogOpen = false;
    bool bMarchPlanOpen = false;
    int IgnoreMapInputThroughFrame = -1;
    bool bCapture = false;
    bool bSmoke = false;
    int PickTile() const;
};

UCLASS()
class GUNYUTACTICS_API ATacticalGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ATacticalGameMode();
};
