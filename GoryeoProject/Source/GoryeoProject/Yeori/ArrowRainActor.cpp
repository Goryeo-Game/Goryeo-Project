#include "Yeori/ArrowRainActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GoryeoProject.h"
#include "Sound/StorySoundSubsystem.h"
#include "World/StoryPlaceActor.h"

namespace ArrowRainSettings
{
	/** 땅에 박혀 남는 것까지 합친 수. 넘치면 오래된 것부터 다시 쓴다. */
	constexpr int32 SlotCount = 260;
	constexpr float FlightSeconds = 0.62f;
	/** 한꺼번에 쏘아도 조금씩 어긋나 떨어진다. */
	constexpr float Straggle = 0.42f;
	constexpr double FlightDistance = 3300.0;
	constexpr double FlightHeight = 1350.0;
	constexpr double BuriedDepth = 7.0;
}

AArrowRainActor::AArrowRainActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AArrowRainActor::Begin(const AStoryPlaceActor& Place)
{
	// 처음에는 모두 땅속 깊이 두었다가 하나씩 꺼내 쓴다.
	Slots.Init(FTransform(FQuat::Identity, GetActorLocation() - FVector(0.0, 0.0, 900.0), FVector(1.0)), ArrowRainSettings::SlotCount);
	for (const TCHAR* PropName : { TEXT("arrow"), TEXT("fletch") })
	{
		const UStaticMeshComponent* Pattern = Place.FindProp(PropName);
		if (!Pattern)
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("No arrow shape in this place: %s"), PropName);
			continue;
		}
		UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(this);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(RootComponent);
		Part->SetStaticMesh(Pattern->GetStaticMesh());
		Part->SetMaterial(0, Pattern->GetMaterial(0));
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->RegisterComponent();
		AddInstanceComponent(Part);
		Part->AddInstances(Slots, false, true);
		Parts.Add(Part);
	}
}

void AArrowRainActor::SetSafeSpot(const FVector& Location, float Radius)
{
	SafeSpot = Location;
	SafeRadius = Radius;
}

void AArrowRainActor::Shoot(const FVector& Center, float Spread, int32 Count, const FVector& Flight, float WarningSeconds)
{
	using namespace ArrowRainSettings;

	if (Parts.IsEmpty())
	{
		return;
	}
	const FVector Forward = Flight.GetSafeNormal2D();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FFlyingArrow& Arrow = Flying.AddDefaulted_GetRef();
		Arrow.Slot = NextSlot;
		NextSlot = (NextSlot + 1) % SlotCount;

		const float Angle = FMath::FRandRange(0.0f, UE_TWO_PI);
		const float Distance = Spread * FMath::Sqrt(FMath::FRand());
		Arrow.End = Center + FVector(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 0.0);
		const FVector FromSafe = (Arrow.End - SafeSpot) * FVector(1.0, 1.0, 0.0);
		if (FromSafe.Size() < SafeRadius)
		{
			// 플레이어 바로 곁에 박힌다.
			const FVector Away = FromSafe.IsNearlyZero() ? Forward : FromSafe.GetSafeNormal2D();
			Arrow.End = SafeSpot + Away * SafeRadius * FMath::FRandRange(1.0f, 1.5f);
		}
		Arrow.End.Z = GetActorLocation().Z;
		Arrow.Start = Arrow.End - Forward * FlightDistance + FVector(0.0, 0.0, FlightHeight);
		Arrow.SecondsLeft = WarningSeconds + (Index == 0 ? 0.0f : FMath::FRandRange(0.0f, Straggle));
	}
	SecondsUntilHit = WarningSeconds;
	HitSoundsLeft = 5;
	if (UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>())
	{
		Sounds->PlayEffect(FString::Printf(TEXT("Arrow_Whistle_%d"), FMath::RandRange(1, 3)), 0.9f);
	}
}

FTransform AArrowRainActor::MakeFlyingTransform(const FFlyingArrow& Arrow) const
{
	using namespace ArrowRainSettings;

	// 높이 솟았다가 떨어지는 마지막 부분만 보여 준다.
	const double Amount = FMath::Clamp(1.0 - Arrow.SecondsLeft / FlightSeconds, 0.0, 1.0);
	const double Fall = Arrow.Start.Z - Arrow.End.Z;
	FVector Location = FMath::Lerp(Arrow.Start, Arrow.End, Amount);
	Location.Z = Arrow.Start.Z - Fall * (0.45 * Amount + 0.55 * Amount * Amount) - BuriedDepth * Amount;
	FVector Along = Arrow.End - Arrow.Start;
	Along.Z = -Fall * (0.45 + 1.10 * Amount);
	return FTransform(FRotationMatrix::MakeFromX(Along).ToQuat(), Location, FVector(1.0));
}

void AArrowRainActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (Flying.IsEmpty())
	{
		return;
	}

	const float StepDelta = FMath::Min(DeltaTime, 0.1f);
	const float HitBefore = SecondsUntilHit;
	SecondsUntilHit -= StepDelta;
	for (int32 Index = Flying.Num() - 1; Index >= 0; --Index)
	{
		FFlyingArrow& Arrow = Flying[Index];
		Arrow.SecondsLeft -= StepDelta;
		if (Arrow.SecondsLeft <= ArrowRainSettings::FlightSeconds)
		{
			Slots[Arrow.Slot] = MakeFlyingTransform(Arrow);
		}
		if (Arrow.SecondsLeft > 0.0f)
		{
			continue;
		}
		if (HitSoundsLeft > 0)
		{
			--HitSoundsLeft;
			if (UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>())
			{
				Sounds->PlayEffect(FString::Printf(TEXT("Arrow_Hit_%d"), FMath::RandRange(1, 3)), 0.9f, &Arrow.End);
			}
		}
		Flying.RemoveAt(Index);
	}
	PushTransforms();
	if (Flying.IsEmpty())
	{
		SecondsUntilHit = -1.0f;
	}
	if (HitBefore > 0.0f && SecondsUntilHit <= 0.0f)
	{
		OnFirstHit.ExecuteIfBound();
	}
}

void AArrowRainActor::PushTransforms()
{
	for (UInstancedStaticMeshComponent* Part : Parts)
	{
		Part->BatchUpdateInstancesTransforms(0, Slots, true, true, true);
	}
}
