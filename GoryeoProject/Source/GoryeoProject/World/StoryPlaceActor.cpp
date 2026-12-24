#include "World/StoryPlaceActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "Misc/Paths.h"
#include "Sound/StorySoundSubsystem.h"
#include "StaticMeshAttributes.h"
#include "World/PlaceMaterials.h"
#include "World/StoryPlaceData.h"

namespace StoryPlaceSettings
{
	constexpr int32 SnowflakeCount = 700;
	/** 눈이 내리는 범위 (cm). 플레이어를 따라다닌다. */
	const FVector SnowArea(1700.0, 1700.0, 800.0);
}

AStoryPlaceActor::AStoryPlaceActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);
}

bool AStoryPlaceActor::BuildPlace(const FString& SceneFileName)
{
	const double StartSeconds = FPlatformTime::Seconds();

	FStoryPlaceData Data;
	if (!Data.LoadFromFile(FPaths::ProjectDir() / TEXT("SceneData") / SceneFileName))
	{
		return false;
	}

	UMaterialInstanceDynamic* SnowMaterial = nullptr;
	for (const FPlaceSurface& Surface : Data.Surfaces)
	{
		UMaterialInstanceDynamic* Material = PlaceMaterials::Create(this, Surface);
		SurfaceMaterials.Add(Material);
		if (Surface.Name == TEXT("snow"))
		{
			SnowMaterial = Material;
		}
	}

	for (const FPlaceMark& Mark : Data.Marks)
	{
		const FTransform LocalTransform(FRotator(0.0f, Mark.Yaw, 0.0f), Mark.Location);
		Marks.Add(Mark.Name, LocalTransform * GetActorTransform());
	}

	RemoveTemplateSky();
	AddMeshes(Data);
	AddSolidBoxes(Data);
	AddLamps(Data);
	AddNightAir();
	AddFallingSnow(SnowMaterial);
	StartSounds(Data);

	UE_LOG(LogGoryeoProject, Log, TEXT("Built place %s: %d meshes, %d lights, %.1f seconds"),
		*SceneFileName, Data.Meshes.Num(), Data.Lights.Num(), FPlatformTime::Seconds() - StartSeconds);
	return true;
}

bool AStoryPlaceActor::FindMark(const FString& MarkName, FTransform& OutTransform) const
{
	if (const FTransform* FoundMark = Marks.Find(MarkName))
	{
		OutTransform = *FoundMark;
		return true;
	}
	return false;
}

UStaticMesh* AStoryPlaceActor::BuildMesh(const FPlaceMesh& Source, UMaterialInstanceDynamic* Material)
{
	const int32 VertexCount = Source.Positions.Num();
	const int32 TriangleCount = Source.Indices.Num() / 3;
	if (VertexCount == 0 || TriangleCount == 0 || Source.Normals.Num() != VertexCount
		|| Source.Tangents.Num() != VertexCount || Source.UVs.Num() != VertexCount)
	{
		return nullptr;
	}

	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();
	Description.ReserveNewVertices(VertexCount);
	Description.ReserveNewVertexInstances(VertexCount);
	Description.ReserveNewTriangles(TriangleCount);

	const FName SlotName(TEXT("Surface"));
	const FPolygonGroupID GroupId = Description.CreatePolygonGroup();
	Attributes.GetPolygonGroupMaterialSlotNames().Set(GroupId, SlotName);

	TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector3f> Tangents = Attributes.GetVertexInstanceTangents();
	TVertexInstanceAttributesRef<float> BinormalSigns = Attributes.GetVertexInstanceBinormalSigns();
	TVertexInstanceAttributesRef<FVector2f> UVs = Attributes.GetVertexInstanceUVs();

	TArray<FVertexInstanceID> InstanceIds;
	InstanceIds.Reserve(VertexCount);
	for (int32 Index = 0; Index < VertexCount; ++Index)
	{
		const FVertexID VertexId = Description.CreateVertex();
		Positions.Set(VertexId, Source.Positions[Index]);

		const FVertexInstanceID InstanceId = Description.CreateVertexInstance(VertexId);
		const FVector4f& Tangent = Source.Tangents[Index];
		Normals.Set(InstanceId, Source.Normals[Index]);
		Tangents.Set(InstanceId, FVector3f(Tangent.X, Tangent.Y, Tangent.Z));
		BinormalSigns.Set(InstanceId, Tangent.W);
		UVs.Set(InstanceId, 0, Source.UVs[Index]);
		InstanceIds.Add(InstanceId);
	}

	for (int32 Triangle = 0; Triangle < TriangleCount; ++Triangle)
	{
		TArray<FVertexInstanceID, TInlineAllocator<3>> Corners;
		for (int32 Corner = 0; Corner < 3; ++Corner)
		{
			const int32 VertexIndex = static_cast<int32>(Source.Indices[Triangle * 3 + Corner]);
			if (!InstanceIds.IsValidIndex(VertexIndex))
			{
				return nullptr;
			}
			Corners.Add(InstanceIds[VertexIndex]);
		}
		Description.CreateTriangle(GroupId, Corners);
	}

	UStaticMesh* Mesh = NewObject<UStaticMesh>(this, NAME_None, RF_Transient);
	FStaticMaterial Slot;
	Slot.MaterialInterface = Material;
	Slot.MaterialSlotName = SlotName;
	Mesh->GetStaticMaterials().Add(Slot);

	UStaticMesh::FBuildMeshDescriptionsParams Params;
	Params.bFastBuild = true;
	Params.bCommitMeshDescription = false;
	Params.bMarkPackageDirty = false;
	const TArray<const FMeshDescription*> Descriptions = { &Description };
	return Mesh->BuildFromMeshDescriptions(Descriptions, Params) ? Mesh : nullptr;
}

void AStoryPlaceActor::AddMeshes(const FStoryPlaceData& Data)
{
	for (const FPlaceMesh& Source : Data.Meshes)
	{
		UMaterialInstanceDynamic* Material = SurfaceMaterials.IsValidIndex(Source.SurfaceIndex) ? SurfaceMaterials[Source.SurfaceIndex].Get() : nullptr;
		UStaticMesh* Mesh = BuildMesh(Source, Material);
		if (!Mesh)
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("만들 수 없는 모양입니다: %s"), *Source.Name);
			continue;
		}

		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
		Component->SetMobility(Source.bFlicker ? EComponentMobility::Movable : EComponentMobility::Static);
		Component->SetupAttachment(RootComponent);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(Source.bCastShadow);
		Component->AddInstances(Source.Instances, false);
		Component->RegisterComponent();
		AddInstanceComponent(Component);

		if (Source.bFlicker)
		{
			FlameComponents.Add(Component);
			FlameBaseTransforms.Add(Source.Instances);
		}
	}
}

void AStoryPlaceActor::AddSolidBoxes(const FStoryPlaceData& Data)
{
	for (const FTransform& SolidBox : Data.SolidBoxes)
	{
		UBoxComponent* Component = NewObject<UBoxComponent>(this);
		Component->SetMobility(EComponentMobility::Static);
		Component->SetupAttachment(RootComponent);
		Component->SetRelativeLocationAndRotation(SolidBox.GetLocation(), SolidBox.GetRotation());
		Component->SetBoxExtent(SolidBox.GetScale3D() * 0.5, false);
		Component->SetCollisionProfileName(TEXT("BlockAll"));
		Component->RegisterComponent();
		AddInstanceComponent(Component);
	}
}

void AStoryPlaceActor::AddLamps(const FStoryPlaceData& Data)
{
	for (const FPlaceLight& Lamp : Data.Lights)
	{
		UPointLightComponent* Component = NewObject<UPointLightComponent>(this);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(RootComponent);
		Component->SetRelativeLocation(Lamp.Location);
		Component->IntensityUnits = ELightUnits::Candelas;
		Component->Intensity = Lamp.Candela;
		Component->LightColor = Lamp.Color.ToFColor(true);
		Component->AttenuationRadius = Lamp.Radius;
		Component->SourceRadius = Lamp.SourceRadius;
		Component->CastShadows = Lamp.bCastShadow;
		Component->VolumetricScatteringIntensity = 1.4f;
		Component->RegisterComponent();
		AddInstanceComponent(Component);

		if (Lamp.Flicker > 0.0f)
		{
			FlickeringLights.Add(Component);
			FlickerSettings.Emplace(Lamp.Candela, Lamp.Flicker);
		}
	}
}

void AStoryPlaceActor::AddNightAir()
{
	// 달빛 하나와, 눈에 되비친 하늘빛을 흉내 낸 그림자 없는 빛 둘
	struct FSkyLamp
	{
		FVector Direction;
		FLinearColor Color;
		float Lux;
		bool bCastShadow;
	};
	const FSkyLamp SkyLamps[] =
	{
		{ FVector(0.35, -0.62, -0.70), FLinearColor(0.60f, 0.74f, 1.0f), 0.16f, true },
		{ FVector(0.10, 0.15, -1.0), FLinearColor(0.42f, 0.60f, 1.0f), 0.022f, false },
		{ FVector(-0.45, 0.75, -0.35), FLinearColor(0.42f, 0.60f, 1.0f), 0.014f, false },
	};
	for (const FSkyLamp& SkyLamp : SkyLamps)
	{
		UDirectionalLightComponent* Component = NewObject<UDirectionalLightComponent>(this);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(RootComponent);
		Component->SetRelativeRotation(SkyLamp.Direction.Rotation());
		Component->Intensity = SkyLamp.Lux;
		Component->LightColor = SkyLamp.Color.ToFColor(true);
		Component->CastShadows = SkyLamp.bCastShadow;
		Component->bAtmosphereSunLight = false;
		Component->ForwardShadingPriority = SkyLamp.bCastShadow ? 1 : 0;
		Component->RegisterComponent();
		AddInstanceComponent(Component);
	}

	UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(this);
	Fog->SetMobility(EComponentMobility::Movable);
	Fog->SetupAttachment(RootComponent);
	Fog->RegisterComponent();
	AddInstanceComponent(Fog);
	Fog->SetFogDensity(0.045f);
	Fog->SetFogHeightFalloff(0.02f);
	Fog->SetFogInscatteringColor(FLinearColor(0.0085f, 0.0125f, 0.022f));
	Fog->SetVolumetricFog(true);
	Fog->SetVolumetricFogExtinctionScale(1.0f);
	Fog->SetVolumetricFogDistance(5000.0f);

	UPostProcessComponent* PostProcess = NewObject<UPostProcessComponent>(this);
	PostProcess->SetupAttachment(RootComponent);
	PostProcess->bUnbound = true;
	PostProcess->Priority = 100.0f;
	FPostProcessSettings& Settings = PostProcess->Settings;
	// 어둠에 눈이 익되, 밤이 낮처럼 밝아지지는 않게 한다.
	Settings.bOverride_AutoExposureMinBrightness = true;
	Settings.AutoExposureMinBrightness = -2.4f;
	Settings.bOverride_AutoExposureMaxBrightness = true;
	Settings.AutoExposureMaxBrightness = 0.6f;
	Settings.bOverride_AutoExposureBias = true;
	Settings.AutoExposureBias = -1.1f;
	Settings.bOverride_BloomIntensity = true;
	Settings.BloomIntensity = 0.7f;
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = 0.5f;
	Settings.bOverride_FilmGrainIntensity = true;
	Settings.FilmGrainIntensity = 0.12f;
	PostProcess->RegisterComponent();
	AddInstanceComponent(PostProcess);
}

void AStoryPlaceActor::AddFallingSnow(UMaterialInstanceDynamic* SnowMaterial)
{
	UStaticMesh* FlakeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!FlakeMesh || !SnowMaterial)
	{
		return;
	}

	FRandomStream Random(1010);
	SnowTransforms.Reserve(StoryPlaceSettings::SnowflakeCount);
	for (int32 Index = 0; Index < StoryPlaceSettings::SnowflakeCount; ++Index)
	{
		SnowSeeds.Emplace(Random.FRand(), Random.FRand(), Random.FRand(), Random.FRandRange(70.0f, 125.0f));
		const FRotator Rotation(Random.FRandRange(0.0f, 360.0f), Random.FRandRange(0.0f, 360.0f), 0.0f);
		SnowTransforms.Emplace(Rotation, FVector::ZeroVector, FVector(Random.FRandRange(0.006f, 0.014f)));
	}

	SnowComponent = NewObject<UInstancedStaticMeshComponent>(this);
	SnowComponent->SetMobility(EComponentMobility::Movable);
	SnowComponent->SetupAttachment(RootComponent);
	SnowComponent->SetStaticMesh(FlakeMesh);
	SnowComponent->SetMaterial(0, SnowMaterial);
	SnowComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SnowComponent->SetCastShadow(false);
	SnowComponent->AddInstances(SnowTransforms, false);
	SnowComponent->RegisterComponent();
	AddInstanceComponent(SnowComponent);
}

void AStoryPlaceActor::StartSounds(const FStoryPlaceData& Data)
{
	UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>();
	if (!Sounds)
	{
		return;
	}

	// 크게 흔들리는 불빛은 횃불과 화톳불이다. 종이 등은 소리가 나지 않는다.
	constexpr float OpenFlameFlicker = 0.25f;
	TArray<FVector> FireLocations;
	for (const FPlaceLight& Lamp : Data.Lights)
	{
		if (Lamp.Flicker >= OpenFlameFlicker)
		{
			FireLocations.Add(GetActorTransform().TransformPosition(Lamp.Location));
		}
	}
	Sounds->StartPlace(TEXT("Places/GaegyeongNight_Music.wav"), FireLocations);
}

void AStoryPlaceActor::RemoveTemplateSky()
{
	TArray<AActor*> SkyActors;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		if (Actor == this)
		{
			continue;
		}
		if (Actor->IsA<APostProcessVolume>()
			|| Actor->FindComponentByClass<UDirectionalLightComponent>()
			|| Actor->FindComponentByClass<USkyLightComponent>()
			|| Actor->FindComponentByClass<USkyAtmosphereComponent>()
			|| Actor->FindComponentByClass<UVolumetricCloudComponent>()
			|| Actor->FindComponentByClass<UExponentialHeightFogComponent>())
		{
			SkyActors.Add(Actor);
		}
	}
	for (AActor* SkyActor : SkyActors)
	{
		SkyActor->Destroy();
	}
}

void AStoryPlaceActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 맵이 조각조각 불려 오면서 해가 늦게 나타날 수 있어 처음 몇 초 동안 살핀다.
	if (SkyRemovalTimeLeft > 0.0f)
	{
		SkyRemovalTimeLeft -= DeltaTime;
		RemoveTemplateSky();
	}

	const float Time = GetWorld()->GetTimeSeconds();
	UpdateFlames(Time);
	UpdateFallingSnow(Time);
}

void AStoryPlaceActor::UpdateFlames(float Time)
{
	for (int32 Index = 0; Index < FlickeringLights.Num(); ++Index)
	{
		const float Phase = Index * 17.3f;
		const float Noise = 0.65f * FMath::PerlinNoise1D(Time * 5.1f + Phase) + 0.35f * FMath::PerlinNoise1D(Time * 13.7f + Phase);
		FlickeringLights[Index]->SetIntensity(FlickerSettings[Index].X * (1.0f + FlickerSettings[Index].Y * Noise));
	}

	for (int32 ComponentIndex = 0; ComponentIndex < FlameComponents.Num(); ++ComponentIndex)
	{
		TArray<FTransform> Flames = FlameBaseTransforms[ComponentIndex];
		for (int32 Index = 0; Index < Flames.Num(); ++Index)
		{
			const float Phase = (ComponentIndex * 31 + Index) * 7.9f;
			const float Height = 1.0f + 0.32f * FMath::PerlinNoise1D(Time * 6.3f + Phase);
			const float Width = 1.0f + 0.18f * FMath::PerlinNoise1D(Time * 8.1f + Phase + 50.0f);
			Flames[Index].SetScale3D(Flames[Index].GetScale3D() * FVector(Width, Width, Height));
			Flames[Index].SetRotation(FQuat(FVector::UpVector, Time * 0.9f + Phase) * Flames[Index].GetRotation());
		}
		FlameComponents[ComponentIndex]->BatchUpdateInstancesTransforms(0, Flames, false, true, false);
	}
}

void AStoryPlaceActor::UpdateFallingSnow(float Time)
{
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (!SnowComponent || !Controller || !Controller->PlayerCameraManager)
	{
		return;
	}

	const FVector Area = StoryPlaceSettings::SnowArea;
	const FVector Corner = GetActorTransform().InverseTransformPosition(Controller->PlayerCameraManager->GetCameraLocation()) - Area * 0.5;
	auto WrapInto = [](double Value, double Start, double Size)
	{
		return Start + (Value - Start) - FMath::FloorToDouble((Value - Start) / Size) * Size;
	};

	for (int32 Index = 0; Index < SnowTransforms.Num(); ++Index)
	{
		const FVector4f& Seed = SnowSeeds[Index];
		const double Sway = FMath::Sin(Time * 0.9f + Seed.X * 40.0f) * 22.0;
		const FVector Drift(Seed.X * Area.X + Time * 34.0 + Sway, Seed.Y * Area.Y - Time * 21.0 + Sway * 0.6, Seed.Z * Area.Z - Time * Seed.W);
		SnowTransforms[Index].SetLocation(FVector(
			WrapInto(Drift.X, Corner.X, Area.X),
			WrapInto(Drift.Y, Corner.Y, Area.Y),
			WrapInto(Drift.Z, Corner.Z, Area.Z)));
	}
	SnowComponent->BatchUpdateInstancesTransforms(0, SnowTransforms, false, true, false);
}
