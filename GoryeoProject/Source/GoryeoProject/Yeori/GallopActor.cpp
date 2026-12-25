#include "Yeori/GallopActor.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "World/StoryPersonActor.h"

namespace GallopSettings
{
	constexpr float MotionDistance = 6500.0f;
	/** 걸음걸이로 달리는 모습을 흉내 낸다. 간 거리의 이만큼만 발을 옮긴 것으로 친다. */
	constexpr float StrideScale = 0.36f;
	/** 한 번 뛰어오르는 동안 가는 거리 (cm) */
	constexpr float BoundLength = 330.0f;
	constexpr double BoundHeight = 11.0;
	constexpr float ClashSpeed = 330.0f;
	constexpr float NeverSeconds = 1000.0f;
}

AGallopActor::AGallopActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AGallopActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Riders.Reset();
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

int32 AGallopActor::AddRider(const FString& PersonId, const FVector& Location, float Yaw)
{
	const TObjectPtr<AStoryPersonActor>* Twin = People.FindByPredicate([&PersonId](const AStoryPersonActor* Other) { return Other->GetPersonId() == PersonId; });

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStoryPersonActor* Person = GetWorld()->SpawnActor<AStoryPersonActor>(Location, FRotator(0.0, Yaw, 0.0), SpawnParameters);
	if (!Person)
	{
		return INDEX_NONE;
	}
	Person->SetMotionDistance(GallopSettings::MotionDistance);
	if (!Person->BuildPerson(PersonId, Twin ? Twin->Get() : nullptr))
	{
		Person->Destroy();
		return INDEX_NONE;
	}
	Person->SetRhythm(1.9f * People.Num());
	People.Add(Person);

	FRider Rider;
	Rider.Person = Person;
	Rider.Location = Location;
	Rider.Beat = 0.7f * Riders.Num();
	return Riders.Add(Rider);
}

void AGallopActor::Ride(int32 Index, const FVector& From, const FVector& To, float Speed, float DelaySeconds)
{
	if (!Riders.IsValidIndex(Index))
	{
		return;
	}
	FRider& Rider = Riders[Index];
	Rider.Mode = ERiderMode::Riding;
	Rider.Location = From;
	Rider.Target = To;
	Rider.Speed = Speed;
	Rider.DelaySeconds = DelaySeconds;
}

void AGallopActor::Clash(int32 Index, const FVector& Center, float Radius, float Phase, bool bClockwise)
{
	if (!Riders.IsValidIndex(Index))
	{
		return;
	}
	FRider& Rider = Riders[Index];
	Rider.Mode = ERiderMode::Clashing;
	Rider.Center = Center;
	Rider.Radius = Radius;
	Rider.Angle = Phase;
	Rider.Turn = bClockwise ? -1.0f : 1.0f;
}

float AGallopActor::GetSecondsUntil(const FVector& Location) const
{
	float Soonest = GallopSettings::NeverSeconds;
	for (const FRider& Rider : Riders)
	{
		if (Rider.Mode != ERiderMode::Riding)
		{
			continue;
		}
		const FVector Direction = (Rider.Target - Rider.Location).GetSafeNormal2D();
		const double Ahead = FVector::DotProduct(Location - Rider.Location, Direction);
		if (Ahead > 0.0)
		{
			Soonest = FMath::Min(Soonest, Rider.DelaySeconds + static_cast<float>(Ahead) / FMath::Max(Rider.Speed, 1.0f));
		}
	}
	return Soonest;
}

float AGallopActor::GetNearestDistance(const FVector& Location) const
{
	double Nearest = 1000000.0;
	for (const FRider& Rider : Riders)
	{
		if (Rider.Mode == ERiderMode::Riding && Rider.DelaySeconds <= 0.0f)
		{
			Nearest = FMath::Min(Nearest, FVector::Dist2D(Location, Rider.Location));
		}
	}
	return static_cast<float>(Nearest);
}

bool AGallopActor::IsAnyoneRiding() const
{
	return Riders.ContainsByPredicate([](const FRider& Rider) { return Rider.Mode == ERiderMode::Riding; });
}

void AGallopActor::Gallop(FRider& Rider, const FVector& NewLocation, float NewYaw, float Distance) const
{
	using namespace GallopSettings;

	Rider.Location = NewLocation;
	Rider.Beat = FMath::Fmod(Rider.Beat + Distance / BoundLength * UE_TWO_PI, UE_TWO_PI);
	const FVector Bounded = NewLocation + FVector(0.0, 0.0, BoundHeight * FMath::Max(FMath::Sin(Rider.Beat), 0.0f));
	Rider.Person->WalkAt(Bounded, NewYaw, Distance * StrideScale);
	// 뛰어오를 때는 앞이 들리고 내려앉을 때는 앞이 숙는다.
	Rider.Person->SetActorRotation(FRotator(4.0 * FMath::Cos(Rider.Beat), NewYaw, 0.0));
}

void AGallopActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float StepDelta = FMath::Min(DeltaTime, 0.1f);
	for (FRider& Rider : Riders)
	{
		if (!IsValid(Rider.Person))
		{
			continue;
		}
		if (Rider.Mode == ERiderMode::Riding)
		{
			if (Rider.DelaySeconds > 0.0f)
			{
				Rider.DelaySeconds -= StepDelta;
				continue;
			}
			Rider.Person->SetActorHiddenInGame(false);
			const FVector ToTarget = (Rider.Target - Rider.Location) * FVector(1.0, 1.0, 0.0);
			const float Distance = Rider.Speed * StepDelta;
			if (ToTarget.Size() <= Distance)
			{
				Rider.Mode = ERiderMode::Gone;
				Rider.Person->SetActorHiddenInGame(true);
				continue;
			}
			const FVector Direction = ToTarget.GetSafeNormal2D();
			Gallop(Rider, Rider.Location + Direction * Distance, static_cast<float>(Direction.Rotation().Yaw), Distance);
		}
		else if (Rider.Mode == ERiderMode::Clashing)
		{
			const float Distance = GallopSettings::ClashSpeed * StepDelta;
			Rider.Angle += Rider.Turn * Distance / FMath::Max(Rider.Radius, 1.0f);
			// 한쪽으로 몰렸다가 다시 벌어지도록 도는 자리를 조금씩 흔든다.
			const float Reach = Rider.Radius * (1.0f + 0.35f * FMath::Sin(Rider.Angle * 2.3f + Rider.Radius));
			const FVector Spoke(FMath::Cos(Rider.Angle), FMath::Sin(Rider.Angle), 0.0);
			const FVector Heading = FVector(-Spoke.Y, Spoke.X, 0.0) * Rider.Turn;
			Gallop(Rider, Rider.Center + Spoke * Reach, static_cast<float>(Heading.Rotation().Yaw), Distance);
		}
	}
}
