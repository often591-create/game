#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "PhotoJournal.h"
// Windows platform headers can define these names before a unity build
// reaches the portable simulation. Leave the surrounding includes unchanged.
#pragma push_macro("near")
#pragma push_macro("far")
#pragma push_macro("min")
#pragma push_macro("max")
#undef near
#undef far
#undef min
#undef max
#include "RoadSim.h"
#include "Sprint.h"
#include "Duel.h"
#include "Stage.h"
#include "Pace.h"
#include "Headlights.h"
#pragma pop_macro("max")
#pragma pop_macro("min")
#pragma pop_macro("far")
#pragma pop_macro("near")
#include "NeonMode.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;
class ACameraActor;
class USpotLightComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class UProceduralMeshComponent;
class UEngineVoice;

USTRUCT()
struct FNeonInstanceBatch
{
    GENERATED_BODY()
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Mesh=nullptr;
    // References are scoped to the synchronous gather / submit pass.
    TArray<const ND::Box*> Pending;
};

UCLASS()
class ANeonMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ANeonMode();
};

UCLASS()
class ANeonPilot : public APlayerController
{
    GENERATED_BODY()
public:
    ANeonPilot();
    virtual void BeginPlay() override;
    virtual void PlayerTick(float DeltaSeconds) override;
    ND::Game Drive;
    ND::Duel TimedRun;
    ND::Stage Trial;
    ND::Pace Pace;
    ND::Headlights Beams;
    int32 BeamMode=0;
    float PaceGap=0.f;
    uint32 TrialBestMs[3][4]{};
    bool bTrialPicker=false,bTrialRecord=false,bTrialSaved=false;
    bool bGateMissed=false;
    float GateNoticeUntil=0.f;
    FNeonPhotoJournal Photo;
    bool bWaiting=true;
    bool bMap=false;
    bool bGarage=false;
    int32 CameraMode=0;
    float DisplayFPS=0;
    bool bShowTelemetry=false,bSceneRayTracing=false,bInlineRayTracing=false;
    int32 NearbyCars=0,QueuedCars=0,TargetCars=0;
    int32 LoadedTiles=0;
private:
    UPROPERTY() TObjectPtr<ACameraActor> Chase;
    UPROPERTY() TObjectPtr<UEngineVoice> Voice;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Body;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Wheels;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RivalBody;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> RivalWheels;
    UPROPERTY() TObjectPtr<UMaterialInterface> BodyMaterial;
    UPROPERTY() TObjectPtr<AActor> Street;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Cone;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UStaticMesh> Cylinder;
    UPROPERTY() TObjectPtr<UStaticMesh> SkySphere;
    UPROPERTY() TObjectPtr<UMaterialInterface> SkyDome;
    UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Headlamps;
    UPROPERTY() TObjectPtr<UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<USkyLightComponent> Fill;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Haze;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> CloudMaterial;
    float BaseCloudDensity=0.f;
    UPROPERTY() TObjectPtr<UMaterialInterface> Surface;
    UPROPERTY() TObjectPtr<UMaterialInterface> Building;
    UPROPERTY() TObjectPtr<UMaterialInterface> Asphalt;
    UPROPERTY() TObjectPtr<UMaterialInterface> Glow;
    UPROPERTY() TMap<uint32,FNeonInstanceBatch> SceneryBatches;
    UPROPERTY() TMap<uint32,FNeonInstanceBatch> TrafficBatches;
    UPROPERTY() TMap<uint32,TObjectPtr<UMaterialInstanceDynamic>> SignalMaterials;
    // A 5x5 modulo cache retains common tiles as the car crosses a boundary.
    ND::Batch Tiles[25],Traffic;
    TArray<FTransform> Transforms;
    TArray<int32> RemovedInstances;
    int32 TileKeys[25]{};
    FIntPoint PreviousCell=FIntPoint(-1000,-1000);
    int64 PreviousRX=0,PreviousRZ=0;
    uint32 HeldTouches=0;
    uint32 MenuTouches=0;
    int32 MeshModel=INDEX_NONE,RivalModel=INDEX_NONE,EntryModel=12,OrbitFinger=INDEX_NONE;
    bool bPaceMesh=false;
    float OrbitAngle=.82f,OrbitX=0.f;
    ND::Game BeforeRun,Scene;
    double WheelTravel=0.,BeforeRunTravel=0.,ShownWheelTravel=0.;
    bool bBeforeRunWaiting=true;
    int32 BeforeRunCamera=0;
    bool bTrafficDirty=true;
    void BuildVehicle(bool bRival=false);
    void RememberStreet();
    void RestoreStreet();
    void StartSprint(int32 OpposingModel);
    void StartTrial(int32 Course);
    void RecordTrial();
    void StreamTiles();
    void BuildSky();
    void UpdateClock();
    void UpdateBeams(const ND::Game& Pose,float DeltaSeconds);
    int32 LastBeamStep=INDEX_NONE,LastDayStep=INDEX_NONE;
    void UpdatePhoto(float DeltaSeconds,int32 Width,int32 Height);
    void PositionDriveCamera();
    float LastLitHour=-1.f;
    int32 LastSignalCode=INDEX_NONE;
    double SampleStart=0;
    int32 Frames=0;
    void GatherBoxes(const ND::Batch& Boxes,bool bDynamic);
    void SubmitBoxes(bool bDynamic);
};

UCLASS()
class ANeonOverlay : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};




