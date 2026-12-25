#include "Yeori/FieldPeopleActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "World/StoryPersonActor.h"
#include "World/StoryRopes.h"

namespace FieldPeopleSettings
{
	constexpr float NamedMotionDistance = 1500.0f;
	constexpr float CrowdMotionDistance = 2600.0f;

	/**
	 * 선 모습을 이만큼 눈 속으로 낮추면 무릎을 꿇은 것처럼 보인다. 긴 옷자락이 다리가 없는 것을 가려 준다.
	 * 목까지의 높이에 대한 비율이다.
	 */
	constexpr double KneelDrop = 0.40;
	constexpr float SecondsToStand = 0.85f;
	/** 달릴 때는 한 걸음에 더 멀리 간다. */
	constexpr float LongStride = 0.62f;
	constexpr double ArriveDistance = 25.0;
	/** 업힌 사람의 자리 (업은 사람을 기준으로 한 cm) */
	const FVector CarriedPlace(-31.0, 0.0, 62.0);
	/** 무릎을 꿇은 사람의 매듭은 이만큼 낮다. */
	constexpr double KneelingKnotDrop = 58.0;
}

AFieldPeopleActor::AFieldPeopleActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AFieldPeopleActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	People.Reset();
	Ties.Reset();
	for (AStoryPersonActor* Model : Models)
	{
		if (IsValid(Model))
		{
			Model->Destroy();
		}
	}
	Models.Reset();
	Super::EndPlay(EndPlayReason);
}

AStoryPersonActor* AFieldPeopleActor::SpawnPerson(const FString& PersonId)
{
	const TObjectPtr<AStoryPersonActor>* Twin = Models.FindByPredicate([&PersonId](const AStoryPersonActor* Other) { return Other->GetPersonId() == PersonId; });

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStoryPersonActor* Model = GetWorld()->SpawnActor<AStoryPersonActor>(GetActorLocation(), FRotator::ZeroRotator, SpawnParameters);
	if (!Model)
	{
		return nullptr;
	}
	const bool bCrowd = PersonId.Contains(TEXT("_"));
	Model->SetMotionDistance(bCrowd ? FieldPeopleSettings::CrowdMotionDistance : FieldPeopleSettings::NamedMotionDistance);
	if (!Model->BuildPerson(PersonId, Twin ? Twin->Get() : nullptr))
	{
		Model->Destroy();
		return nullptr;
	}
	Model->SetRhythm(1.7f * Models.Num());
	Model->SetActorHiddenInGame(true);
	Models.Add(Model);
	return Model;
}

int32 AFieldPeopleActor::AddPerson(const FString& PersonId, const FVector& Location, float Yaw, bool bStanding, const FString& SpeakerId)
{
	FFieldPerson Person;
	Person.Model = SpawnPerson(PersonId);
	if (Person.Model && !SpeakerId.IsEmpty())
	{
		Person.Model->SetSpeakerId(SpeakerId);
	}
	Person.Location = Location;
	Person.Yaw = Yaw;
	Person.WantedYaw = Yaw;
	Person.bWantsStanding = bStanding;
	Person.Height = bStanding ? 1.0f : 0.0f;
	ShowPerson(Person, 0.0f);
	return People.Add(Person);
}

void AFieldPeopleActor::SetStanding(int32 Index, bool bStanding)
{
	if (People.IsValidIndex(Index))
	{
		People[Index].bWantsStanding = bStanding;
	}
}

void AFieldPeopleActor::SetHidden(int32 Index, bool bNewHidden)
{
	if (People.IsValidIndex(Index))
	{
		People[Index].bHidden = bNewHidden;
		ShowPerson(People[Index], 0.0f);
	}
}

void AFieldPeopleActor::SetPlace(int32 Index, const FVector& Location, float Yaw)
{
	if (People.IsValidIndex(Index))
	{
		FFieldPerson& Person = People[Index];
		Person.Path.Reset();
		Person.Location = Location;
		Person.Yaw = Yaw;
		Person.WantedYaw = Yaw;
		ShowPerson(Person, 0.0f);
	}
}

void AFieldPeopleActor::Walk(int32 Index, const FVector& Location, float Yaw)
{
	if (!People.IsValidIndex(Index) || People[Index].bHidden)
	{
		return;
	}
	FFieldPerson& Person = People[Index];
	const float StepDistance = static_cast<float>(FVector::Dist2D(Person.Location, Location));
	Person.Path.Reset();
	Person.Location = Location;
	// 돌아설 때 몸이 한 번에 뒤집히지 않게 한다. 1cm를 가는 동안 이만큼 돈다. (도)
	constexpr float DegreesPerStep = 2.4f;
	Person.Yaw = static_cast<float>(FMath::RInterpConstantTo(FRotator(0.0, Person.Yaw, 0.0), FRotator(0.0, Yaw, 0.0), StepDistance, DegreesPerStep).Yaw);
	Person.WantedYaw = Person.Yaw;
	ShowPerson(Person, StepDistance);
}

void AFieldPeopleActor::FaceToward(int32 Index, const FVector& Target)
{
	if (People.IsValidIndex(Index))
	{
		People[Index].WantedYaw = static_cast<float>((Target - People[Index].Location).GetSafeNormal2D().Rotation().Yaw);
	}
}

void AFieldPeopleActor::Go(int32 Index, const TArray<FVector>& Path, float Speed, bool bVanish)
{
	if (People.IsValidIndex(Index))
	{
		FFieldPerson& Person = People[Index];
		Person.Path = Path;
		Person.Speed = Speed;
		Person.bVanish = bVanish;
		Person.bWantsStanding = true;
	}
}

void AFieldPeopleActor::Stop(int32 Index)
{
	if (People.IsValidIndex(Index))
	{
		People[Index].Path.Reset();
	}
}

void AFieldPeopleActor::Carry(int32 CarrierIndex, int32 CarriedIndex)
{
	if (People.IsValidIndex(CarrierIndex) && People.IsValidIndex(CarriedIndex))
	{
		People[CarriedIndex].CarrierIndex = CarrierIndex;
		People[CarriedIndex].Path.Reset();
	}
}

void AFieldPeopleActor::Tie(int32 FrontIndex, int32 BackIndex)
{
	Ties.Add({ FrontIndex, BackIndex });
}

void AFieldPeopleActor::Untie(int32 Index)
{
	Ties.RemoveAll([Index](const FTie& Knot) { return Knot.Front == Index || Knot.Back == Index; });
	FreeHands(Index);
}

void AFieldPeopleActor::UntiePlayer()
{
	Ties.RemoveAll([](const FTie& Knot) { return Knot.Front == INDEX_NONE || Knot.Back == INDEX_NONE; });
}

void AFieldPeopleActor::SetPlayerFeet(const FVector& Feet, float Yaw)
{
	PlayerTransform = FTransform(FRotator(0.0, Yaw, 0.0), Feet);
}

void AFieldPeopleActor::FreeHands(int32 Index)
{
	if (People.IsValidIndex(Index) && IsValid(People[Index].Model))
	{
		People[Index].Model->SetPartVisible(TEXT("rope"), false);
	}
}

bool AFieldPeopleActor::IsMoving(int32 Index) const
{
	return People.IsValidIndex(Index) && !People[Index].Path.IsEmpty();
}

bool AFieldPeopleActor::IsHidden(int32 Index) const
{
	return !People.IsValidIndex(Index) || People[Index].bHidden;
}

FVector AFieldPeopleActor::GetPlace(int32 Index) const
{
	return People.IsValidIndex(Index) ? People[Index].Location : GetActorLocation();
}

FVector AFieldPeopleActor::GetMouth(int32 Index) const
{
	if (!People.IsValidIndex(Index))
	{
		return GetActorLocation();
	}
	const FFieldPerson& Person = People[Index];
	return IsValid(Person.Model) ? Person.Model->GetMouthLocation() : Person.Location + FVector(0.0, 0.0, 90.0);
}

int32 AFieldPeopleActor::FindSpeaker(const FString& SpeakerId) const
{
	return People.IndexOfByPredicate([&SpeakerId](const FFieldPerson& Person)
	{
		return IsValid(Person.Model) && !Person.bHidden && Person.Model->GetSpeakerId() == SpeakerId;
	});
}

void AFieldPeopleActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	using namespace FieldPeopleSettings;
	const float StepDelta = FMath::Min(DeltaTime, 0.1f);
	for (FFieldPerson& Person : People)
	{
		if (!Person.bHidden && Person.CarrierIndex == INDEX_NONE)
		{
			UpdatePerson(Person, StepDelta);
		}
	}
	for (FFieldPerson& Person : People)
	{
		if (People.IsValidIndex(Person.CarrierIndex))
		{
			// 업은 사람이 일어서고 앉는 데 맞춰 함께 오르내린다.
			const FFieldPerson& Carrier = People[Person.CarrierIndex];
			const double CarrierDrop = IsValid(Carrier.Model) ? Carrier.Model->GetNeckHeight() * KneelDrop * (1.0 - Carrier.Height) : 0.0;
			const FTransform CarrierTransform(FRotator(0.0, Carrier.Yaw, 0.0), Carrier.Location - FVector(0.0, 0.0, CarrierDrop));
			Person.Location = CarrierTransform.TransformPosition(CarriedPlace);
			Person.Yaw = Carrier.Yaw;
			Person.bHidden = Carrier.bHidden;
			ShowPerson(Person, 0.0f);
		}
	}
	UpdateRopes();
}

void AFieldPeopleActor::UpdatePerson(FFieldPerson& Person, float DeltaTime)
{
	using namespace FieldPeopleSettings;

	const bool bGoing = !Person.Path.IsEmpty();
	const bool bStand = Person.bWantsStanding && !(bDucking && bGoing);
	const float HeightBefore = Person.Height;
	Person.Height = FMath::FInterpConstantTo(Person.Height, bStand ? 1.0f : 0.0f, DeltaTime, 1.0f / SecondsToStand);

	float StepDistance = 0.0f;
	if (bGoing && Person.Height >= 1.0f)
	{
		const FVector ToTarget = (Person.Path[0] - Person.Location) * FVector(1.0, 1.0, 0.0);
		const double Distance = ToTarget.Size();
		StepDistance = static_cast<float>(FMath::Min(static_cast<double>(Person.Speed * DeltaTime), Distance));
		if (Distance > UE_KINDA_SMALL_NUMBER)
		{
			Person.Location += ToTarget / Distance * StepDistance;
			Person.WantedYaw = static_cast<float>(ToTarget.Rotation().Yaw);
		}
		if (Distance - StepDistance < ArriveDistance)
		{
			Person.Path.RemoveAt(0);
			if (Person.Path.IsEmpty() && Person.bVanish)
			{
				Person.bHidden = true;
			}
		}
	}

	const float YawBefore = Person.Yaw;
	Person.Yaw = static_cast<float>(FMath::RInterpTo(FRotator(0.0, Person.Yaw, 0.0), FRotator(0.0, Person.WantedYaw, 0.0), DeltaTime, 5.0f).Yaw);
	const bool bTurned = FMath::Abs(FRotator::NormalizeAxis(Person.Yaw - YawBefore)) > 0.01;
	// 제자리에 있는 사람은 건드리지 않아야 발이 멈춰 선다.
	if (StepDistance > 0.0f || bTurned || HeightBefore != Person.Height || Person.bHidden)
	{
		ShowPerson(Person, StepDistance);
	}
}

void AFieldPeopleActor::ShowPerson(const FFieldPerson& Person, float StepDistance) const
{
	using namespace FieldPeopleSettings;

	if (!IsValid(Person.Model))
	{
		return;
	}
	Person.Model->SetActorHiddenInGame(Person.bHidden);
	if (Person.bHidden)
	{
		return;
	}

	const double Drop = Person.Model->GetNeckHeight() * KneelDrop * (1.0 - FMath::SmoothStep(0.0f, 1.0f, Person.Height));
	const FVector Place = Person.Location - FVector(0.0, 0.0, Drop);
	if (StepDistance > 0.0f)
	{
		Person.Model->WalkAt(Place, Person.Yaw, StepDistance * LongStride);
	}
	else
	{
		Person.Model->PlaceAt(Place, Person.Yaw);
	}
}

FVector AFieldPeopleActor::FindKnot(int32 Index, const FVector& Knot) const
{
	if (!People.IsValidIndex(Index))
	{
		return PlayerTransform.TransformPosition(Knot);
	}
	const FFieldPerson& Person = People[Index];
	const FVector Lowered = Knot - FVector(0.0, 0.0, FieldPeopleSettings::KneelingKnotDrop * (1.0 - Person.Height));
	return FTransform(FRotator(0.0, Person.Yaw, 0.0), Person.Location).TransformPosition(Lowered);
}

void AFieldPeopleActor::UpdateRopes()
{
	if (Ties.IsEmpty() && !Ropes)
	{
		return;
	}
	if (!Ropes)
	{
		Ropes = StoryRopes::MakeComponent(*this);
	}

	TArray<FRopeSpan> Spans;
	for (const FTie& Knot : Ties)
	{
		FRopeSpan& Span = Spans.AddDefaulted_GetRef();
		Span.Start = FindKnot(Knot.Front, StoryRopes::WaistKnot);
		Span.End = FindKnot(Knot.Back, StoryRopes::Wrists);
		Span.Sag = 26.0f;
	}
	StoryRopes::Update(*Ropes, Spans, GetActorLocation().Z);
}
