#include "World/StoryPersonActor.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "Sound/StorySoundSubsystem.h"
#include "World/PlaceMaterials.h"
#include "World/PlaceMeshes.h"
#include "World/StoryPlaceData.h"

namespace StoryPersonSettings
{
	/** 이보다 가까이 오면 플레이어를 바라본다. (cm) */
	constexpr float NoticeDistance = 520.0f;
	constexpr float MaxHeadYawDegrees = 34.0f;
	constexpr float MaxEyeYawDegrees = 17.0f;
	constexpr float MaxEyePitchDegrees = 9.0f;
	constexpr float BlinkSeconds = 0.19f;
	/** 입을 다 벌린 얼굴은 외치는 얼굴이라 말할 때에는 조금만 쓴다. */
	constexpr float MaxMouth = 0.30f;

	FString GetFilePath(const FString& PersonId)
	{
		const FString Folder = FPaths::ProjectDir() / TEXT("SceneData/People");
		FString FileName = PersonId;
		// 불이 꺼진 뒤에 다시 만난 사람(이름 뒤에 After)은 따로 만든 모습이 없으면 처음 모습을 쓴다.
		if (!FPaths::FileExists(Folder / FileName + TEXT(".scene")))
		{
			FileName.RemoveFromEnd(TEXT("After"));
		}
		return Folder / FileName + TEXT(".scene");
	}
}

AStoryPersonActor::AStoryPersonActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

bool AStoryPersonActor::HasPerson(const FString& PersonId)
{
	return FPaths::FileExists(StoryPersonSettings::GetFilePath(PersonId));
}

bool AStoryPersonActor::BuildPerson(const FString& NewPersonId, const AStoryPersonActor* Twin)
{
	PersonId = NewPersonId;
	SpeakerId = PersonId;
	SpeakerId.RemoveFromEnd(TEXT("Sit"));
	SpeakerId.RemoveFromStart(TEXT("March_"));

	FStoryPlaceData Data;
	if (!Data.LoadFromFile(StoryPersonSettings::GetFilePath(PersonId)))
	{
		return false;
	}
	if (const FPlaceMark* Neck = Data.Marks.FindByPredicate([](const FPlaceMark& Mark) { return Mark.Name == TEXT("Neck"); }))
	{
		NeckLocation = Neck->Location;
	}
	if (const FPlaceMark* Lamp = Data.Marks.FindByPredicate([](const FPlaceMark& Mark) { return Mark.Name == TEXT("Lamp"); }))
	{
		LampLocation = Lamp->Location;
	}

	for (const FPlaceSurface& Surface : Data.Surfaces)
	{
		Materials.Add(PlaceMaterials::CreateForPerson(this, Surface, GetActorTransform(), static_cast<float>(NeckLocation.Z)));
	}

	for (int32 MeshIndex = 0; MeshIndex < Data.Meshes.Num(); ++MeshIndex)
	{
		const FPlaceMesh& Source = Data.Meshes[MeshIndex];
		UMaterialInstanceDynamic* Material = Materials.IsValidIndex(Source.SurfaceIndex) ? Materials[Source.SurfaceIndex].Get() : nullptr;
		UStaticMesh* Mesh = Twin && Twin->Meshes.IsValidIndex(MeshIndex) ? Twin->Meshes[MeshIndex].Get() : PlaceMeshes::Build(this, Source, Material);
		Meshes.Add(Mesh);
		if (!Mesh)
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("만들 수 없는 모양입니다: %s"), *Source.Name);
			continue;
		}

		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(this);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(RootComponent);
		Component->SetStaticMesh(Mesh);
		Component->SetMaterial(0, Material);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(Source.bCastShadow);
		Component->SetWorldPositionOffsetDisableDistance(static_cast<int32>(MotionDistance));
		// 고개를 돌려도 화면 가장자리에서 사라지지 않게 한다.
		Component->SetBoundsScale(1.15f);
		Component->RegisterComponent();
		AddInstanceComponent(Component);
		FString PartName = Source.Name;
		PartName.RemoveFromStart(TEXT("person_"));
		Parts.Add(PartName, Component);
	}

	Phase = static_cast<float>(GetTypeHash(PersonId) % 1000) * 0.1f;
	NextBlinkSeconds = 1.0f + FMath::Fmod(Phase, 3.0f);
	return true;
}

FVector AStoryPersonActor::GetMouthLocation() const
{
	return GetActorTransform().TransformPosition(NeckLocation + FVector(10.0, 0.0, 8.0));
}

bool AStoryPersonActor::WalkToward(const FVector& Target, float Speed, float DeltaTime)
{
	const FVector ToTarget = (Target - GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	const double Distance = ToTarget.Size();
	constexpr double ArriveDistance = 12.0;
	if (Distance < ArriveDistance)
	{
		return true;
	}

	const FRotator WantedRotation(0.0, ToTarget.Rotation().Yaw, 0.0);
	const FRotator NewRotation = FMath::RInterpTo(GetActorRotation(), WantedRotation, DeltaTime, 6.0f);
	const FVector NewLocation = GetActorLocation() + ToTarget / Distance * FMath::Min(static_cast<double>(Speed * DeltaTime), Distance);
	SetActorLocationAndRotation(NewLocation, NewRotation);
	UpdateFacing();

	AdvanceSteps(Speed * DeltaTime);
	return false;
}

void AStoryPersonActor::WalkAt(const FVector& NewLocation, float NewYaw, float WalkedDistance)
{
	SetActorLocationAndRotation(NewLocation, FRotator(0.0, NewYaw, 0.0));
	UpdateFacing();
	AdvanceSteps(WalkedDistance);
}

void AStoryPersonActor::PlaceAt(const FVector& NewLocation, float NewYaw)
{
	SetActorLocationAndRotation(NewLocation, FRotator(0.0, NewYaw, 0.0));
	UpdateFacing();
}

void AStoryPersonActor::SetPartVisible(const FString& PartName, bool bNewVisible)
{
	TArray<TWeakObjectPtr<UStaticMeshComponent>> FoundParts;
	Parts.MultiFind(PartName, FoundParts);
	for (const TWeakObjectPtr<UStaticMeshComponent>& Part : FoundParts)
	{
		if (UStaticMeshComponent* Component = Part.Get())
		{
			Component->SetVisibility(bNewVisible);
		}
	}
}

void AStoryPersonActor::AdvanceSteps(float WalkedDistance)
{
	// 두 걸음에 약 120cm를 간다.
	constexpr float StrideLength = 120.0f;
	WalkPhase = FMath::Fmod(WalkPhase + WalkedDistance / StrideLength * UE_TWO_PI, UE_TWO_PI);
	bWalkedThisTick = true;
}

void AStoryPersonActor::SetRhythm(float NewRhythm)
{
	Phase += NewRhythm;
	WalkPhase = FMath::Fmod(NewRhythm, UE_TWO_PI);
}

bool AStoryPersonActor::FindLamp(FVector& OutLocation) const
{
	OutLocation = LampLocation.Get(FVector::ZeroVector);
	return LampLocation.IsSet();
}

bool AStoryPersonActor::TurnToward(const FVector& Target, float DeltaTime)
{
	const FVector ToTarget = (Target - GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	if (ToTarget.IsNearlyZero())
	{
		return true;
	}

	const FRotator WantedRotation(0.0, ToTarget.Rotation().Yaw, 0.0);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), WantedRotation, DeltaTime, 5.0f));
	UpdateFacing();
	constexpr double FacingDegrees = 6.0;
	return FMath::Abs(FRotator::NormalizeAxis(WantedRotation.Yaw - GetActorRotation().Yaw)) < FacingDegrees;
}

void AStoryPersonActor::StandOnFloor(float DeltaTime, const AActor* IgnoredActor)
{
	const FVector PersonLocation = GetActorLocation();
	/** 창고 마루의 높이까지는 뛰어 올라도 바닥을 놓치지 않는다. */
	constexpr double HighestStep = 110.0;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(PersonFloor), false, IgnoredActor);
	FHitResult FloorHit;
	const bool bFound = GetWorld()->LineTraceSingleByChannel(FloorHit, PersonLocation + FVector(0.0, 0.0, HighestStep), PersonLocation - FVector(0.0, 0.0, 300.0), ECC_Visibility, QueryParams);
	// 담이나 자루 안에서 시작한 선은 바닥을 알려 주지 못한다.
	if (!bFound || FloorHit.bStartPenetrating)
	{
		return;
	}
	const double NewHeight = FMath::FInterpTo(PersonLocation.Z, FloorHit.ImpactPoint.Z, static_cast<double>(DeltaTime), 14.0);
	SetActorLocation(FVector(PersonLocation.X, PersonLocation.Y, NewHeight));
}

void AStoryPersonActor::UpdateFacing()
{
	for (UMaterialInstanceDynamic* Material : Materials)
	{
		if (Material)
		{
			PlaceMaterials::SetPersonFacing(*Material, GetActorTransform());
		}
	}
}

void AStoryPersonActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	WalkAmount = FMath::FInterpTo(WalkAmount, bWalkedThisTick ? 1.0f : 0.0f, DeltaTime, 7.0f);
	bWalkedThisTick = false;
	if (IsHidden())
	{
		return;
	}

	const APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (!Controller || !Controller->PlayerCameraManager)
	{
		return;
	}
	const FVector ViewLocation = Controller->PlayerCameraManager->GetCameraLocation();
	if (FVector::DistSquared(ViewLocation, GetActorLocation()) > FMath::Square(MotionDistance))
	{
		return;
	}

	const UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>();
	const bool bSpeaking = Sounds && Sounds->IsSpeaking(SpeakerId);
	const float Loudness = bSpeaking ? Sounds->GetVoiceLoudness(SpeakerId) : 0.0f;
	const float WantedMouth = StoryPersonSettings::MaxMouth * FMath::Clamp(FMath::Sqrt(Loudness) * 2.3f - 0.12f, 0.0f, 1.0f);
	Mouth = FMath::FInterpTo(Mouth, WantedMouth, DeltaTime, 17.0f);

	UpdateBlink(DeltaTime);
	UpdateGaze(DeltaTime, ViewLocation, bSpeaking);

	const float Time = GetWorld()->GetTimeSeconds() + Phase;
	PlaceMaterials::FPersonMotion Motion;
	Motion.Blink = Blink;
	Motion.Mouth = Mouth;
	Motion.Breath = FMath::Sin(Time * 1.55f);
	Motion.Sway = 1.1f * FMath::PerlinNoise1D(Time * 0.23f);
	Motion.HeadYaw = FMath::DegreesToRadians(HeadYaw);
	Motion.HeadPitch = FMath::DegreesToRadians(HeadPitch);
	Motion.EyeYaw = FMath::DegreesToRadians(EyeYaw);
	Motion.EyePitch = FMath::DegreesToRadians(EyePitch);
	Motion.WalkPhase = WalkPhase;
	Motion.WalkAmount = WalkAmount;
	for (UMaterialInstanceDynamic* Material : Materials)
	{
		if (Material)
		{
			PlaceMaterials::SetPersonMotion(*Material, Motion);
		}
	}
}

void AStoryPersonActor::UpdateBlink(float DeltaTime)
{
	BlinkClock += DeltaTime;
	const float BlinkTime = BlinkClock - NextBlinkSeconds;
	if (BlinkTime < 0.0f)
	{
		Blink = 0.0f;
		return;
	}

	// 감을 때는 빠르고 뜰 때는 조금 느리다.
	const float Progress = BlinkTime / StoryPersonSettings::BlinkSeconds;
	if (Progress < 1.0f)
	{
		constexpr float ClosedAt = 0.36f;
		Blink = Progress < ClosedAt ? FMath::SmoothStep(0.0f, ClosedAt, Progress) : 1.0f - FMath::SmoothStep(ClosedAt, 1.0f, Progress);
		return;
	}

	Blink = 0.0f;
	BlinkClock = 0.0f;
	// 가끔 두 번 잇달아 깜빡인다.
	NextBlinkSeconds = FMath::FRand() < 0.14f ? 0.10f : FMath::FRandRange(2.0f, 5.6f);
}

void AStoryPersonActor::UpdateGaze(float DeltaTime, const FVector& ViewLocation, bool bSpeaking)
{
	using namespace StoryPersonSettings;

	const FVector ToView = GetActorTransform().InverseTransformPosition(ViewLocation) - (NeckLocation + FVector(8.0, 0.0, 12.0));
	const float ViewYaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(ToView.Y, ToView.X)));
	const float ViewPitch = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(ToView.Z, ToView.Size2D())));

	// 등 뒤까지 돌아보지는 않는다.
	const float NoticeYaw = bSpeaking ? 100.0f : 72.0f;
	const bool bLooking = FMath::Abs(ViewYaw) < NoticeYaw && (bSpeaking || ToView.Size() < NoticeDistance);

	const float Time = GetWorld()->GetTimeSeconds() + Phase;
	float WantedYaw = 9.0f * FMath::PerlinNoise1D(Time * 0.17f);
	float WantedPitch = 3.5f * FMath::PerlinNoise1D(Time * 0.21f + 40.0f);
	float WantedHeadYaw = WantedYaw;
	float WantedHeadPitch = WantedPitch;
	if (bLooking)
	{
		WantedYaw = ViewYaw;
		WantedPitch = ViewPitch;
		WantedHeadYaw = FMath::Clamp(ViewYaw * 0.72f, -MaxHeadYawDegrees, MaxHeadYawDegrees) + 1.6f * FMath::PerlinNoise1D(Time * 0.6f);
		WantedHeadPitch = FMath::Clamp(ViewPitch * 0.5f, -10.0f, 12.0f) + 1.4f * FMath::PerlinNoise1D(Time * 0.5f + 20.0f);
		if (bSpeaking)
		{
			// 말하는 동안에는 고개가 말을 따라 조금씩 끄덕인다.
			WantedHeadPitch += 2.4f * FMath::PerlinNoise1D(Time * 1.7f + 80.0f);
		}
	}
	HeadYaw = FMath::FInterpTo(HeadYaw, WantedHeadYaw, DeltaTime, bLooking ? 2.6f : 1.2f);
	HeadPitch = FMath::FInterpTo(HeadPitch, WantedHeadPitch, DeltaTime, bLooking ? 2.6f : 1.2f);

	// 눈은 한곳에 멈춰 있지 않고 잘게 옮겨 다닌다.
	EyeDriftTimeLeft -= DeltaTime;
	if (EyeDriftTimeLeft <= 0.0f)
	{
		EyeDriftTimeLeft = FMath::FRandRange(0.35f, 1.7f);
		EyeDrift = FVector2f(FMath::FRandRange(-1.6f, 1.6f), FMath::FRandRange(-0.9f, 0.9f));
	}
	EyeYaw = FMath::FInterpTo(EyeYaw, FMath::Clamp(WantedYaw - HeadYaw + EyeDrift.X, -MaxEyeYawDegrees, MaxEyeYawDegrees), DeltaTime, 20.0f);
	EyePitch = FMath::FInterpTo(EyePitch, FMath::Clamp(WantedPitch - HeadPitch + EyeDrift.Y, -MaxEyePitchDegrees, MaxEyePitchDegrees), DeltaTime, 20.0f);
}
