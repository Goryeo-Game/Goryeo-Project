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
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Containers/ArrayView.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "Sound/StorySoundSubsystem.h"
#include "World/PlaceMaterials.h"
#include "World/PlaceMeshes.h"
#include "World/StoryPersonActor.h"
#include "World/StoryPlaceData.h"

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

	for (const FPlaceSurface& Surface : Data.Surfaces)
	{
		SurfaceMaterials.Add(PlaceMaterials::Create(this, Surface));
	}

	for (const FPlaceMark& Mark : Data.Marks)
	{
		const FTransform LocalTransform(FRotator(0.0f, Mark.Yaw, 0.0f), Mark.Location);
		Marks.Add(Mark.Name, LocalTransform * GetActorTransform());
	}

	for (const FPlaceSmokeZone& Zone : Data.SmokeZones)
	{
		SmokeZones.Emplace(GetActorTransform().TransformPosition(Zone.Location), Zone.Radius);
	}

	RemoveTemplateSky();
	AddMeshes(Data);
	AddPeople(Data);
	AddSolidBoxes(Data);
	AddLamps(Data);
	AddSprites(Data);
	AddAir(Data);
	StartSounds(Data);

	UE_LOG(LogGoryeoProject, Log, TEXT("Built place %s: %d meshes, %d lights, %d sprites, %.1f seconds"),
		*SceneFileName, Data.Meshes.Num(), Data.Lights.Num(), Data.Sprites.Num(), FPlatformTime::Seconds() - StartSeconds);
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

void AStoryPlaceActor::AddToGroup(const TArray<int32>& GroupNumbers, int32 Index, USceneComponent* Component)
{
	if (GroupNumbers.IsValidIndex(Index) && GroupNumbers[Index] != 0)
	{
		Groups.FindOrAdd(GroupNumbers[Index]).Add(Component);
	}
}

void AStoryPlaceActor::SetGroupActive(int32 Group, bool bNewActive)
{
	const TArray<TWeakObjectPtr<USceneComponent>>* Members = Groups.Find(Group);
	if (!Members)
	{
		return;
	}
	for (const TWeakObjectPtr<USceneComponent>& Member : *Members)
	{
		if (UBoxComponent* SolidBox = Cast<UBoxComponent>(Member.Get()))
		{
			SolidBox->SetCollisionEnabled(bNewActive ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
		else if (USceneComponent* Component = Member.Get())
		{
			Component->SetVisibility(bNewActive);
		}
	}
}

UStaticMeshComponent* AStoryPlaceActor::FindProp(const FString& PropName) const
{
	const TWeakObjectPtr<UStaticMeshComponent>* FoundProp = Props.Find(PropName);
	return FoundProp ? FoundProp->Get() : nullptr;
}

AStoryPersonActor* AStoryPlaceActor::FindPerson(const FString& PersonId) const
{
	for (AStoryPersonActor* Person : People)
	{
		if (IsValid(Person) && Person->GetPersonId() == PersonId)
		{
			return Person;
		}
	}
	return nullptr;
}

float AStoryPlaceActor::GetSmokeDensity(const FVector& WorldLocation) const
{
	float Density = 0.0f;
	for (const FVector4& Zone : SmokeZones)
	{
		const double Distance = FVector::Dist2D(WorldLocation, FVector(Zone));
		// 가운데에서 가장자리 쪽 40%까지는 고르게 짙고, 그 밖에서 옅어진다.
		Density = FMath::Max(Density, static_cast<float>(FMath::Clamp((Zone.W - Distance) / (Zone.W * 0.4), 0.0, 1.0)));
	}
	return Density;
}

void AStoryPlaceActor::AddMeshes(const FStoryPlaceData& Data)
{
	// 짙은 안개와 눈보라에 다 가려지는 먼 나무와 풀은 그리지 않는다. (cm)
	const int32 HiddenByFog = Data.Ambience == EPlaceAmbience::FoggyDawn ? 8500 : Data.Ambience == EPlaceAmbience::SnowstormDusk ? 5200 : 0;

	for (const FPlaceMesh& Source : Data.Meshes)
	{
		UMaterialInstanceDynamic* Material = SurfaceMaterials.IsValidIndex(Source.SurfaceIndex) ? SurfaceMaterials[Source.SurfaceIndex].Get() : nullptr;
		UStaticMesh* Mesh = PlaceMeshes::Build(this, Source, Material);
		if (!Mesh)
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("만들 수 없는 모양입니다: %s"), *Source.Name);
			continue;
		}

		// 이름이 prop_으로 시작하는 것은 게임에서 옮길 수 있게 하나씩 따로 만든다.
		FString PropName = Source.Name;
		if (PropName.RemoveFromStart(TEXT("prop_")) && Source.Instances.Num() == 1)
		{
			UStaticMeshComponent* PropComponent = NewObject<UStaticMeshComponent>(this);
			PropComponent->SetMobility(EComponentMobility::Movable);
			PropComponent->SetupAttachment(RootComponent);
			PropComponent->SetStaticMesh(Mesh);
			PropComponent->SetRelativeTransform(Source.Instances[0]);
			PropComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PropComponent->SetCastShadow(Source.bCastShadow);
			PropComponent->RegisterComponent();
			AddInstanceComponent(PropComponent);
			Props.Add(PropName, PropComponent);
			continue;
		}

		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
		Component->SetMobility(Source.bFlicker ? EComponentMobility::Movable : EComponentMobility::Static);
		Component->SetupAttachment(RootComponent);
		Component->SetStaticMesh(Mesh);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(Source.bCastShadow);
		Component->AddInstances(Source.Instances, false);
		if (HiddenByFog > 0 && Source.Instances.Num() > 1)
		{
			Component->SetCullDistances(HiddenByFog * 4 / 5, HiddenByFog);
		}
		Component->RegisterComponent();
		AddInstanceComponent(Component);

		if (Source.bFlicker)
		{
			FlameComponents.Add(Component);
			FlameBaseTransforms.Add(Source.Instances);
		}
	}
}

void AStoryPlaceActor::AddPeople(const FStoryPlaceData& Data)
{
	// 자리의 이름과 같은 이름의 사람 파일이 있으면 그 자리에 세운다.
	for (const FPlaceMark& Mark : Data.Marks)
	{
		if (!AStoryPersonActor::HasPerson(Mark.Name))
		{
			continue;
		}

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = this;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FTransform PersonTransform = Marks.FindChecked(Mark.Name);
		AStoryPersonActor* Person = GetWorld()->SpawnActor<AStoryPersonActor>(PersonTransform.GetLocation(), PersonTransform.Rotator(), SpawnParameters);
		if (Person && Person->BuildPerson(Mark.Name))
		{
			People.Add(Person);
		}
		else if (Person)
		{
			Person->Destroy();
		}
	}
}

void AStoryPlaceActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (AStoryPersonActor* Person : People)
	{
		if (IsValid(Person))
		{
			Person->Destroy();
		}
	}
	People.Reset();
	Super::EndPlay(EndPlayReason);
}

void AStoryPlaceActor::AddSolidBoxes(const FStoryPlaceData& Data)
{
	for (int32 Index = 0; Index < Data.SolidBoxes.Num(); ++Index)
	{
		const FTransform& SolidBox = Data.SolidBoxes[Index];
		UBoxComponent* Component = NewObject<UBoxComponent>(this);
		Component->SetMobility(EComponentMobility::Static);
		Component->SetupAttachment(RootComponent);
		Component->SetRelativeLocationAndRotation(SolidBox.GetLocation(), SolidBox.GetRotation());
		Component->SetBoxExtent(SolidBox.GetScale3D() * 0.5, false);
		Component->SetCollisionProfileName(TEXT("BlockAll"));
		Component->RegisterComponent();
		AddInstanceComponent(Component);
		AddToGroup(Data.SolidGroups, Index, Component);
	}
}

void AStoryPlaceActor::AddLamps(const FStoryPlaceData& Data)
{
	for (int32 Index = 0; Index < Data.Lights.Num(); ++Index)
	{
		const FPlaceLight& Lamp = Data.Lights[Index];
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
		// 불타는 골목의 빛은 훨씬 밝고 연기가 짙어, 그대로 두면 앞이 하얗게 뜬다.
		Component->VolumetricScatteringIntensity = Data.Ambience == EPlaceAmbience::Burning ? 0.3f : 1.4f;
		Component->RegisterComponent();
		AddInstanceComponent(Component);

		AddToGroup(Data.LightGroups, Index, Component);

		if (Lamp.Flicker > 0.0f)
		{
			FlickeringLights.Add(Component);
			FlickerSettings.Emplace(Lamp.Candela, Lamp.Flicker);
		}
	}
}

void AStoryPlaceActor::AddSprites(const FStoryPlaceData& Data)
{
	if (Data.Sprites.IsEmpty())
	{
		return;
	}

	// 앞(+X)을 바라보는 네모판. 아래쪽 가운데가 원점이고 가로세로가 1cm다.
	FPlaceMesh Board;
	Board.Positions = { FVector3f(0.0f, -0.5f, 0.0f), FVector3f(0.0f, 0.5f, 0.0f), FVector3f(0.0f, 0.5f, 1.0f), FVector3f(0.0f, -0.5f, 1.0f) };
	Board.Normals.Init(FVector3f(1.0f, 0.0f, 0.0f), 4);
	Board.Tangents.Init(FVector4f(0.0f, 1.0f, 0.0f, 1.0f), 4);
	Board.UVs = { FVector2f(0.0f, 1.0f), FVector2f(1.0f, 1.0f), FVector2f(1.0f, 0.0f), FVector2f(0.0f, 0.0f) };
	Board.Indices = { 0, 1, 2, 0, 2, 3 };
	UStaticMesh* BoardMesh = PlaceMeshes::Build(this, Board, nullptr);
	if (!BoardMesh)
	{
		return;
	}

	for (int32 Index = 0; Index < Data.Sprites.Num(); ++Index)
	{
		const FPlaceSprite& Sprite = Data.Sprites[Index];
		UMaterialInstanceDynamic* Material = PlaceMaterials::CreateSprite(this, Sprite);
		if (!Material)
		{
			return;
		}

		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(RootComponent);
		Component->SetStaticMesh(BoardMesh);
		Component->SetMaterial(0, Material);
		Component->SetRelativeLocation(Sprite.Location);
		Component->SetRelativeScale3D(FVector(1.0, Sprite.Width, Sprite.Height));
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		Component->RegisterComponent();
		AddInstanceComponent(Component);
		SpriteComponents.Add(Component);
		AddToGroup(Data.SpriteGroups, Index, Component);
	}
}

namespace StoryAir
{
	/** 한 장소의 하늘빛과 안개, 화면의 밝기 */
	struct FLook
	{
		/** 해나 달이 아니라 흐린 하늘 전체가 밝은 낮인지 */
		bool bDaylight = false;
		float SkyBrightness = 1.0f;
		float FogDensity = 0.045f;
		float FogFalloff = 0.02f;
		FLinearColor FogColor = FLinearColor(0.0085f, 0.0125f, 0.022f);
		/** 눈이 어둠과 빛에 익는 범위. 밤이 낮처럼 밝아지지 않게 한다. */
		float DarkestExposure = -2.4f;
		float BrightestExposure = 0.6f;
		float ExposureBias = -1.1f;
		float Bloom = 0.7f;
		float Vignette = 0.5f;
	};

	FLook FindLook(EPlaceAmbience Ambience)
	{
		FLook Look;
		switch (Ambience)
		{
		case EPlaceAmbience::Burning:
			// 낮게 깔린 연기가 불빛을 받아 지평선이 붉고, 머리 위는 검다.
			Look.SkyBrightness = 0.35f;
			Look.FogDensity = 0.13f;
			Look.FogFalloff = 0.9f;
			Look.FogColor = FLinearColor(0.040f, 0.0150f, 0.0075f);
			Look.DarkestExposure = -1.6f;
			Look.ExposureBias = -0.2f;
			break;
		case EPlaceAmbience::AshenMorning:
			// 흐린 낮의 하늘은 이 안개의 빛깔이 전부다.
			Look.bDaylight = true;
			Look.FogDensity = 0.075f;
			Look.FogColor = FLinearColor(0.86f, 0.92f, 1.0f);
			Look.DarkestExposure = 0.4f;
			Look.BrightestExposure = 2.6f;
			Look.ExposureBias = 0.4f;
			Look.Bloom = 0.35f;
			Look.Vignette = 0.35f;
			break;
		case EPlaceAmbience::FoggyDawn:
			// 스무 걸음 앞이 겨우 비치는 안개
			Look.bDaylight = true;
			Look.SkyBrightness = 0.38f;
			Look.FogDensity = 0.95f;
			Look.FogColor = FLinearColor(0.30f, 0.35f, 0.42f);
			Look.DarkestExposure = -1.0f;
			Look.BrightestExposure = 1.2f;
			Look.ExposureBias = 0.2f;
			Look.Bloom = 0.35f;
			Look.Vignette = 0.45f;
			break;
		case EPlaceAmbience::SnowstormDusk:
			Look.bDaylight = true;
			Look.SkyBrightness = 0.085f;
			Look.FogDensity = 1.25f;
			Look.FogColor = FLinearColor(0.052f, 0.066f, 0.092f);
			Look.DarkestExposure = -2.6f;
			Look.BrightestExposure = -0.4f;
			Look.ExposureBias = -0.4f;
			Look.Bloom = 0.6f;
			Look.Vignette = 0.6f;
			break;
		default:
			break;
		}
		return Look;
	}
}

void AStoryPlaceActor::AddAir(const FStoryPlaceData& Data)
{
	const bool bBurning = Data.Ambience == EPlaceAmbience::Burning;
	const StoryAir::FLook Look = StoryAir::FindLook(Data.Ambience);

	// 달빛 하나와, 눈에 되비친 하늘빛을 흉내 낸 그림자 없는 빛 둘
	struct FSkyLamp
	{
		FVector Direction;
		FLinearColor Color;
		float Lux;
		bool bCastShadow;
	};
	const FSkyLamp NightLamps[] =
	{
		{ FVector(0.35, -0.62, -0.70), FLinearColor(0.60f, 0.74f, 1.0f), 0.16f, true },
		{ FVector(0.10, 0.15, -1.0), FLinearColor(0.42f, 0.60f, 1.0f), 0.022f, false },
		{ FVector(-0.45, 0.75, -0.35), FLinearColor(0.42f, 0.60f, 1.0f), 0.014f, false },
	};
	// 흐린 아침. 구름 뒤의 해는 그림자가 흐릿하고, 하늘 전체가 고르게 밝다.
	const FSkyLamp MorningLamps[] =
	{
		{ FVector(0.35, -0.62, -0.70), FLinearColor(0.93f, 0.96f, 1.0f), 2.6f, true },
		{ FVector(0.10, 0.15, -1.0), FLinearColor(0.80f, 0.88f, 1.0f), 1.7f, false },
		{ FVector(-0.45, 0.75, -0.35), FLinearColor(0.80f, 0.88f, 1.0f), 0.9f, false },
		{ FVector(0.55, 0.35, -0.25), FLinearColor(0.80f, 0.88f, 1.0f), 0.5f, false },
	};
	const TConstArrayView<FSkyLamp> SkyLamps = Look.bDaylight ? TConstArrayView<FSkyLamp>(MorningLamps) : TConstArrayView<FSkyLamp>(NightLamps);
	for (const FSkyLamp& SkyLamp : SkyLamps)
	{
		UDirectionalLightComponent* Component = NewObject<UDirectionalLightComponent>(this);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(RootComponent);
		Component->SetRelativeRotation(SkyLamp.Direction.Rotation());
		Component->Intensity = SkyLamp.Lux * Look.SkyBrightness;
		Component->LightColor = SkyLamp.Color.ToFColor(true);
		Component->CastShadows = SkyLamp.bCastShadow;
		Component->LightSourceAngle = Look.bDaylight ? 24.0f : 0.5357f;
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
	Fog->SetFogDensity(Look.FogDensity);
	Fog->SetFogHeightFalloff(Look.FogFalloff);
	Fog->SetFogInscatteringColor(Look.FogColor);
	// 낮에는 빛줄기가 필요 없으므로 고른 안개만 쓴다. 눈보라 속에서는 횃불이 번져 보여야 한다.
	Fog->SetVolumetricFog(!Look.bDaylight || Data.Ambience == EPlaceAmbience::SnowstormDusk);
	Fog->SetVolumetricFogExtinctionScale(1.0f);
	Fog->SetVolumetricFogDistance(5000.0f);

	UPostProcessComponent* PostProcess = NewObject<UPostProcessComponent>(this);
	PostProcess->SetupAttachment(RootComponent);
	PostProcess->bUnbound = true;
	PostProcess->Priority = 100.0f;
	FPostProcessSettings& Settings = PostProcess->Settings;
	Settings.bOverride_AutoExposureMinBrightness = true;
	Settings.AutoExposureMinBrightness = Look.DarkestExposure;
	Settings.bOverride_AutoExposureMaxBrightness = true;
	Settings.AutoExposureMaxBrightness = Look.BrightestExposure;
	Settings.bOverride_AutoExposureBias = true;
	Settings.AutoExposureBias = Look.ExposureBias;
	Settings.bOverride_BloomIntensity = true;
	Settings.BloomIntensity = Look.Bloom;
	Settings.bOverride_VignetteIntensity = true;
	Settings.VignetteIntensity = Look.Vignette;
	Settings.bOverride_FilmGrainIntensity = true;
	Settings.FilmGrainIntensity = 0.12f;
	PostProcess->RegisterComponent();
	AddInstanceComponent(PostProcess);

	if (!bBurning)
	{
		FDrift Snow;
		UMaterialInstanceDynamic* SnowMaterial = FindSurfaceMaterial(Data, TEXT("snow"));
		if (Data.Ambience == EPlaceAmbience::SnowstormDusk)
		{
			// 거의 옆으로 날아가는 눈. 가까운 것과 먼 것을 따로 날려 깊이를 준다.
			Snow.Area = FVector(1500.0, 1500.0, 620.0);
			Snow.Wind = FVector2D(-430.0, 250.0);
			Snow.SwayDistance = 60.0;
			AddDrift(MoveTemp(Snow), 1500, FVector2f(90.0f, 190.0f), FVector2f(0.007f, 0.018f), SnowMaterial);
			FDrift NearSnow;
			NearSnow.Area = FVector(520.0, 520.0, 360.0);
			NearSnow.Wind = FVector2D(-560.0, 330.0);
			NearSnow.SwayDistance = 40.0;
			AddDrift(MoveTemp(NearSnow), 260, FVector2f(110.0f, 230.0f), FVector2f(0.004f, 0.009f), SnowMaterial);
			return;
		}
		// 낮에는 눈이 성기게, 느리게 내린다.
		AddDrift(MoveTemp(Snow), Look.bDaylight ? 380 : 700, Look.bDaylight ? FVector2f(42.0f, 80.0f) : FVector2f(70.0f, 125.0f), FVector2f(0.006f, 0.014f), SnowMaterial);
		return;
	}

	// 불티는 뜨거운 바람을 타고 오르고, 재는 천천히 내려앉는다.
	FDrift Embers;
	Embers.Area = FVector(2400.0, 2000.0, 1000.0);
	Embers.Wind = FVector2D(62.0, -26.0);
	Embers.SwayDistance = 38.0;
	AddDrift(MoveTemp(Embers), 260, FVector2f(-190.0f, -70.0f), FVector2f(0.004f, 0.010f), FindSurfaceMaterial(Data, TEXT("blaze")));

	FDrift Ash;
	Ash.Wind = FVector2D(40.0, -18.0);
	Ash.SwayDistance = 30.0;
	AddDrift(MoveTemp(Ash), 320, FVector2f(22.0f, 55.0f), FVector2f(0.005f, 0.013f), FindSurfaceMaterial(Data, TEXT("snow")));
}

UMaterialInstanceDynamic* AStoryPlaceActor::FindSurfaceMaterial(const FStoryPlaceData& Data, const TCHAR* SurfaceName) const
{
	const int32 SurfaceIndex = Data.Surfaces.IndexOfByPredicate([SurfaceName](const FPlaceSurface& Surface) { return Surface.Name == SurfaceName; });
	return SurfaceMaterials.IsValidIndex(SurfaceIndex) ? SurfaceMaterials[SurfaceIndex].Get() : nullptr;
}

void AStoryPlaceActor::AddDrift(FDrift&& Drift, int32 PieceCount, const FVector2f& FallSpeed, const FVector2f& PieceScale, UMaterialInstanceDynamic* Material)
{
	UStaticMesh* FlakeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!FlakeMesh || !Material)
	{
		return;
	}

	FRandomStream Random(1010 + Drifts.Num());
	Drift.Transforms.Reserve(PieceCount);
	for (int32 Index = 0; Index < PieceCount; ++Index)
	{
		Drift.Seeds.Emplace(Random.FRand(), Random.FRand(), Random.FRand(), Random.FRandRange(FallSpeed.X, FallSpeed.Y));
		const FRotator Rotation(Random.FRandRange(0.0f, 360.0f), Random.FRandRange(0.0f, 360.0f), 0.0f);
		Drift.Transforms.Emplace(Rotation, FVector::ZeroVector, FVector(Random.FRandRange(PieceScale.X, PieceScale.Y)));
	}

	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetupAttachment(RootComponent);
	Component->SetStaticMesh(FlakeMesh);
	Component->SetMaterial(0, Material);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCastShadow(false);
	Component->AddInstances(Drift.Transforms, false);
	Component->RegisterComponent();
	AddInstanceComponent(Component);
	DriftComponents.Add(Component);
	Drifts.Add(MoveTemp(Drift));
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
	/** 이보다 밝은 불은 집이 타는 큰불이다. */
	constexpr float HouseFireCandela = 100.0f;
	FPlaceSounds PlaceSounds;
	for (const FPlaceLight& Lamp : Data.Lights)
	{
		if (Lamp.Flicker >= OpenFlameFlicker)
		{
			TArray<FVector>& Locations = Lamp.Candela >= HouseFireCandela ? PlaceSounds.HouseFireLocations : PlaceSounds.TorchLocations;
			Locations.Add(GetActorTransform().TransformPosition(Lamp.Location));
		}
	}
	// 불타는 골목과 낮의 장소에는 음악 없이 바람 소리만 둔다.
	switch (Data.Ambience)
	{
	case EPlaceAmbience::Burning:
		PlaceSounds.WindFile = TEXT("Places/Burning_Wind.wav");
		break;
	case EPlaceAmbience::FoggyDawn:
		PlaceSounds.WindFile = TEXT("Places/Fog_Dawn.wav");
		break;
	case EPlaceAmbience::SnowstormDusk:
		PlaceSounds.WindFile = TEXT("Places/Snowstorm.wav");
		break;
	case EPlaceAmbience::AshenMorning:
		PlaceSounds.WindFile = TEXT("Places/Night_Wind.wav");
		break;
	default:
		PlaceSounds.WindFile = TEXT("Places/Night_Wind.wav");
		PlaceSounds.MusicFile = TEXT("Places/GaegyeongNight_Music.wav");
		break;
	}
	Sounds->StartPlace(PlaceSounds);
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
	UpdateDrifts(Time);
	UpdateSprites();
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

void AStoryPlaceActor::UpdateDrifts(float Time)
{
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (!Controller || !Controller->PlayerCameraManager)
	{
		return;
	}

	const FVector ViewLocation = GetActorTransform().InverseTransformPosition(Controller->PlayerCameraManager->GetCameraLocation());
	auto WrapInto = [](double Value, double Start, double Size)
	{
		return Start + (Value - Start) - FMath::FloorToDouble((Value - Start) / Size) * Size;
	};

	for (int32 DriftIndex = 0; DriftIndex < Drifts.Num(); ++DriftIndex)
	{
		FDrift& Drift = Drifts[DriftIndex];
		const FVector Corner = ViewLocation - Drift.Area * 0.5;
		for (int32 Index = 0; Index < Drift.Transforms.Num(); ++Index)
		{
			const FVector4f& Seed = Drift.Seeds[Index];
			const double Sway = FMath::Sin(Time * 0.9f + Seed.X * 40.0f) * Drift.SwayDistance;
			const FVector Place(
				Seed.X * Drift.Area.X + Time * Drift.Wind.X + Sway,
				Seed.Y * Drift.Area.Y + Time * Drift.Wind.Y + Sway * 0.6,
				Seed.Z * Drift.Area.Z - Time * Seed.W);
			Drift.Transforms[Index].SetLocation(FVector(
				WrapInto(Place.X, Corner.X, Drift.Area.X),
				WrapInto(Place.Y, Corner.Y, Drift.Area.Y),
				WrapInto(Place.Z, Corner.Z, Drift.Area.Z)));
		}
		DriftComponents[DriftIndex]->BatchUpdateInstancesTransforms(0, Drift.Transforms, false, true, false);
	}
}

void AStoryPlaceActor::UpdateSprites()
{
	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (!Controller || !Controller->PlayerCameraManager)
	{
		return;
	}

	// 불길과 연기는 선 채로 카메라 쪽을 돌아본다.
	const FVector ViewLocation = Controller->PlayerCameraManager->GetCameraLocation();
	for (UStaticMeshComponent* Sprite : SpriteComponents)
	{
		const FVector ToView = ViewLocation - Sprite->GetComponentLocation();
		Sprite->SetWorldRotation(FRotator(0.0, FMath::RadiansToDegrees(FMath::Atan2(ToView.Y, ToView.X)), 0.0));
	}
}
