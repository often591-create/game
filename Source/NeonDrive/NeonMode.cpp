#include "NeonMode.h"
#pragma push_macro("min")
#pragma push_macro("max")
#undef min
#undef max
#include "TileSpace.h"
#include "DrivePose.h"
#include "Production.h"
#include "Scenic.h"
#pragma pop_macro("max")
#pragma pop_macro("min")
#include "EngineVoice.h"
#include "DriveTelemetry.h"
#include "HAL/PlatformTime.h"
#include "ProceduralMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "RenderUtils.h"
#include "DataDrivenShaderPlatformInfo.h"
#include "RHIGlobals.h"
#include "SceneInterface.h"
#include "Modules/ModuleManager.h"
#include "InputCoreTypes.h"
#include "UObject/ConstructorHelpers.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,NeonDrive,"NeonDrive");

namespace
{
constexpr const TCHAR* ScenicStops[]={
    TEXT("霓虹中心"),TEXT("東岸碼頭"),TEXT("山城"),TEXT("北境城"),
    TEXT("跨海大橋"),TEXT("髮夾彎"),TEXT("赤沙公路"),TEXT("環線東南角")
};
constexpr const TCHAR* ScenicLight[]={TEXT("晨曦"),TEXT("白晝"),TEXT("夕照"),TEXT("深夜")};
constexpr const TCHAR* DistrictNames[]={
    TEXT("DOWNTOWN"),TEXT("HARBOUR"),TEXT("MOUNTAIN CITY"),TEXT("NORTH CITY"),
    TEXT("BRIDGES"),TEXT("COAST"),TEXT("MOUNTAINS"),TEXT("DESERT"),TEXT("FIELDS")
};
constexpr const TCHAR* DensityNames[]={TEXT("LIGHT"),TEXT("NORMAL"),TEXT("HEAVY"),TEXT("JAM")};
constexpr const TCHAR* AspectNames[]={TEXT("STOP"),TEXT("AMBER"),TEXT("GO")};
constexpr float ClockTop=.207f,ClockBottom=.283f;
struct FClockButton {float Left,Right;};
constexpr FClockButton ClockButtons[]={{.022f,.150f},{.159f,.273f},{.282f,.390f}};
constexpr FClockButton BeamButton{.399f,.537f};
constexpr FClockButton GarageButton{.546f,.673f},CameraButton{.682f,.817f},SprintButton{.826f,.966f};
constexpr const TCHAR* ViewNames[]={TEXT("追車"),TEXT("廣角"),TEXT("車頭")};
struct FRoadModel
{
    const TCHAR* Name;
    const TCHAR* Powertrain;
    int32 PS;
};
constexpr FRoadModel Models[]={
    {TEXT("Mazda MX-5"),TEXT("ND 2.0  /  6MT"),184},
    {TEXT("Toyota GR Supra"),TEXT("A90 3.0  /  8AT"),340},
    {TEXT("Porsche 911 GT3 RS"),TEXT("992  /  7PDK"),525},
    {TEXT("Lamborghini Huracán STO"),TEXT("V10  /  7LDF"),640}
};
constexpr int32 FirstModel=12;
int32 ModelIndex(int32 Model){return FMath::Clamp(Model-FirstModel,0,3);}
constexpr TCHAR TrialSlot[]=TEXT("NeonDriveStageV1");
const FName CloudDensityParameter(TEXT("Cloud_GlobalDensity"));
constexpr const TCHAR* TrialNames[]={TEXT("霓虹環廊"),TEXT("跨海大橋"),TEXT("三連髮夾")};
constexpr const TCHAR* TrialSettings[]={TEXT("深夜   /   市區"),TEXT("夕照   /   海岸"),TEXT("晨曦   /   山道")};
constexpr const TCHAR* TrialLengths[]={TEXT("800 m   ·   6 門"),TEXT("1,600 m   ·   8 門"),TEXT("4,578 m   ·   16 門")};
struct FTrialPad
{
    float X,Y,Span;
    bool Contains(float U,float V) const
    {
        return FMath::Abs(U-X)<=Span*.5f&&FMath::Abs(V-Y)<=.064f;
    }
};
constexpr FTrialPad TrialMapButton{.707f,.104f,.196f},TrialCamera{.75f,.104f,.13f};
constexpr FTrialPad TrialBeam{.607f,.104f,.135f},PhotoBeam{.103f,.258f,.166f};
constexpr FTrialPad TrialPause{.9f,.104f,.13f},TrialAgain{.26f,.762f,.214f};
constexpr FTrialPad TrialChoose{.5f,.762f,.214f},TrialExit{.74f,.762f,.214f};
FString TrialBestText(uint32 Milliseconds)
{
    return Milliseconds?FString::Printf(TEXT("最佳   %.3f s"),Milliseconds*.001):FString(TEXT("尚無紀錄"));
}
}
ANeonMode::ANeonMode()
{
    DefaultPawnClass=nullptr;
    PlayerControllerClass=ANeonPilot::StaticClass();
    HUDClass=ANeonOverlay::StaticClass();
}

ANeonPilot::ANeonPilot()
{
    bAutoManageActiveCameraTarget=false;
    Voice=CreateDefaultSubobject<UEngineVoice>(TEXT("MotorAudio"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Peak(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Crown(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesa(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Cube=Shape.Object;Cone=Peak.Object;Sphere=Crown.Object;Cylinder=Mesa.Object;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Dome(TEXT("/Engine/EngineSky/SM_SkySphere.SM_SkySphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Sky(TEXT("/Engine/EngineSky/M_AdvancedSkyDome.M_AdvancedSkyDome"));
    SkySphere=Dome.Object;
    SkyDome=Sky.Object;
}

void ANeonPilot::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController())return;
    Photo.Load();
    TArray<uint8> Times;
    if(UGameplayStatics::LoadDataFromSlot(Times,TrialSlot,0)&&Times.Num()==3*4*4){
        int32 Offset=0;
        for(auto& Course:TrialBestMs)for(uint32& Best:Course){
            Best=0;
            for(int32 Byte=0;Byte<4;++Byte)Best|=uint32(Times[Offset++])<<(8*Byte);
        }
    }
    Drive.model=FirstModel;
    Drive.reset();
    Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Drive/M_Paint.M_Paint"));
    Asphalt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Drive/M_Road.M_Road"));
    Building=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Drive/M_City.M_City"));
    Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Drive/M_Lamp.M_Lamp"));
    BodyMaterial=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Drive/M_Body.M_Body"));
    Street=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Street);
    Street->SetRootComponent(Root);
    Root->SetMobility(EComponentMobility::Static);
    Root->RegisterComponent();
    BuildVehicle();
    Chase=GetWorld()->SpawnActor<ACameraActor>();
    BuildSky();
    UCameraComponent* Camera=Chase->GetCameraComponent();
    Camera->bConstrainAspectRatio=false;
    Camera->PostProcessSettings.bOverride_BloomIntensity=true;
    Camera->PostProcessSettings.BloomIntensity=.63f;
    SetViewTarget(Chase);
    for(int32 Index=0;Index<2;++Index){
        auto* Headlight=NewObject<USpotLightComponent>(Street);
        Headlight->SetMobility(EComponentMobility::Movable);
        Headlight->SetLightColor(FLinearColor(.72f,.87f,1.f));
        // The lens sits ahead of the bumper. Occluders cast both a road
        // shadow and a shadow through the mist in each individual beam.
        Headlight->SetSourceRadius(4.f);
        Headlight->SetCastShadows(true);
        Headlight->SetCastVolumetricShadow(true);
        Headlight->RegisterComponent();
        Headlamps.Add(Headlight);
    }
    StreamTiles();
    UpdateClock();
    Scene=ND::scenePose(Drive);
    UpdateBeams(Scene,0.f);
}

void ANeonPilot::BuildSky()
{
    const UWorld* World=GetWorld();
    const bool Desktop=World->GetFeatureLevel()>=ERHIFeatureLevel::SM5;
    if(!Desktop)
        UE_LOG(LogTemp,Warning,TEXT("Neon Drive requires the SM5 desktop renderer for the full sky and Lumen."));

    // Project switches alone cannot establish that the active scene's shaders
    // support RT. Record both, without claiming a hardware pass was dispatched.
    const bool SceneRT=World->Scene&&IsRayTracingEnabled(World->Scene->GetShaderPlatform());
    const bool InlineRT=SceneRT&&GRHISupportsInlineRayTracing
        &&RHISupportsInlineRayTracing(World->Scene->GetShaderPlatform());
    bSceneRayTracing=SceneRT;
    bInlineRayTracing=InlineRT;
    const bool IndirectRayGen=SceneRT&&GRHISupportsRayTracingShaders&&GRHISupportsRayTracingDispatchIndirect
        &&RHISupportsRayTracingShaders(World->Scene->GetShaderPlatform());
    auto Setting=[](const TCHAR* Name){
        const auto* Variable=IConsoleManager::Get().FindConsoleVariable(Name);
        return Variable?Variable->GetInt():-1;
    };
    // BaseAndroidEngine.ini disables the *compile-time* cloud permutation.
    // A runtime toggle alone cannot restore shaders omitted during cooking.
    const int32 CloudSupport=Setting(TEXT("r.VolumetricCloud.Support"));
    if(Desktop&&CloudSupport!=1){
        UE_LOG(LogTemp,Error,TEXT("Volumetric cloud shader support missing. Set r.VolumetricCloud.Support=1 in RendererSettings and recook Android SM5."));
    }
    UE_LOG(LogTemp,Display,TEXT("Neon Drive capabilities: SM5+=%d RT(global)=%d RT(scene shader)=%d inline=%d indirectRayGen=%d. ")
        TEXT("Settings (-1 missing): LumenHWRT=%d reflectionHWRT=%d cloudSupport=%d clouds=%d cloudShadows=%d skyCapture=%d"),
        int32(Desktop),int32(IsRayTracingEnabled()),int32(SceneRT),int32(InlineRT),int32(IndirectRayGen),
        Setting(TEXT("r.Lumen.HardwareRayTracing")),Setting(TEXT("r.Lumen.Reflections.HardwareRayTracing")),
        CloudSupport,Setting(TEXT("r.VolumetricCloud")),Setting(TEXT("r.VolumetricCloud.ShadowMap")),
        Setting(TEXT("r.SkyLight.RealTimeReflectionCapture")));

    // The cloud shadow map attenuates light along the atmospheric view ray.
    // This keeps shafts tied to cloud openings even when the sun is off screen.
    Sun=NewObject<UDirectionalLightComponent>(Street);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetAtmosphereSunLight(true);
    Sun->SetCastShadows(true);
    Sun->SetCastVolumetricShadow(true);
    Sun->bCastVolumetricShadow=true;
    Sun->bCastCloudShadows=true;
    Sun->bCastShadowsOnAtmosphere=true;
    Sun->bCastShadowsOnClouds=true;
    Sun->bPerPixelAtmosphereTransmittance=true;
    Sun->DynamicShadowDistanceMovableLight=100000.f;
    Sun->CloudShadowExtent=18.f; // kilometres around the current camera
    Sun->CloudShadowMapResolutionScale=4.f; // 2048 texels
    Sun->CloudShadowRaySampleCountScale=2.f;
    Sun->CloudShadowStrength=1.f;
    Sun->CloudShadowOnAtmosphereStrength=1.f;
    Sun->CloudShadowOnSurfaceStrength=.82f;
    Sun->RegisterComponent();

    auto* Air=NewObject<USkyAtmosphereComponent>(Street);
    Air->TraceSampleCountScale=2.f;
    Air->MieAnisotropy=.82f;
    Air->RegisterComponent();

    // The generated instance is in /Game/Drive, which is always cooked.
    // Keep a strong reference to the dynamic instance across collection.
    if(!Desktop){
        // ES3.1 needs an IsSky mesh to sample the atmospheric lookup tables.
        // Follow the camera across region changes without rotating the sky.
        if(SkySphere&&SkyDome){
            auto* Dome=NewObject<UStaticMeshComponent>(Chase);
            Dome->SetupAttachment(Chase->GetRootComponent());
            Dome->SetMobility(EComponentMobility::Movable);
            Dome->SetAbsolute(false,true,true);
            Dome->SetStaticMesh(SkySphere);
            Dome->SetMaterial(0,SkyDome);
            Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Dome->SetGenerateOverlapEvents(false);
            Dome->SetCastShadow(false);
            Dome->SetWorldScale3D(FVector(2000000.0/SkySphere->GetBounds().SphereRadius));
            Dome->RegisterComponent();
            UE_LOG(LogTemp,Display,TEXT("Neon Drive mobile atmospheric sky dome registered"));
        }else{
            UE_LOG(LogTemp,Error,TEXT("Missing Android atmospheric sky dome assets"));
        }
    }else if(auto* Layer=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Drive/MI_NeonSky.MI_NeonSky"))){
        auto* Clouds=NewObject<UVolumetricCloudComponent>(Street);
        CloudMaterial=UMaterialInstanceDynamic::Create(Layer,Clouds);
        BaseCloudDensity=CloudMaterial->K2_GetScalarParameterValue(CloudDensityParameter);
        if(BaseCloudDensity<=0.f)
            UE_LOG(LogTemp,Warning,TEXT("MI_NeonSky has no positive Cloud_GlobalDensity. Using authored cloud settings."));
        Clouds->SetMaterial(CloudMaterial);
        Clouds->bVisibleInRealTimeSkyCaptures=true;
        Clouds->LayerBottomAltitude=1.35f;
        Clouds->LayerHeight=4.2f;
        Clouds->bUsePerSampleAtmosphericLightTransmittance=true;
        Clouds->ViewSampleCountScale=2.f;
        Clouds->ShadowViewSampleCountScale=2.f;
        Clouds->ReflectionViewSampleCountScaleValue=2.f;
        Clouds->ShadowReflectionViewSampleCountScaleValue=2.f;
        Clouds->RegisterComponent();
    }else{
        UE_LOG(LogTemp,Error,TEXT("Missing MI_NeonSky. Run Content/Python/BuildStreet.py before cooking."));
    }

    Fill=NewObject<USkyLightComponent>(Street);
    Fill->SetMobility(EComponentMobility::Movable);
    Fill->SourceType=SLS_CapturedScene;
    Fill->CubemapResolution=512;
    Fill->bRealTimeCapture=true;
    Fill->bCloudAmbientOcclusion=true;
    Fill->CloudAmbientOcclusionExtent=18.f;
    Fill->CloudAmbientOcclusionMapResolutionScale=2.f;
    Fill->RegisterComponent();

    Haze=NewObject<UExponentialHeightFogComponent>(Street);
    Haze->SetMobility(EComponentMobility::Movable);
    Haze->bVisibleInRealTimeSkyCaptures=true;
    Haze->bVisibleInReflectionCaptures=true;
    Haze->SetVolumetricFog(true);
    Haze->SetVolumetricFogDistance(85000.f);
    Haze->SetVolumetricFogScatteringDistribution(.68f);
    Haze->RegisterComponent();
}

void ANeonPilot::BuildVehicle(bool bRival)
{
    // The powertrain and the mesh share the same model id. Keep geometry
    // local to avoid precision loss at the edge of a 100 km region.
    auto& Shell=bRival?RivalBody:Body;
    auto& Axles=bRival?RivalWheels:Wheels;
    int32& Built=bRival?RivalModel:MeshModel;
    const bool Ghost=bRival&&Trial.id>=0;
    const int32 ModelId=bRival&&!Ghost?TimedRun.opponentId:Drive.model;
    if(Built==ModelId&&(!bRival||bPaceMesh==Ghost))return;
    if(ModelId<FirstModel||ModelId>=FirstModel+4)return;
    if(!Shell){
        auto MakePart=[&](USceneComponent* Parent){
            auto* Component=NewObject<UProceduralMeshComponent>(Street);
            Component->SetupAttachment(Parent);
            Component->SetMobility(EComponentMobility::Movable);
            Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Component->SetCanEverAffectNavigation(false);
            Component->SetCastShadow(!Ghost);
            Component->RegisterComponent();
            return Component;
        };
        Shell=MakePart(Street->GetRootComponent());
        for(int32 I=0;I<4;++I)Axles.Add(MakePart(Shell.Get()));
    }
    // The cached mesh already has the unposed local coordinates needed
    // here. The body and wheels reuse one set of staging buffers.
    const auto& Parts=ProductionDetail::get(ModelId);
    const auto& Source=Parts.mesh;
    int32 BodyCount=static_cast<int32>(Source.size()),LargestWheel=0;
    size_t PreviousEnd=0;
    for(const auto& Wheel:Parts.wheels){
        if(!ensure(PreviousEnd<=Wheel.first&&Wheel.first<Wheel.last&&Wheel.last<=Source.size()
            &&Wheel.first%3==0&&Wheel.last%3==0))return;
        const int32 WheelCount=static_cast<int32>(Wheel.last-Wheel.first);
        BodyCount-=WheelCount;
        LargestWheel=FMath::Max(LargestWheel,WheelCount);
        PreviousEnd=Wheel.last;
    }
    if(!ensure(BodyCount>0&&BodyCount%3==0))return;
    const int32 Count=FMath::Max(BodyCount,LargestWheel);
    TArray<FVector> Positions,Normals;
    TArray<FVector2D> UV;
    TArray<FColor> Colours;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Indices;
    Positions.Reserve(Count);Normals.Reserve(Count);UV.Reserve(Count);
    Colours.Reserve(Count);Tangents.Reserve(Count);Indices.Reserve(Count);
    // Split the rolling geometry at the generator's ranges. Brake calipers
    // remain on the body, and only component transforms change while driving.
    auto AddVertices=[&](size_t First,size_t Last,const FVector& Pivot){
        for(size_t I=First;I<Last;++I){
            const auto& V=Source[I];
            Positions.Add(FVector(V.z,V.x,V.y)*100.-Pivot);
            const FVector N=FVector(V.nz,V.nx,V.ny).GetSafeNormal(1.e-8,FVector::UpVector);
            FVector Tangent,Bitangent;
            N.FindBestAxisVectors(Tangent,Bitangent);
            Normals.Add(N);Tangents.Emplace(Tangent,false);
            UV.Emplace(V.z,V.y);
            const FColor PaintColour(uint8(V.rgb>>16),uint8(V.rgb>>8),uint8(V.rgb));
            FColor Linear=FLinearColor::FromSRGBColor(PaintColour).ToFColor(false);
            Linear.A=V.kind==3?255:0;
            if(Ghost){
                // Reuse the body material's emissive mask for an icy silhouette.
                const int32 Light=FMath::Max3(int32(Linear.R),int32(Linear.G),int32(Linear.B));
                Linear=FColor(uint8(3+Light/12),uint8(29+Light*2/3),uint8(49+Light*4/5),uint8(V.kind==3?255:42));
            }
            Colours.Add(Linear);
        }
    };
    auto Submit=[&](UProceduralMeshComponent* Part){
        for(int32 I=0;I<Positions.Num();I+=3){
            const FVector Face=FVector::CrossProduct(Positions[I+1]-Positions[I],Positions[I+2]-Positions[I]);
            const bool Flip=FVector::DotProduct(Face,Normals[I])>0.;
            Indices.Add(I);Indices.Add(I+(Flip?2:1));Indices.Add(I+(Flip?1:2));
        }
        Part->CreateMeshSection(0,Positions,Indices,Normals,UV,Colours,Tangents,false);
        if(bRival&&bPaceMesh!=Ghost)Part->SetCastShadow(!Ghost);
        if(BodyMaterial)Part->SetMaterial(0,BodyMaterial);
        Positions.Reset();Normals.Reset();UV.Reset();Colours.Reset();Tangents.Reset();Indices.Reset();
    };
    size_t Cursor=0;
    for(const auto& Wheel:Parts.wheels){
        AddVertices(Cursor,Wheel.first,FVector::ZeroVector);
        Cursor=Wheel.last;
    }
    AddVertices(Cursor,Source.size(),FVector::ZeroVector);
    Submit(Shell.Get());
    for(int32 I=0;I<4;++I){
        const auto& Wheel=Parts.wheels[I];
        const FVector Pivot=FVector(Wheel.z,0.,Wheel.r)*100.;
        AddVertices(Wheel.first,Wheel.last,Pivot);
        Axles[I]->SetRelativeLocation(Pivot);
        Submit(Axles[I].Get());
    }
    Built=ModelId;
    if(bRival)bPaceMesh=Ghost;
}

void ANeonPilot::RememberStreet()
{
    // Restarts and course changes share the original snapshot.
    if(Drive.launchTest)return;
    BeforeRun=Drive;
    BeforeRunTravel=WheelTravel;
    bBeforeRunWaiting=bWaiting;
    BeforeRunCamera=CameraMode;
}

void ANeonPilot::RestoreStreet()
{
    const int32 Selected=Drive.model;
    Drive=BeforeRun;
    if(Trial.id>=0){
        CameraMode=BeforeRunCamera;
        Pace.clear();
        Trial=ND::Stage{};
    }else{
        // The sprint garage can change the player's road car.
        Drive.model=Selected;
        Drive.speed=FMath::Min(Drive.speed,Drive.profile().top);
    }
    WheelTravel=BeforeRunTravel;
    TimedRun=ND::Duel{};
    bWaiting=bBeforeRunWaiting;
    bTrafficDirty=true;
}

void ANeonPilot::StartSprint(int32 OpposingModel)
{
    RememberStreet();
    Drive.standstill();
    WheelTravel=0.;
    TimedRun.reset(Drive,OpposingModel);
    bWaiting=false;
    bTrafficDirty=true;
}

void ANeonPilot::StartTrial(int32 Course)
{
    RememberStreet();
    Trial.start(Drive,Course);
    Pace.begin(Trial,Drive);
    PaceGap=0.f;
    bTrialPicker=bTrialRecord=bTrialSaved=false;
    GateNoticeUntil=0.f;
    bMap=bWaiting=false;
    WheelTravel=0.;
    bTrafficDirty=true;
}

void ANeonPilot::RecordTrial()
{
    // One independent time per course and model, in little-endian milliseconds.
    uint32& Best=TrialBestMs[Trial.id][ModelIndex(Drive.model)];
    const uint32 Time=uint32(FMath::RoundToInt(Trial.finish*1000.f));
    if(!Time||(Best&&Time>=Best))return;
    Best=Time;
    bTrialRecord=true;
    TArray<uint8> Times;
    for(const auto& Course:TrialBestMs)for(uint32 Result:Course)
        for(int32 Byte=0;Byte<4;++Byte)Times.Add(uint8(Result>>(8*Byte)));
    bTrialSaved=UGameplayStatics::SaveDataToSlot(Times,TrialSlot,0);
}

void ANeonPilot::UpdateClock()
{
    // A fixed hour freezes the sun, while the intersection cycle keeps running.
    const int32 North=ND::TrafficClock::aspect(Drive.signalHour(),false);
    const int32 East=ND::TrafficClock::aspect(Drive.signalHour(),true);
    const int32 SignalCode=North+3*East;
    if(LastSignalCode!=SignalCode){
        LastSignalCode=SignalCode;
        for(auto& Pair:SignalMaterials){
            const int32 Channel=int32((Pair.Key>>24)&0x7f)-20;
            const bool Lit=(Channel%3)==(Channel<3?North:East);
            const FColor PaintColour(uint8(Pair.Key>>16),uint8(Pair.Key>>8),uint8(Pair.Key));
            const FLinearColor Tint=FLinearColor::FromSRGBColor(PaintColour)*(Lit?1.34f:.003f);
            Pair.Value->SetVectorParameterValue(TEXT("Tint"),Tint);
        }
    }
    // Throttle changes to movable lights and fog independently of input.
    if(FMath::Abs(Drive.hour-LastLitHour)<.003f)return;
    LastLitHour=Drive.hour;
    const float Day=ND::TrafficClock::daylight(Drive.hour);
    const float Orbit=(Drive.hour-6.f)*ND::RoadPi/12.f;
    const float Altitude=FMath::Sin(Orbit),Zenith=FMath::Abs(Altitude);
    const bool Moon=Altitude<-.1045f;
    const float Eastward=FMath::Cos(Orbit)*(Moon?-1.f:1.f);
    const float Northward=Zenith*(Moon?.79f:-.49f);
    const float Up=Moon?Zenith*.52f:FMath::Max(.012f,Altitude*.86f+.132f);
    const float Fade=ND::TrafficClock::smooth(FMath::Abs(Altitude+.1045f)*9.54f);
    Sun->SetWorldRotation(FVector(-Northward,-Eastward,-Up).Rotation());
    const FLinearColor Warm(1.f,.38f,.15f),Noon(1.f,.94f,.84f),Night(.34f,.49f,1.f);
    Sun->SetLightColor(Moon?Night:Warm*(1.f-Zenith)+Noon*Zenith);
    Sun->SetIntensity(Fade*(Moon?.31f:2.f+Day*7.5f));
    Fill->SetIntensity(.19f+.66f*Day);
    Fill->SetLightColor(Night*(1.f-Day)+FLinearColor::White*Day);
    const float Dusk=1.f-ND::sat(FMath::Abs(Day-.36f)*2.78f);
    // Smooth 24-hour cycle. Use the material's authored density as the
    // baseline and keep a fixed hour free of per-frame parameter writes.
    const float Overcast=.5f+.5f*FMath::Sin(Orbit*3.f+.4f);
    if(CloudMaterial&&BaseCloudDensity>0.f)
        CloudMaterial->SetScalarParameterValue(CloudDensityParameter,
            BaseCloudDensity*(.86f+.42f*Overcast));
    Sun->SetVolumetricScatteringIntensity(Moon?.45f:1.12f+.76f*Dusk);
    Haze->SetFogInscatteringColor(FLinearColor(.034f,.048f,.125f)*(1.f-Day)
        +FLinearColor(.36f,.54f,.78f)*Day+FLinearColor(.29f,.074f,.017f)*Dusk);
    Haze->SetFogDensity(.019f-Day*.008f+.003f*Overcast+.002f*Dusk);
}

void ANeonPilot::UpdateBeams(const ND::Game& Pose,float DeltaSeconds)
{
    // UE has no rain simulation yet. Keep the actual daylight and traffic
    // inputs, including when the scene is frozen for a photograph.
    const float Day=ND::TrafficClock::daylight(Drive.hour);
    Beams.tick(Pose,DeltaSeconds,Day,0.f,BeamMode);
    const int32 Step=FMath::RoundToInt(Beams.high*32.f),SunStep=FMath::RoundToInt(Day*64.f);
    const bool Changed=Step!=LastBeamStep;
    if(!Changed&&SunStep==LastDayStep&&!bTrafficDirty)return;
    const float High=Step/32.f;
    const float X=Pose.x,Z=Pose.z,Angle=Pose.angle;
    const float U=FMath::Cos(Angle),V=FMath::Sin(Angle);
    const float Nose=ProductionDetail::get(Drive.model).half+.04f;
    for(int32 I=0;I<Headlamps.Num();++I){
        auto* Lamp=Headlamps[I].Get();
        if(Changed){
            Lamp->SetAttenuationRadius(6200.f+8200.f*High);
            Lamp->SetInnerConeAngle(10.f-4.f*High);
            Lamp->SetOuterConeAngle(21.f-9.f*High);
            Lamp->SetVolumetricScatteringIntensity(.6f+.45f*High);
        }
        if(Changed||SunStep!=LastDayStep)
            Lamp->SetIntensity(4200.f+27800.f*(1.f-Day)+High*(30000.f-15000.f*Day));
        if(Changed||bTrafficDirty){
            const float Side=I==0?-.77f:.77f;
            Lamp->SetWorldLocationAndRotation(FVector(Z+Nose*U-Side*V,X+Nose*V+Side*U,.76)*100.,
                FRotator(-3.2f+2.45f*High,FMath::RadiansToDegrees(Angle)+Side*(4.f-2.8f*High),0));
        }
    }
    LastBeamStep=Step;
    LastDayStep=SunStep;
}

void ANeonPilot::StreamTiles()
{
    const FIntPoint Cell(FMath::FloorToInt(Drive.x/ND::Tile),FMath::FloorToInt(Drive.z/ND::Tile));
    const bool Shifted=Drive.regionX!=PreviousRX||Drive.regionZ!=PreviousRZ;
    if(Cell==PreviousCell&&!Shifted)return;
    if(Shifted){
        for(auto& CellKey:TileKeys)CellKey=0;
        PreviousRX=Drive.regionX;PreviousRZ=Drive.regionZ;
    }
    PreviousCell=Cell;
    LoadedTiles=0;
    for(int32 J=-2;J<=2;++J)for(int32 I=-2;I<=2;++I){
        const int32 X=Cell.X+I,Z=Cell.Y+J;
        const int32 Slot=((X+205)%5)+5*((Z+205)%5);
        auto& Tile=Tiles[Slot];
        int LocalX=X,LocalZ=Z;
        int64_t RX=Drive.regionX,RZ=Drive.regionZ;
        ND::TileSpace::normalize(LocalX,RX);
        ND::TileSpace::normalize(LocalZ,RZ);
        // Retain all street furniture in the nearest nine cells. The next
        // 16 cells preserve the skyline and road topology with fewer props.
        const int32 Lod=(FMath::Abs(I)<=1&&FMath::Abs(J)<=1)?0:1;
        const int32 Key=1+(Z+202)*404+(X+202)+404*404*Lod;
        if(Key!=TileKeys[Slot]){
            ND::generateTile(Tile,LocalX,LocalZ,Lod,RX,RZ);
            // Only the 125 m hairpins are rotated before highway deformation.
            for(auto& Obj:Tile)if(Obj.kind==2&&Obj.rot!=0.f)Obj.kind=18;
            ND::Bends::roads(Tile,RX,RZ,Lod);
            for(auto& Obj:Tile){
                // A segment at the crest can be parallel but offset from the grid.
                if(Obj.kind==2&&(Obj.rot!=0.f||FMath::Fmod(Obj.x,ND::Tile)!=0.f))Obj.kind=19;
                if(Obj.kind==10&&(Obj.rot!=0.f||FMath::Fmod(Obj.z,ND::Tile)!=0.f))Obj.kind=27;
                Obj.x+=(X-LocalX)*ND::Tile;
                Obj.z+=(Z-LocalZ)*ND::Tile;
            }
            TileKeys[Slot]=Key;
        }
        GatherBoxes(Tile,false);
        ++LoadedTiles;
    }
    SubmitBoxes(false);
}

void ANeonPilot::GatherBoxes(const ND::Batch& Boxes,bool bDynamic)
{
    auto& Batches=bDynamic?TrafficBatches:SceneryBatches;
    for(const auto& B:Boxes){
        const uint32 Key=B.rgb|(B.kind<<24)|(bDynamic?0x80000000u:0u);
        Batches.FindOrAdd(Key).Pending.Add(&B);
    }
}

void ANeonPilot::SubmitBoxes(bool bDynamic)
{
    // Moving vehicles never walk the entire scenery material table. Static
    // groups expire when the last tile using that material streams out.
    auto& Batches=bDynamic?TrafficBatches:SceneryBatches;
    for(auto It=Batches.CreateIterator();It;++It){
        auto& Group=It.Value();
        auto* ISM=Group.Mesh.Get();
        const int32 Want=Group.Pending.Num();
        if(!Want){
            if(!bDynamic){
                SignalMaterials.Remove(It.Key());
                ISM->DestroyComponent();
                It.RemoveCurrent();
            }else if(ISM->GetInstanceCount())ISM->ClearInstances();
            continue;
        }
        if(!ISM){
            const auto& B=*Group.Pending[0];
            const uint32 Kind=B.kind;
            const bool bPaved=Kind==2||Kind==10||Kind==11||Kind==18||Kind==19||Kind==27;
            const bool bSignal=Kind>=20&&Kind<=25;
            const bool bGlow=Kind==3||Kind==26||bSignal||(Kind>=28&&Kind<=30);
            ISM=NewObject<UInstancedStaticMeshComponent>(Street);
            Group.Mesh=ISM;
            ISM->SetupAttachment(Street->GetRootComponent());
            ISM->SetMobility(EComponentMobility::Movable);
            UStaticMesh* Geometry=(Kind==13||Kind==14)?Cone.Get():Kind==15?Sphere.Get():Kind==17?Cylinder.Get():Cube.Get();
            ISM->SetStaticMesh(Geometry?Geometry:Cube.Get());
            ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            ISM->SetCanEverAffectNavigation(false);
            ISM->SetCastShadow(!bGlow&&Kind!=6);
            UMaterialInterface* Parent=Kind==1?Building.Get():bPaved?Asphalt.Get():bGlow?Glow.Get():Surface.Get();
            if(Parent){
                auto* MID=UMaterialInstanceDynamic::Create(Parent,ISM);
                const FColor PaintColour(uint8(B.rgb>>16),uint8(B.rgb>>8),uint8(B.rgb));
                MID->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(PaintColour));
                if(bSignal){
                    SignalMaterials.Add(It.Key(),MID);
                    LastSignalCode=INDEX_NONE;
                }
                if(bPaved)MID->SetScalarParameterValue(TEXT("RoadType"),float(Kind));
                const float Rough=Kind==5||Kind==12?.075f:Kind==4?.21f:Kind>=13?.77f:.41f;
                MID->SetScalarParameterValue(TEXT("Finish"),Rough);
                ISM->SetMaterial(0,MID);
            }
            ISM->RegisterComponent();
        }
        const int32 Have=ISM->GetInstanceCount();
        if(Have>Want){
            RemovedInstances.Reset(Have-Want);
            for(int32 I=Have-1;I>=Want;--I)RemovedInstances.Add(I);
            ISM->RemoveInstances(RemovedInstances,true);
        }
        // Reuse a single buffer sized for the largest group. All calls use
        // local transforms; navigation and physics are disabled on these meshes.
        auto Prepare=[&](int32 First,int32 End){
            Transforms.Reset(End-First);
            for(int32 I=First;I<End;++I){
                const auto& B=*Group.Pending[I];
                Transforms.Emplace(FRotator(FMath::RadiansToDegrees(B.slope),FMath::RadiansToDegrees(B.rot),0),
                                   FVector(B.z,B.x,B.y)*100.0,FVector(B.d,B.w,B.h));
            }
        };
        if(Have){
            Prepare(0,FMath::Min(Have,Want));
            ISM->BatchUpdateInstancesTransforms(0,Transforms,false,Have>=Want,true);
        }
        if(Want>Have){
            Prepare(Have,Want);
            ISM->AddInstances(Transforms,false,false,false);
        }
        Group.Pending.Reset();
    }
}

void ANeonPilot::UpdatePhoto(float DeltaSeconds,int32 Width,int32 Height)
{
    // Freeze the simulation rather than pausing the world. The renderer must
    // keep producing frames for the orbit controls and screenshot request.
    Voice->UpdateDrive(Drive.model,0.f,false,false,true,DeltaSeconds);
    if(Photo.Pending()){
        // Consume touches during the write, so holding the shutter cannot
        // issue another request when the previous PNG becomes visible.
        HeldTouches=0;Photo.Finger=INDEX_NONE;
        for(int32 Id=0;Id<5;Id++){
            float X=0,Y=0;bool Down=false;
            GetInputTouchState(ETouchIndex::Type(Id),X,Y,Down);
            if(Down)HeldTouches|=1u<<Id;
        }
        return;
    }
    bool Exit=DeltaSeconds>0&&(WasInputKeyJustPressed(EKeys::P)||WasInputKeyJustPressed(EKeys::BackSpace));
    bool Hide=WasInputKeyJustPressed(EKeys::H);
    bool TimeChange=DeltaSeconds>0&&WasInputKeyJustPressed(EKeys::T);
    bool BeamChange=DeltaSeconds>0&&WasInputKeyJustPressed(EKeys::L);
    bool FrameChange=DeltaSeconds>0&&WasInputKeyJustPressed(EKeys::F);
    bool Shutter=DeltaSeconds>0&&WasInputKeyJustPressed(EKeys::SpaceBar);
    auto KeyAxis=[&](const FKey& Pos,const FKey& Neg){
        return float(IsInputKeyDown(Pos))-float(IsInputKeyDown(Neg));
    };
    Photo.Angle+=DeltaSeconds*1.8f*KeyAxis(EKeys::D,EKeys::A);
    Photo.Height+=DeltaSeconds*2.5f*KeyAxis(EKeys::W,EKeys::S);
    Photo.Fov+=DeltaSeconds*46.f*KeyAxis(EKeys::Q,EKeys::E);
    uint32 Touches=0;
    for(int32 Id=0;Id<5;Id++){
        float X=0,Y=0;bool Down=false;
        GetInputTouchState(ETouchIndex::Type(Id),X,Y,Down);
        if(!Down)continue;
        Touches|=1u<<Id;X/=Width;Y/=Height;
        if((HeldTouches&(1u<<Id))==0){
            if(Photo.Hidden)Hide=true;
            else if(Y<.2f&&X>.83f)Exit=true;
            else if(Y<.2f&&X>.65f)Hide=true;
            else if(PhotoBeam.Contains(X,Y))BeamChange=true;
            else if(Y<.2f&&X<.63f)TimeChange=true;
            else if(Y>.74f&&X>.74f)Shutter=true;
            else if(Y>.74f&&X<.175f)Photo.Fov+=8.f;
            else if(Y>.74f&&X<.34f)Photo.Fov-=8.f;
            else if(Y>.74f&&X<.49f)Photo.Open();
            else if(Y>.74f)FrameChange=true;
            else if(Photo.Finger==INDEX_NONE){Photo.Finger=Id;Photo.LastX=X;Photo.LastY=Y;}
        }else if(Photo.Finger==Id){
            Photo.Angle+=(X-Photo.LastX)*2.f*ND::RoadPi;
            Photo.Height+=(Photo.LastY-Y)*5.f;
            Photo.LastX=X;Photo.LastY=Y;
        }
    }
    HeldTouches=Touches;
    if(Photo.Finger!=INDEX_NONE&&(Touches&(1u<<Photo.Finger))==0)Photo.Finger=INDEX_NONE;
    if(Exit){Photo.Active=false;bTrafficDirty=true;return;}
    if(Hide)Photo.Hidden=!Photo.Hidden;
    if(TimeChange){
        Drive.setTime(float(ND::Scenic::nextHour(Drive.hour)),false);
        UpdateClock();
    }
    if(BeamChange)BeamMode=(BeamMode+1)%3;
    // Keep the traffic and the headlight sensor in the same frozen pose.
    const auto& Pose=Scene;
    UpdateBeams(Pose,DeltaSeconds);
    if(FrameChange)Photo.Landscape=!Photo.Landscape;
    Photo.Angle=ND::rad(Photo.Angle);
    Photo.Height=FMath::Clamp(Photo.Height,.45f,5.5f);
    Photo.Fov=FMath::Clamp(Photo.Fov,34.f,105.f);
    const float X=Pose.x,Z=Pose.z,Heading=Pose.angle;
    const float Bearing=Heading+Photo.Angle;
    const FVector Centre=FVector(Z,X,Photo.Landscape?1.55:.71)*100.;
    const FVector Eye=FVector(Z+6.15f*FMath::Cos(Bearing),X+6.15f*FMath::Sin(Bearing),Photo.Height)*100.;
    Chase->SetActorLocationAndRotation(Eye,(Centre-Eye).Rotation());
    Chase->GetCameraComponent()->SetFieldOfView(Photo.Landscape?FMath::Min(Photo.Fov+14.f,112.f):Photo.Fov);
    if(Shutter){Photo.Hidden=false;Photo.Capture(ND::Scenic::slot(Drive));}
}

void ANeonPilot::PlayerTick(float DeltaSeconds)
{
    Super::PlayerTick(DeltaSeconds);
    if(!Chase||!Street)return;
    int32 W=0,H=0;GetViewportSize(W,H);
    if(!W||!H)return;
    const double Now=FPlatformTime::Seconds();
    if(SampleStart==0.||Now-SampleStart>3.){
        SampleStart=Now;Frames=0;DisplayFPS=0;
    }else{
        ++Frames;
        if(Now-SampleStart>=1.){
            DisplayFPS=float(Frames/(Now-SampleStart));SampleStart=Now;Frames=0;
        }
    }
    if(WasInputKeyJustPressed(EKeys::I))bShowTelemetry=!bShowTelemetry;
    Photo.Update();
    ND::ReportFrames(Now, Photo.Active || bWaiting || bMap || bGarage || Drive.over || bTrialPicker ||
        (Trial.id>=0 && (Trial.finish>0.f || Trial.elapsed==0.f)) ? 0 :
        Trial.id>=0 ? 3 : Drive.cruise ? 1 : 2, W,H,bInlineRayTracing ? 2 : bSceneRayTracing ? 1 : 0);
    if(Photo.Active){UpdatePhoto(DeltaSeconds,W,H);return;}
    bool OpenPhoto=WasInputKeyJustPressed(EKeys::P);
    bool VisitNext=bMap&&WasInputKeyJustPressed(EKeys::V);
    float Axis=(IsInputKeyDown(EKeys::D)?1.f:0.f)-(IsInputKeyDown(EKeys::A)?1.f:0.f);
    bool Gas=IsInputKeyDown(EKeys::W),Brake=IsInputKeyDown(EKeys::S),Fire=IsInputKeyDown(EKeys::SpaceBar);
    bool Toggle=WasInputKeyJustPressed(EKeys::Enter),SwitchMode=WasInputKeyJustPressed(EKeys::F);
    bool ToggleMap=WasInputKeyJustPressed(EKeys::M);
    bool ToggleGarage=WasInputKeyJustPressed(EKeys::G);
    bool ChangeCamera=WasInputKeyJustPressed(EKeys::C);
    bool ViewChanged=false;
    bool BeamChange=WasInputKeyJustPressed(EKeys::L);
    bool StartRun=WasInputKeyJustPressed(EKeys::R);
    bool LeaveRun=WasInputKeyJustPressed(EKeys::B);
    bool NextRival=WasInputKeyJustPressed(EKeys::N);
    bool Ready=WasInputKeyJustPressed(EKeys::E);
    const bool InTrial=Trial.id>=0;
    const bool TrialDone=InTrial&&Trial.finish>0.f;
    bool ChooseTrial=WasInputKeyJustPressed(EKeys::J);
    int32 TrialChoice=INDEX_NONE;
    const int32 Match=Drive.launchTest?TimedRun.opponentId:INDEX_NONE;
    int32 Selection=ModelIndex(Drive.model);
    if(bGarage){
        if(WasInputKeyJustPressed(EKeys::Left))Selection=(Selection+3)%4;
        if(WasInputKeyJustPressed(EKeys::Right))Selection=(Selection+1)%4;
        if(WasInputKeyJustPressed(EKeys::Escape)||WasInputKeyJustPressed(EKeys::BackSpace))ToggleGarage=true;
        if(Axis!=0.f){OrbitAngle=ND::rad(OrbitAngle+Axis*DeltaSeconds*1.9f);ViewChanged=true;}
    }
    bool ClockAction[]={
        WasInputKeyJustPressed(EKeys::T),WasInputKeyJustPressed(EKeys::Y),WasInputKeyJustPressed(EKeys::U)
    };
    int32 Destination=INDEX_NONE;
    if(bTrialPicker){
        if(WasInputKeyJustPressed(EKeys::One))TrialChoice=0;
        if(WasInputKeyJustPressed(EKeys::Two))TrialChoice=1;
        if(WasInputKeyJustPressed(EKeys::Three))TrialChoice=2;
        if(WasInputKeyJustPressed(EKeys::BackSpace)||WasInputKeyJustPressed(EKeys::Escape))ChooseTrial=true;
    }else if(bMap||bGarage){
        const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
                             EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
        for(int32 I=0;I<(bMap?8:4);++I)if(WasInputKeyJustPressed(Digits[I])){
            if(bMap)Destination=I;else Selection=I;
        }
    }
    uint32 NewTouches=0;
    for(int32 Id=0;Id<5;Id++){
        float X=0,Y=0;bool Down=false;
        GetInputTouchState(ETouchIndex::Type(Id),X,Y,Down);
        if(!Down)continue;
        NewTouches|=1u<<Id;
        if(MenuTouches&(1u<<Id))continue;
        const bool Pressed=(HeldTouches&(1u<<Id))==0;
        X/=W;Y/=H;
        if(bTrialPicker){
            if(Pressed&&TrialPause.Contains(X,Y))ChooseTrial=true;
            if(Pressed&&Y>.241f&&Y<.709f)
                for(int32 I=0;I<3;I++)if(FMath::Abs(X-(.20f+.30f*I))<.138f)TrialChoice=I;
        }else if(InTrial){
            if(Pressed&&TrialCamera.Contains(X,Y))ChangeCamera=true;
            else if(Pressed&&TrialBeam.Contains(X,Y))BeamChange=true;
            else if(Pressed&&TrialPause.Contains(X,Y))Toggle=true;
            else if(bWaiting||TrialDone){
                if(Pressed&&TrialAgain.Contains(X,Y))StartRun=true;
                if(Pressed&&TrialChoose.Contains(X,Y))ChooseTrial=true;
                if(Pressed&&TrialExit.Contains(X,Y))LeaveRun=true;
            }else if(Y>.66f){
                if(X<.33f)Axis=X<.165f?-1.f:1.f;
                if(X>.63f&&X<.75f)Brake=true;
                if(X>=.75f)Gas=true;
            }
        }else if(bGarage){
            if(Pressed&&Y<.19f&&X>.71f){
                if(X<.838f)ToggleGarage=true;
                else Toggle=true;
            }else if(Pressed&&Y>.755f&&Y<.974f&&X>.02f&&X<.98f){
                Selection=FMath::Clamp(int32((X-.02f)/.24f),0,3);
            }else if(Pressed&&Y>.36f&&Y<.66f&&(X<.12f||X>.88f)){
                Selection=(Selection+(X<.5f?3:1))%4;
            }else if(Pressed&&Y>.19f&&Y<.74f&&OrbitFinger==INDEX_NONE){
                OrbitFinger=Id;OrbitX=X;
            }else if(OrbitFinger==Id){
                OrbitAngle=ND::rad(OrbitAngle+(X-OrbitX)*2.f*ND::RoadPi);
                OrbitX=X;ViewChanged=true;
            }
        }else if(!bMap&&Y>=ClockTop&&Y<ClockBottom){
            if(Pressed){
                for(int32 I=0;I<3;I++){
                    if(X>=ClockButtons[I].Left&&X<ClockButtons[I].Right)ClockAction[I]=true;
                }
                if(X>=GarageButton.Left&&X<GarageButton.Right)ToggleGarage=true;
                if(X>=BeamButton.Left&&X<BeamButton.Right)BeamChange=true;
                if(X>=CameraButton.Left&&X<CameraButton.Right)ChangeCamera=true;
                if(X>=SprintButton.Left&&X<SprintButton.Right)StartRun=true;
            }
        }else if(Y<.203f&&X>.825f){
            if(Pressed){if(bMap)ToggleMap=true;else Toggle=true;}
        }else if(bMap){
            if(Pressed&&X<.20f&&Y<.20f)VisitNext=true;
            else if(Pressed&&!Drive.launchTest&&TrialMapButton.Contains(X,Y))ChooseTrial=true;
            else if(Pressed&&X>.15f&&X<.85f&&Y>.23f&&Y<.87f){
                int32 Row=FMath::Clamp(int32((Y-.23f)/.16f),0,3);
                Destination=2*Row+(X>.5f?1:0);
            }
        }else if(Y<.203f&&X>.68f){
            if(Pressed)ToggleMap=true;
        }else if(X>=.022f&&X<=.652f&&Y>=.026f&&Y<=.193f){
            if(Pressed){bShowTelemetry=!bShowTelemetry;MenuTouches|=1u<<Id;}
        }else if(X<.19f&&Y>.30f&&Y<.40f){
            if(Pressed)OpenPhoto=true;
        }else if(Y>.303f&&Y<.406f&&X>.73f){
            if(Pressed){if(Drive.launchTest)LeaveRun=true;else ChooseTrial=true;}
        }else if(bWaiting||Drive.over){
            if(Pressed&&Y>.52f&&Y<.68f&&X>.16f&&X<.84f){SwitchMode=X>.5f;Toggle=!SwitchMode;}
            else if(Pressed&&Y>.74f&&Y<.91f&&X>.16f&&X<.84f){
                if(X<.5f)ToggleGarage=true;else StartRun=true;
            }
        }else if(Drive.launchTest&&X<.56f&&Y>.745f&&Y<.935f){
            if(Pressed){if(X<.35f)NextRival=true;else Ready=true;}
        }else if(Y>.59f){
            if(X<.33f)Axis=X<.165f?-1.f:1.f;
            if(X>.63f&&X<.75f)Brake=true;
            if(X>=.75f&&X<.87f)Gas=true;
            if(X>=.87f)Fire=true;
        }
    }
    // A finger held over a course card or the result panel must be released
    // before it can steer, brake or trigger a timed launch underneath it.
    MenuTouches&=NewTouches;
    if(bTrialPicker||(InTrial&&(bWaiting||TrialDone||LeaveRun||Toggle)))MenuTouches=NewTouches;
    HeldTouches=NewTouches;
    if(OrbitFinger!=INDEX_NONE&&(HeldTouches&(1u<<OrbitFinger))==0)OrbitFinger=INDEX_NONE;
    if(OpenPhoto&&!bGarage&&!bMap&&!InTrial&&!bTrialPicker){
        Photo.Open();UpdatePhoto(0.f,W,H);return;
    }
    if(BeamChange&&!bMap&&!bGarage&&!bTrialPicker)BeamMode=(BeamMode+1)%3;
    if(!bMap&&!bGarage&&!bTrialPicker&&!InTrial){
        if(ClockAction[0])Drive.setTraffic((Drive.trafficLevel+1)%4);
        if(ClockAction[1])Drive.setTime(float((FMath::FloorToInt(Drive.hour)+1)%24),false);
        if(ClockAction[2])Drive.setTime(Drive.hour,true);
        if(ClockAction[0]||ClockAction[1]||ClockAction[2])bTrafficDirty=true;
        if(ChangeCamera){CameraMode=(CameraMode+1)%3;ViewChanged=true;}
    }
    // Both events use launchTest to close the roads. Dispatch trials first,
    // so a turn, restart or pause cannot arm or reset the straight-line duel.
    bool SkipStep=false;
    if(bTrialPicker){
        SkipStep=true;
        if(TrialChoice!=INDEX_NONE)StartTrial(TrialChoice);
        else if(ChooseTrial||LeaveRun||ToggleMap||Toggle)bTrialPicker=false;
    }else if(ChooseTrial&&!bGarage&&(!Drive.launchTest||InTrial)){
        bTrialPicker=true;
    }else if(InTrial){
        if(LeaveRun){RestoreStreet();SkipStep=true;}
        else if(StartRun||(TrialDone&&Toggle)){StartTrial(Trial.id);SkipStep=true;}
        else if(Toggle)bWaiting=!bWaiting;
        else if(ChangeCamera){CameraMode=(CameraMode+1)%3;ViewChanged=true;}
    }else if(bGarage){
        if(Drive.model!=FirstModel+Selection){
            Drive.model=FirstModel+Selection;bTrafficDirty=true;
        }
        if(ToggleGarage||Toggle){
            bGarage=false;OrbitFinger=INDEX_NONE;bTrafficDirty=true;
            if(ToggleGarage)Drive.model=EntryModel;
            else{
                if(Drive.launchTest)StartSprint(Match);
                else if(Drive.over)Drive.reset(Drive.cruise);
                Drive.speed=FMath::Min(Drive.speed,Drive.profile().top);
                bWaiting=false;
            }
        }
    }else if(ToggleGarage&&!bMap){
        EntryModel=Drive.model;OrbitAngle=.82f;OrbitFinger=INDEX_NONE;
        bGarage=true;bTrafficDirty=true;
    }else if(StartRun&&!bMap)StartSprint(Match);
    else if(LeaveRun&&Drive.launchTest&&!bMap){
        RestoreStreet();
        SkipStep=true;
    }else if(NextRival&&Drive.launchTest&&!bMap&&!bWaiting){
        StartSprint(Match<0?FirstModel:Match<FirstModel+3?Match+1:INDEX_NONE);
    }else if(Ready&&Match>=0&&!bMap&&!bWaiting){
        TimedRun.arm(FMath::FRandRange(1.5f,3.5f));
    }else if(VisitNext&&Photo.Next()!=INDEX_NONE){
        ND::Scenic::visit(Drive,Photo.Next());
        bWaiting=true;bMap=false;bTrafficDirty=true;Photo.Open();
        Photo.Landscape=true;Photo.Angle=.72f-ND::RoadPi;
    }else if(Destination!=INDEX_NONE){
        ND::Scenic::arrive(Drive,Destination,Drive.regionX,Drive.regionZ);
        bWaiting=false;bMap=false;bTrafficDirty=true;
    }else if(ToggleMap)bMap=!bMap;
    else if(SwitchMode&&!bMap){Drive.reset(!Drive.cruise);bWaiting=false;}
    else if(Toggle){
        if(bMap)bMap=false;
        else if(Drive.over){Drive.reset(Drive.cruise);bWaiting=false;}
        else bWaiting=!bWaiting;
    }
    const bool TrialStopped=Trial.id>=0&&(Trial.finish>0.f||(Trial.elapsed==0.f&&(!Gas||Brake)));
    if(!SkipStep&&!bWaiting&&!bMap&&!bGarage&&!Drive.over&&!bTrialPicker&&!TrialStopped){
        const double Before=Drive.trip;
        const float FrameTime=FMath::Min(.12f,DeltaSeconds);
        if(Trial.id>=0){
            // Stage subdivides the frame at 240 Hz and resolves the exact
            // gate and finish crossings inside the final interval.
            const int32 Passed=Trial.passed,Missed=Trial.missed;
            Trial.tick(Drive,FrameTime,Axis,Gas,Brake);
            Pace.sample(Trial,Drive);
            if(Passed!=Trial.passed||Missed!=Trial.missed){
                GateNoticeUntil=Trial.elapsed+.85f;
                bGateMissed=Trial.missed!=Missed;
            }
            if(Trial.finish>0.f)RecordTrial();
        }else for(float T=FrameTime;T>0;T-=1.f/120){
            const float StepTime=FMath::Min(T,1.f/120);
            if(Drive.launchTest)TimedRun.tick(Drive,StepTime,Gas,Brake);
            else Drive.step(StepTime,Axis,Gas,Brake,Fire);
        }
        if(Drive.trip>=Before)WheelTravel+=(Drive.trip-Before)*(Drive.speed<0?-1.:1.);
        bTrafficDirty=true;
    }
    Voice->UpdateDrive(Drive.model,Drive.speed*3.6f,Gas,bGarage,
                       bWaiting||bMap||Drive.over||bTrialPicker||Trial.finish>0.f,DeltaSeconds);
    if(bTrafficDirty){
        StreamTiles();
        UpdateClock();
        Scene=ND::scenePose(Drive);
    }
    const auto& Pose=Scene;
    UpdateBeams(Pose,DeltaSeconds);
    if(!bTrafficDirty){
        if(ViewChanged)PositionDriveCamera();
        return;
    }
    bTrafficDirty=false;
    const bool RollChanged=Drive.model!=MeshModel||WheelTravel!=ShownWheelTravel;
    BuildVehicle();
    if(bGarage)Traffic.clear();
    else{
        Pose.dynamic(Traffic,true);
        if(Trial.id>=0)Trial.track(Traffic);
        else if(Drive.launchTest)TimedRun.track(Traffic);
    }
    const float HeadingX=FMath::Sin(Pose.angle),HeadingZ=FMath::Cos(Pose.angle);
    NearbyCars=0;
    QueuedCars=Drive.queuedCount();
    TargetCars=Drive.targetCars();
    for(int32 I=0;!bGarage&&I<Pose.activeCount();I++){
        const auto& Car=Pose.cars[I];
        if(Car.type!=0)continue;
        // Use simulation metres for the HUD and bent road space for lamps.
        const float X=Drive.cars[I].x-Drive.x,Z=Drive.cars[I].z-Drive.z;
        if(X*X+Z*Z<250.f*250.f)++NearbyCars;
        if(!Car.braking)continue;
        const float Depth=(Car.x-Pose.x)*HeadingX+(Car.z-Pose.z)*HeadingZ;
        if(Depth< -7.f||Depth>245.f)continue;
        const float A=Car.dir+(Car.speed<0?ND::RoadPi:0.f);
        ND::box(Traffic,Car.x-2.185f*FMath::Sin(A),.94f,Car.z-2.185f*FMath::Cos(A),
                .66f,.079f,.041f,0xff2612,3,A);
    }
    GatherBoxes(Traffic,true);
    SubmitBoxes(true);
    // Unreal X is forward and Z is up. Shared simulation X is east and Z north.
    const float Yaw=FMath::RadiansToDegrees(Pose.angle);
    const FVector Centre=FVector(Pose.z,Pose.x,0)*100.;
    const float Sway=bGarage?0.f:Pose.vx;
    Body->SetWorldLocationAndRotation(Centre,FRotator(0,Yaw+Sway*.48f,Sway*.16f));
    auto Roll=[](const auto& Axles,int32 Id,double Distance){
        const auto& Geometry=ProductionDetail::get(Id);
        for(int32 I=0;I<Axles.Num();++I){
            const double Angle=std::remainder(Distance/Geometry.wheels[I].r,6.283185307179586);
            Axles[I]->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(Angle),0,0));
        }
    };
    if(RollChanged){
        Roll(Wheels,Drive.model,WheelTravel);
        ShownWheelTravel=WheelTravel;
    }
    const bool Racing=Drive.launchTest&&Trial.id<0&&!bGarage&&TimedRun.opponentId>=0;
    // The duel and closed-road trial never coexist. Borrow the rival's pose
    // buffer and mesh, keeping playback completely outside traffic physics.
    auto& Other=TimedRun.opponent;
    bool ShowRival=Racing;
    if(Trial.id>=0&&Trial.finish<=0.f&&Pace.previousTime()>0.f){
        float PreviousProgress=0.f;
        if(Pace.pose(Trial.elapsed,Other,PreviousProgress)){
            PaceGap=Trial.progress-PreviousProgress;
            const float DX=Other.x-Pose.x,DZ=Other.z-Pose.z;
            const float Depth=DX*HeadingX+DZ*HeadingZ;
            const float Side=FMath::Abs(DX*HeadingZ-DZ*HeadingX);
            // Hide overlapping cars and keep the chase camera clear.
            ShowRival=Depth> -10.f&&Depth<390.f&&(Depth>5.3f||Side>3.15f);
        }
    }
    if(ShowRival){
        BuildVehicle(true);
        RivalBody->SetWorldLocationAndRotation(FVector(Other.z,Other.x,0)*100.,
            FRotator(0,FMath::RadiansToDegrees(Other.angle)+Other.vx*.48f,Other.vx*.16f));
        Roll(RivalWheels,Other.model,Other.trip);
    }
    if(RivalBody&&RivalBody->IsVisible()!=ShowRival)RivalBody->SetVisibility(ShowRival,true);
    PositionDriveCamera();
    if(Photo.Active)UpdatePhoto(0.f,W,H);
}

void ANeonPilot::PositionDriveCamera()
{
    const auto& Pose=Scene;
    const FVector Centre=FVector(Pose.z,Pose.x,0)*100.;
    if(bGarage){
        const float Bearing=Pose.angle+OrbitAngle;
        const FVector Eye=Centre+FVector(612.*FMath::Cos(Bearing),612.*FMath::Sin(Bearing),174.);
        Chase->SetActorLocationAndRotation(Eye,(Centre+FVector(0,0,71)-Eye).Rotation());
        Chase->GetCameraComponent()->SetFieldOfView(68.f);
    }else{
        const bool Racing=Drive.launchTest&&Trial.id<0&&TimedRun.opponentId>=0;
        const bool Bonnet=CameraMode==2;
        const float BackYaw=Pose.angle-(Bonnet?0.f:Pose.vx*.005f);
        const float Back=Bonnet?-.86f:CameraMode==1?9.5f:6.3f;
        const float Up=Bonnet?1.34f:CameraMode==1?3.85f:2.39f;
        const float Shoulder=Racing&&!Bonnet?-1.65f:0.f;
        const FVector Eye=Centre+FVector(-Back*FMath::Cos(BackYaw),Shoulder-Back*FMath::Sin(BackYaw),Up)*100.;
        const float Pitch=Bonnet?-2.3f:CameraMode==1?-8.2f:-6.6f;
        Chase->SetActorLocationAndRotation(Eye,FRotator(Pitch,FMath::RadiansToDegrees(BackYaw),Pose.vx*.13f));
        const float Fov=Bonnet?84.f:CameraMode==1?101.f:88.f;
        Chase->GetCameraComponent()->SetFieldOfView(Fov+ND::sat(FMath::Abs(Pose.speed)/100.f)*7.f);
    }
}

void ANeonOverlay::DrawHUD()
{
    Super::DrawHUD();
    auto* PC=Cast<ANeonPilot>(GetOwningPlayerController());
    if(!PC||!Canvas||!GEngine)return;
    const float W=Canvas->SizeX,H=Canvas->SizeY,K=H/460.f;
    const FLinearColor Aqua(.16f,1,.87f),Dark(.006f,.012f,.029f,.83f);
    const FLinearColor Gold(1.f,.62f,.14f),White=FLinearColor::White;
    const auto& D=PC->Drive;
    const auto& Model=Models[ModelIndex(D.model)];
    auto LabelAt=[&](float X,float Y,float Span,float Size,const FString& Caption,FLinearColor Tint){
        float TW=0,TH=0;
        GetTextSize(Caption,TW,TH,GEngine->GetMediumFont(),1.f);
        const float Scale=FMath::Min(Size*K,Span*W/FMath::Max(TW,1.f));
        DrawText(Caption,Tint,X*W-TW*Scale*.5f,Y*H-TH*Scale*.5f,GEngine->GetMediumFont(),Scale);
    };
    auto Pad=[&](float X,float Y,float Span,const FString& Label){
        DrawRect(Dark,(X-Span*.5f)*W,(Y-.064f)*H,Span*W,.128f*H);
        LabelAt(X,Y,Span*.9f,1.08f,Label,Aqua);
    };
    auto TrialButton=[&](const FTrialPad& Bounds,const FString& Label){
        Pad(Bounds.X,Bounds.Y,Bounds.Span,Label);
    };
    const TCHAR* BeamLabel=PC->BeamMode==1?TEXT("L  近光"):PC->BeamMode==2?TEXT("L  遠光"):
        PC->Beams.raised?TEXT("L  自動・遠光"):TEXT("L  自動・近光");
    if(PC->bTrialPicker){
        DrawRect(Dark,0,0,W,H);
        LabelAt(.28f,.102f,.44f,1.4f,TEXT("封路計時賽    /    選擇路線"),White);
        LabelAt(.659f,.102f,.29f,1.05f,Model.Name,Aqua);
        TrialButton(TrialPause,TEXT("J   返回"));
        const FLinearColor Accents[]={FLinearColor(1.f,.18f,.43f),Gold,Aqua};
        for(int32 I=0;I<3;I++){
            const float X=.20f+.30f*I;
            const auto& Accent=Accents[I];
            DrawRect(FLinearColor(.018f,.036f,.062f,.96f),(X-.138f)*W,.241f*H,.276f*W,.468f*H);
            DrawRect(Accent,(X-.138f)*W,.241f*H,.276f*W,.009f*H);
            LabelAt(X,.326f,.247f,1.35f,FString::Printf(TEXT("%d   %s"),I+1,TrialNames[I]),White);
            LabelAt(X,.419f,.242f,1.f,TrialSettings[I],Accent);
            LabelAt(X,.527f,.241f,1.52f,TrialLengths[I],White);
            LabelAt(X,.644f,.24f,.98f,TrialBestText(PC->TrialBestMs[I][ModelIndex(D.model)]),Aqua);
        }
        LabelAt(.5f,.808f,.88f,1.12f,TEXT("按住 W 或油門起計    ·    A / D 左右移動穿過光門    ·    每漏一門加 2 秒"),White);
        LabelAt(.5f,.89f,.86f,.95f,TEXT("同車重跑可追逐上次完賽的車影    ·    車影僅保留至離開遊戲    ·    B 返回街道"),Aqua);
        return;
    }
    const auto& Event=PC->Trial;
    if(Event.id>=0){
        const bool Done=Event.finish>0.f;
        const float Previous=PC->Pace.previousTime();
        const float Penalty=Event.missed*ND::Stage::penalty;
        const bool More=Event.passed+Event.missed<Event.count();
        const FString Time=FString::Printf(TEXT("%.3f s"),Done?Event.finish:Event.elapsed+Penalty);
        DrawRect(Dark,.022f*W,.04f*H,.502f*W,.128f*H);
        LabelAt(.148f,.078f,.232f,1.13f,FString::Printf(TEXT("%s   /   %.0f km/h"),TrialNames[Event.id],
            Done?Event.trap:D.speed*3.6f),White);
        LabelAt(.148f,.134f,.232f,.93f,FString::Printf(TEXT("%.0f / %.0f m    ·    %.0f FPS"),
            Event.progress,Event.length,PC->DisplayFPS),Aqua);
        LabelAt(.398f,.078f,.232f,1.16f,Time,White);
        LabelAt(.398f,.134f,.232f,.94f,FString::Printf(TEXT("通過 %d / %d    ·    罰時 +%.0f s"),
            Event.passed,Event.count(),Penalty),Event.missed?Gold:Aqua);
        DrawRect(Aqua,.022f*W,.168f*H,.502f*W*ND::sat(Event.progress/FMath::Max(1.f,Event.length)),.007f*H);
        TrialButton(TrialBeam,BeamLabel);
        TrialButton(TrialCamera,FString::Printf(TEXT("C  %s"),ViewNames[PC->CameraMode]));
        TrialButton(TrialPause,Done?TEXT("Enter  再跑"):PC->bWaiting?TEXT("Enter  繼續"):TEXT("Enter  暫停"));
        if(PC->bWaiting||Done){
            DrawRect(Dark,.123f*W,.246f*H,.754f*W,.626f*H);
            DrawRect(Aqua,.123f*W,.246f*H,.006f*W,.626f*H);
            const TCHAR* Status=PC->bTrialRecord?(PC->bTrialSaved?TEXT("刷新最佳紀錄"):TEXT("新紀錄，僅本次有效")):
                Done?TEXT("完賽"):TEXT("已暫停");
            LabelAt(.5f,.329f,.65f,1.17f,FString::Printf(TEXT("%s    /    %s    /    %s"),
                Model.Name,TrialNames[Event.id],Status),PC->bTrialRecord?Gold:Aqua);
            LabelAt(.5f,.448f,.56f,2.15f,Time,White);
            LabelAt(.5f,.554f,.66f,1.02f,FString::Printf(TEXT("實跑 %.3f s    ·    漏門 %d    ·    加時 %.0f s"),
                Event.elapsed,Event.missed,Penalty),Gold);
            FString Best=TrialBestText(PC->TrialBestMs[Event.id][ModelIndex(D.model)]);
            if(Done&&Previous>0.f){
                const float Diff=Event.elapsed-Previous;
                Best+=FMath::Abs(Diff)<.0005f?FString(TEXT("    /    實跑與上次相同")):
                    FString::Printf(TEXT("    /    實跑比上次%s %.3f s"),Diff<0?TEXT("快"):TEXT("慢"),FMath::Abs(Diff));
            }
            LabelAt(.5f,.627f,.66f,.99f,Done?FString::Printf(TEXT("終速 %.1f km/h    /    %s"),Event.trap,*Best):Best,White);
            TrialButton(TrialAgain,TEXT("R   重跑"));
            TrialButton(TrialChoose,TEXT("J   換賽道"));
            TrialButton(TrialExit,TEXT("B   返回街道"));
            return;
        }
        if(Event.elapsed<=0.f){
            DrawRect(Dark,.179f*W,.222f*H,.642f*W,.086f*H);
            LabelAt(.5f,.265f,.61f,.99f,Previous>0.f?
                FString::Printf(TEXT("追逐上次車影    ·    實跑 %.3f s    ·    踩油門起計"),Previous):
                FString(TEXT("踩油門起計    ·    將下方白線移進色帶    ·    漏門加 2 秒")),Gold);
        }else if(Event.elapsed<PC->GateNoticeUntil){
            DrawRect(Dark,.022f*W,.194f*H,.272f*W,.08f*H);
            LabelAt(.158f,.234f,.25f,1.f,PC->bGateMissed?TEXT("漏門    +2 s"):TEXT("成功穿門"),
                    PC->bGateMissed?FLinearColor(1.f,.21f,.15f):Aqua);
        }
        if(Previous>0.f&&Event.elapsed>0.f){
            const float Gap=PC->PaceGap;
            DrawRect(Dark,.677f*W,.194f*H,.288f*W,.08f*H);
            LabelAt(.821f,.234f,.268f,1.f,FMath::Abs(Gap)<.05f?FString(TEXT("與上次車影同進度")):
                FString::Printf(TEXT("%s上次車影   %.1f m"),Gap>0?TEXT("領先"):TEXT("落後"),FMath::Abs(Gap)),
                Gap>=0.f?Aqua:Gold);
        }
        // The coloured span is the valid range for the car's centre, mapped
        // onto the same 20 m road cross-section as the white position marker.
        DrawRect(Dark,.345f*W,.76f*H,.271f*W,.16f*H);
        const float Lane=Event.nextLane();
        const bool Aligned=FMath::Abs(D.offset-Lane)<=ND::Stage::tolerance;
        const FLinearColor Cue=More&&Lane>0?Gold:Aqua;
        const TCHAR* Target=More?(Lane<0?TEXT("左門"):TEXT("右門")):TEXT("終點");
        LabelAt(.48f,.81f,.25f,1.03f,FString::Printf(TEXT("%s   %.0f m%s"),Target,Event.nextDistance(),
            More&&Aligned?TEXT("   已對準"):TEXT("")),Cue);
        DrawRect(FLinearColor(.16f,.20f,.26f),.365f*W,.868f*H,.23f*W,.013f*H);
        if(More)DrawRect(Cue,(.48f+(Lane-ND::Stage::tolerance)*.0115f)*W,.861f*H,
                          2*ND::Stage::tolerance*.0115f*W,.027f*H);
        DrawRect(White,(.477f+D.offset*.0115f)*W,.846f*H,.006f*W,.057f*H);
        Pad(.087f,.84f,.13f,TEXT("A  <"));Pad(.24f,.84f,.13f,TEXT(">  D"));
        Pad(.69f,.84f,.107f,TEXT("S  煞車"));Pad(.86f,.84f,.196f,TEXT("W  油門"));
        return;
    }
    const auto& Album=PC->Photo;
    if(Album.Active){
        if(Album.Hidden||Album.Pending())return;
        const int32 Site=ND::Scenic::site(D),Light=ND::Scenic::period(D.hour);
        const bool Stamped=Album.Has(ND::Scenic::slot(D));
        DrawRect(Dark,.02f*W,.035f*H,.61f*W,.142f*H);
        LabelAt(.325f,.079f,.57f,1.12f,FString::Printf(TEXT("%s   /   %s    ·    %d / 32   ·   T 換時段"),
            Site>=0?ScenicStops[Site]:TEXT("自由取景"),ScenicLight[Light],Album.Count()),White);
        const TCHAR* Hint=Site<0?TEXT("景點 650 m 內可收藏，其他地點也能拍照"):
            Stamped?TEXT("已收藏此時段，仍可拍攝新照片"):TEXT("拍照後即可收藏這個景點與時段");
        LabelAt(.325f,.135f,.57f,.91f,Hint,Stamped?Aqua:Gold);
        Pad(.74f,.104f,.163f,TEXT("H   隱藏介面"));
        TrialButton(PhotoBeam,BeamLabel);
        Pad(.90f,.104f,.14f,TEXT("P   返回"));
        Pad(.094f,.856f,.145f,TEXT("Q   縮小"));
        Pad(.255f,.856f,.145f,TEXT("E   放大"));
        Pad(.412f,.856f,.139f,TEXT("重設"));
        Pad(.855f,.856f,.22f,TEXT("Space    拍照"));
        Pad(.612f,.856f,.22f,Album.Landscape?TEXT("F   風景構圖"):TEXT("F   賞車構圖"));
        LabelAt(.5f,.715f,.54f,.85f,FString::Printf(TEXT("高度 %.1f m   ·   拖曳旋轉升降  /  WASD"),Album.Height),Aqua);
        if(!Album.Notice.IsEmpty()){
            DrawRect(Dark,.27f*W,.659f*H,.46f*W,.081f*H);
            LabelAt(.5f,.7f,.43f,.96f,Album.Notice,Gold);
        }
        return;
    }
    if(PC->bGarage){
        DrawRect(Dark,.02f*W,.025f*H,.68f*W,.145f*H);
        DrawRect(Aqua,.02f*W,.025f*H,.005f*W,.145f*H);
        LabelAt(.19f,.069f,.295f,1.28f,Model.Name,White);
        LabelAt(.19f,.13f,.29f,.9f,Model.Powertrain,Aqua);
        LabelAt(.514f,.067f,.296f,1.03f,FString::Printf(TEXT("%d PS   /   %.0f km/h"),
                Model.PS,D.profile().top*3.6f),White);
        LabelAt(.514f,.129f,.296f,.93f,FString::Printf(TEXT("0–100 km/h   %.1f s"),D.profile().zero100),Gold);
        Pad(.772f,.096f,.12f,TEXT("G  返回"));
        Pad(.914f,.096f,.138f,TEXT("Enter  出發"));
        Pad(.063f,.5f,.078f,TEXT("<"));Pad(.937f,.5f,.078f,TEXT(">"));
        DrawRect(Dark,.23f*W,.677f*H,.54f*W,.064f*H);
        LabelAt(.5f,.709f,.51f,.84f,TEXT("拖曳或按 A / D 旋轉    ·    車輛為遊戲模擬，與原廠無關"),White);
        const FLinearColor Paint[]={FLinearColor(.9f,.035f,.05f),Gold,White,FLinearColor(.03f,.42f,1.f)};
        for(int32 I=0;I<4;I++){
            const bool Picked=I==ModelIndex(D.model);
            const float X=.14f+.24f*I;
            DrawRect(Picked?FLinearColor(.04f,.14f,.17f,.97f):Dark,(X-.115f)*W,.766f*H,.23f*W,.2f*H);
            DrawRect(Picked?Aqua:Paint[I],(X-.115f)*W,.766f*H,.23f*W,(Picked?.012f:.005f)*H);
            LabelAt(X,.832f,.21f,1.03f,FString::Printf(TEXT("%d   %s"),I+1,Models[I].Name),Picked?Aqua:White);
            LabelAt(X,.91f,.206f,.86f,FString::Printf(TEXT("%d PS     %.0f km/h"),Models[I].PS,
                    ND::driveProfiles[FirstModel+I].top*3.6f),White);
        }
        return;
    }
    if(D.flash>0)DrawRect(FLinearColor(1.f,.08f,.18f,.5f*D.flash),0,0,W,H);
    if(PC->bMap){
        DrawRect(Dark,0,0,W,H);
        Pad(.11f,.104f,.175f,Album.Next()!=INDEX_NONE?TEXT("V  下一枚印記"):TEXT("全部完成"));
        Pad(.403f,.104f,.38f,FString::Printf(TEXT("快速傳送    /    風景收藏    %d / 32"),Album.Count()));
        if(!D.launchTest)TrialButton(TrialMapButton,TEXT("J   計時賽"));
        Pad(.9f,.104f,.13f,TEXT("M   返回"));
        for(int32 I=0;I<ND::Scenic::sites;++I){
            const float X=I%2?.675f:.325f,Y=.31f+.16f*(I/2);
            DrawRect(Dark,(X-.167f)*W,(Y-.071f)*H,.334f*W,.142f*H);
            LabelAt(X,Y-.031f,.31f,1.03f,FString::Printf(TEXT("%d   %s"),I+1,ScenicStops[I]),White);
            for(int32 J=0;J<ND::Scenic::periods;++J){
                const float LX=X+(J-1.5f)*.077f;
                const bool Done=Album.Has(J*ND::Scenic::sites+I);
                if(Done)DrawRect(Aqua,(LX-.034f)*W,(Y+.005f)*H,.068f*W,.049f*H);
                LabelAt(LX,Y+.029f,.064f,.80f,ScenicLight[J],Done?FLinearColor::Black:White);
            }
        }
        LabelAt(.5f,.928f,.87f,.92f,TEXT("點選景點傳送，按 P 拍照    ·    亮色為已收藏    ·    V 可直達缺少的時段"),Aqua);
        return;
    }
    const TCHAR* Place=D.onRing?TEXT("OUTER RING"):DistrictNames[int(ND::WorldDetail::region(D.x,D.z,D.regionX,D.regionZ))];
    DrawRect(Dark,.022f*W,.026f*H,.63f*W,.167f*H);
    // Report what this scene can use, independent of the GPU's utilization.
    const TCHAR* RayInfo=PC->bInlineRayTracing?TEXT("INLINE READY"):
        PC->bSceneRayTracing?TEXT("READY"):TEXT("OFF");
    const FString& Sensors=ND::DriveTelemetry(PC->bShowTelemetry);
    if(!Sensors.IsEmpty()){
        DrawRect(Dark,.376f*W,.306f*H,.352f*W,.09f*H);
        LabelAt(.552f,.351f,.334f,.93f,Sensors,Aqua);
    }
    LabelAt(.337f,.058f,.596f,1.f,FString::Printf(TEXT("%03d km/h  /  %s  /  %.1f km  /  %.0f FPS  /  UE RT %s"),
       int32(FMath::RoundToInt(D.speed*3.6f)),Model.Name,D.meters*.001f,PC->DisplayFPS,
       RayInfo),White);
    FString Route=D.junction<0?FString():FString::Printf(TEXT("   /   %s %d M"),
       D.turn<0?TEXT("LEFT"):D.turn>0?TEXT("RIGHT"):TEXT("EXIT"),int32(D.junction));
    if(!D.cruise)Route=FString::Printf(TEXT("   /   HP %03d   /   %02d OF 10"),int32(D.health),D.kills);
    if(D.cruise)Route+=FString::Printf(TEXT("    /    PASSES %d"),D.passCount);
    if(D.launchTest){
        const ND::Sprint& Run=PC->TimedRun.player;
        const FString Split=Run.split>0?FString::Printf(TEXT("%.3f s"),Run.split):FString(TEXT("—"));
        LabelAt(.337f,.106f,.59f,1.f,FString::Printf(TEXT("0–100 km/h   %s    /    %.0f m    /    %.3f s"),
             *Split,FMath::Min(D.meters,400.f),Run.elapsed),Aqua);
        FString Hint=Run.finish>0?FString::Printf(TEXT("400 m   %.3f s    /    終點 %.1f km/h"),Run.finish,Run.trap):
            Run.started?FString(TEXT("直線測試中    ·    停車三秒重新起跑")):FString(TEXT("按住油門或 W 起跑    ·    400 m 直線測試"));
        const auto& Race=PC->TimedRun;
        if(Race.opponentId>=0){
            if(Race.lights<0)Hint=TEXT("按 E 準備，綠燈後再踩油門    ·    搶跑延遲 0.8 秒");
            else if(Race.reaction<0)Hint=Race.jumped?TEXT("搶跑！綠燈後延遲 0.8 秒起跑"):
                Race.lights>0?TEXT("紅燈等待  ·  放開油門"):TEXT("綠燈！按住油門或 W");
            else{
                Hint=FString::Printf(TEXT("%s反應 %.3f s    /    AI 反應 %.3f s"),
                    Race.jumped?TEXT("搶跑  "):TEXT(""),Race.reaction,Race.rivalReaction);
                if(Run.finish>0)Hint+=FString::Printf(TEXT("    /    終點 %.1f km/h"),Run.trap);
            }
        }
        LabelAt(.337f,.155f,.59f,.91f,Hint,Gold);
    }else{
        LabelAt(.337f,.106f,.59f,.88f,FString(Place)+Route,Aqua);
        LabelAt(.337f,.155f,.59f,.82f,FString::Printf(TEXT("分區 %lld / %lld     附近 %d     排隊 %d     目標 %d"),
             (long long)D.regionX,(long long)D.regionZ,PC->NearbyCars,PC->QueuedCars,PC->TargetCars),White);
    }
    auto Readout=[&](FClockButton Bounds,const FString& Label,FLinearColor Colour){
        const float Width=(Bounds.Right-Bounds.Left)*W;
        DrawRect(Dark,Bounds.Left*W,ClockTop*H,Width,(ClockBottom-ClockTop)*H);
        float TW=0,TH=0;
        GetTextSize(Label,TW,TH,GEngine->GetMediumFont(),1.f);
        const float Scale=FMath::Min(.87f*K,.91f*Width/FMath::Max(TW,1.f));
        DrawText(Label,Colour,Bounds.Left*W+(Width-TW*Scale)*.5f,
                 ((ClockTop+ClockBottom)*H-TH*Scale)*.5f,GEngine->GetMediumFont(),Scale);
    };
    const int32 Minutes=FMath::FloorToInt(D.hour*60.f)%1440;
    Readout(ClockButtons[0],FString::Printf(TEXT("T  %s"),DensityNames[D.trafficLevel]),Aqua);
    Readout(ClockButtons[1],FString::Printf(TEXT("Y  %02d:%02d"),Minutes/60,Minutes%60),FLinearColor::White);
    Readout(ClockButtons[2],D.autoTime?TEXT("U  AUTO"):TEXT("U  FIXED"),D.autoTime?Aqua:FLinearColor::White);
    Readout(BeamButton,BeamLabel,PC->Beams.raised?FLinearColor(.26f,.67f,1.f):White);
    Readout(GarageButton,TEXT("G  車庫"),Aqua);
    Readout(CameraButton,FString::Printf(TEXT("C  %s"),ViewNames[PC->CameraMode]),White);
    Readout(SprintButton,D.launchTest?TEXT("R  重跑"):TEXT("R  400 m"),Gold);
    DrawRect(Dark,.022f*W,.306f*H,.166f*W,.09f*H);
    LabelAt(.105f,.351f,.155f,.93f,TEXT("P  拍照"),Aqua);
    DrawRect(Dark,.737f*W,.306f*H,.229f*W,.093f*H);
    LabelAt(.851f,.352f,.208f,.95f,D.launchTest?TEXT("B   返回街道"):TEXT("J   封路計時賽"),Aqua);
    if(!D.launchTest&&!PC->bWaiting&&!D.over&&D.trafficLevel==3&&D.junction>=0&&D.junction<=250.f
       &&ND::WorldDetail::district(D.exitX,D.exitZ,D.regionX,D.regionZ)>=0){
        const bool East=FMath::Abs(FMath::Sin(D.track))>.7f;
        const int32 Aspect=ND::TrafficClock::aspect(D.signalHour(),East);
        DrawRect(Dark,.197f*W,.306f*H,.166f*W,.09f*H);
        LabelAt(.28f,.351f,.15f,.93f,FString::Printf(TEXT("%s  %d m"),AspectNames[Aspect],FMath::RoundToInt(D.junction)),
             Aspect==2?Aqua:Aspect==1?Gold:FLinearColor(1.f,.24f,.23f));
    }
    Pad(.75f,.104f,.13f,TEXT("M  地圖"));
    if(PC->bWaiting||D.over){
        Pad(.9f,.104f,.13f,TEXT("Enter  繼續"));
        Pad(.5f,.419f,.44f,D.over?(D.won?TEXT("任務完成"):TEXT("挑戰失敗")):TEXT("NEON DRIVE   /   夜弦飛馳"));
        Pad(.33f,.6f,.31f,D.launchTest?TEXT("繼續測試"):D.cruise?TEXT("Enter   自由駕駛"):TEXT("Enter   城市戰鬥"));
        Pad(.67f,.6f,.31f,D.cruise?TEXT("F   城市戰鬥"):TEXT("F   自由駕駛"));
        Pad(.33f,.825f,.31f,TEXT("G   選擇車輛"));
        Pad(.67f,.825f,.31f,TEXT("R   400 m 起步測試"));
    }else{
        Pad(.9f,.104f,.13f,TEXT("暫停"));
        if(!D.launchTest){
            Pad(.087f,.84f,.13f,TEXT("A  <"));Pad(.24f,.84f,.13f,TEXT(">  D"));
        }else{
            const ND::Duel& Race=PC->TimedRun;
            const int32 Id=Race.opponentId;
            Pad(.18f,.84f,.316f,Id<0?FString(TEXT("N  單人計時  /  選對手")):
                FString::Printf(TEXT("N   AI   %s"),Models[ModelIndex(Id)].Name));
            if(Id>=0){
                const bool Finished=Race.player.finish>0&&Race.rival.finish>0;
                const FLinearColor Red(1.f,.09f,.05f);
                const TCHAR* Status=Race.lights<0?TEXT("E   準備"):Race.lights>0?TEXT("紅燈等待"):
                    Race.player.finish>0?TEXT("已完賽"):TEXT("綠燈起跑");
                FString Result;
                if(Finished){
                    const float Mine=Race.player.finish+Race.reaction,Other=Race.rival.finish+Race.rivalReaction;
                    Status=FMath::Abs(Mine-Other)<.0005f?TEXT("平手"):Mine<Other?TEXT("勝出"):TEXT("落敗");
                    Result=FString::Printf(TEXT("含反應時間   玩家 %.3f s   /   AI %.3f s"),Mine,Other);
                }else if(Race.lights==0.f){
                    Result=FString::Printf(TEXT("玩家 %.0f m    /    AI %.0f m"),
                        FMath::Min(400.f,D.meters),FMath::Min(400.f,Race.opponent.meters));
                }else Result=TEXT("按 N 切換對手，第四輛之後回到單人計時");
                DrawRect(Dark,.35f*W,.776f*H,.193f*W,.128f*H);
                LabelAt(.447f,.84f,.17f,1.14f,Status,Finished?Gold:Race.lights>0?Red:Aqua);
                DrawRect(Dark,.022f*W,.674f*H,.521f*W,.085f*H);
                LabelAt(.282f,.716f,.50f,1.f,Result,Finished?Gold:White);
            }
        }
        Pad(.69f,.84f,.107f,TEXT("S  煞車"));Pad(.81f,.84f,.107f,TEXT("W  油門"));
        if(!D.cruise)Pad(.93f,.84f,.107f,TEXT("開火"));
    }
}
