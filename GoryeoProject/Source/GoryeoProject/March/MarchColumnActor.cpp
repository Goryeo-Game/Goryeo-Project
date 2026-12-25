#include "March/MarchColumnActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GoryeoProject.h"
#include "March/NorthMarch.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "World/PlaceMaterials.h"
#include "World/StoryPersonActor.h"
#include "World/StoryPlaceActor.h"
#include "World/StoryPlaceData.h"

namespace MarchColumnSettings
{
	/** 어느 줄에 묶여 있는지 */
	enum class ERope : uint8
	{
		None,
		/** 플레이어의 왼쪽 줄 */
		Left,
		/** 플레이어가 묶인 줄 */
		Middle
	};

	struct FPlacedPerson
	{
		const TCHAR* PersonId;
		float Ahead;
		float Side;
		ERope Rope;
	};

	const TCHAR* const MakdongId = TEXT("Makdong");
	const TCHAR* const PassingRiderId = TEXT("March_Rider2");

	/** 플레이어를 기준으로 한 자리 (cm). 한 줄에 적힌 차례가 묶인 차례다. */
	const FPlacedPerson Column[] =
	{
		{ TEXT("March_Old"), 672.0f, -108.0f, ERope::Left }, { TEXT("March_Woman"), 545.0f, -112.0f, ERope::Left },
		{ TEXT("March_Youth"), 415.0f, -110.0f, ERope::Left }, { TEXT("March_Man"), 290.0f, -112.0f, ERope::Left },
		{ TEXT("Bau"), 165.0f, -112.0f, ERope::Left }, { MakdongId, 45.0f, -112.0f, ERope::Left },
		{ TEXT("Gopdan"), -130.0f, -112.0f, ERope::Left }, { TEXT("March_Man"), -255.0f, -110.0f, ERope::Left },
		{ TEXT("March_Youth"), -380.0f, -112.0f, ERope::Left },

		{ TEXT("March_Youth"), 668.0f, 2.0f, ERope::Middle }, { TEXT("March_Man"), 548.0f, 3.0f, ERope::Middle },
		{ TEXT("March_Old"), 420.0f, 2.0f, ERope::Middle }, { TEXT("March_Woman"), 292.0f, 4.0f, ERope::Middle },
		{ TEXT("March_Handol"), 165.0f, 0.0f, ERope::Middle }, { TEXT("Soli"), -122.0f, -14.0f, ERope::Middle },
		{ TEXT("March_Old"), -250.0f, 2.0f, ERope::Middle }, { TEXT("March_Woman"), -376.0f, 0.0f, ERope::Middle },

		{ TEXT("March_Kkeutsoe"), 330.0f, 150.0f, ERope::None },
		{ TEXT("March_Soldier"), 470.0f, -300.0f, ERope::None }, { TEXT("March_Soldier2"), -190.0f, -310.0f, ERope::None },
		{ TEXT("March_Rider"), 620.0f, 170.0f, ERope::None }, { PassingRiderId, -640.0f, 190.0f, ERope::None },
	};

	constexpr float NamedMotionDistance = 1500.0f;
	constexpr float CrowdMotionDistance = 2600.0f;

	constexpr float RiderSpeed = 78.0f;
	constexpr float RiderFrontAhead = 1080.0f;
	constexpr float RiderNearSide = 190.0f;
	/** 끝쇠와 앞의 군사를 비켜 간다. */
	constexpr float RiderFarSide = 300.0f;

	constexpr int32 RopeSegments = 9;
	constexpr double RopeThickness = 2.1;
	constexpr float RopeSag = 11.0f;
	/** 아무도 묶이지 않은 줄은 눈 위에 끌린다. */
	constexpr float EmptyRopeSag = 92.0f;
	/** 허리 뒤의 매듭과 묶인 손목의 자리 */
	const FVector WaistKnot(-17.0, 0.0, 99.0);
	const FVector Wrists(25.0, 0.0, 94.0);
	/** 솔이는 다른 사람보다 작다. */
	constexpr double ChildScale = 0.72;
}

AMarchColumnActor::AMarchColumnActor()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AMarchColumnActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Walkers.Reset();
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

void AMarchColumnActor::Clear()
{
	Walkers.Reset();
	RopeLinks.Reset();
	RiderIndex = INDEX_NONE;
	bRiderPassing = false;
	bRiderStopped = false;
	for (AStoryPersonActor* Person : People)
	{
		if (IsValid(Person))
		{
			Person->SetActorHiddenInGame(true);
		}
	}
	if (Ropes)
	{
		Ropes->SetVisibility(false);
	}
}

AStoryPersonActor* AMarchColumnActor::TakePerson(const FString& PersonId, float MotionDistance)
{
	AStoryPersonActor* Twin = nullptr;
	for (AStoryPersonActor* Person : People)
	{
		if (!IsValid(Person) || Person->GetPersonId() != PersonId)
		{
			continue;
		}
		if (Person->IsHidden())
		{
			Person->SetActorHiddenInGame(false);
			return Person;
		}
		Twin = Person;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStoryPersonActor* NewPerson = GetWorld()->SpawnActor<AStoryPersonActor>(GetActorLocation(), FRotator::ZeroRotator, SpawnParameters);
	if (!NewPerson)
	{
		return nullptr;
	}
	NewPerson->SetMotionDistance(MotionDistance);
	if (!NewPerson->BuildPerson(PersonId, Twin))
	{
		NewPerson->Destroy();
		return nullptr;
	}
	NewPerson->SetRhythm(1.7f * People.Num());
	People.Add(NewPerson);
	return NewPerson;
}

void AMarchColumnActor::LineUp(const AStoryPlaceActor& Place, float StartDistance, bool bMakdongMissing)
{
	using namespace MarchColumnSettings;

	Clear();
	Head = StartDistance;
	Road.Read(Place);
	if (Road.IsEmpty())
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No road for the march"));
		return;
	}

	for (const FPlacedPerson& Placed : Column)
	{
		const FString PersonId = Placed.PersonId;
		FWalker Walker;
		Walker.Ahead = Placed.Ahead;
		Walker.Side = Placed.Side;
		if (!bMakdongMissing || PersonId != MakdongId)
		{
			Walker.Person = TakePerson(PersonId, PersonId.StartsWith(TEXT("March_")) ? CrowdMotionDistance : NamedMotionDistance);
			PlaceWalker(Walker, 0.0f);
		}
		if (PersonId == PassingRiderId)
		{
			RiderIndex = Walkers.Num();
		}
		// 줄을 이을 때 표의 차례를 쓰므로, 빈자리도 그대로 넣어 둔다.
		Walkers.Add(Walker);
	}
	TieRopes(bMakdongMissing);
}

void AMarchColumnActor::TieRopes(bool bMakdongMissing)
{
	using namespace MarchColumnSettings;

	int32 LastLeft = INDEX_NONE;
	int32 LastMiddle = INDEX_NONE;
	bool bPlayerTied = false;
	bool bEmptySlot = false;
	auto Tie = [this](int32 Front, int32 Back, float Sag)
	{
		FRopeLink& Link = RopeLinks.AddDefaulted_GetRef();
		Link.Front = Front;
		Link.Back = Back;
		Link.Sag = Sag;
	};
	for (int32 Index = 0; Index < Walkers.Num(); ++Index)
	{
		const FPlacedPerson& Placed = Column[Index];
		if (Placed.Rope == ERope::None)
		{
			continue;
		}
		if (!Walkers[Index].Person)
		{
			bEmptySlot |= bMakdongMissing && Placed.Rope == ERope::Left;
			continue;
		}
		if (Placed.Rope == ERope::Left)
		{
			if (LastLeft != INDEX_NONE)
			{
				Tie(LastLeft, Index, bEmptySlot ? EmptyRopeSag : RopeSag);
			}
			bEmptySlot = false;
			LastLeft = Index;
			continue;
		}
		if (!bPlayerTied && Placed.Ahead < 0.0f)
		{
			// 플레이어는 앞사람과 뒷사람 사이에 묶여 있다.
			if (LastMiddle != INDEX_NONE)
			{
				Tie(LastMiddle, INDEX_NONE, RopeSag);
			}
			Tie(INDEX_NONE, Index, RopeSag);
			bPlayerTied = true;
		}
		else if (LastMiddle != INDEX_NONE)
		{
			Tie(LastMiddle, Index, RopeSag);
		}
		LastMiddle = Index;
	}

	MakeRopeComponent();
}

void AMarchColumnActor::MakeRopeComponent()
{
	using namespace MarchColumnSettings;

	const int32 WantedCount = RopeLinks.Num() * RopeSegments;
	if (!Ropes)
	{
		FPlaceSurface RopeSurface;
		RopeSurface.Name = TEXT("march_rope");
		RopeSurface.TextureName = TEXT("hemp");
		RopeSurface.Tint = FLinearColor(1.05f, 0.86f, 0.58f);
		Ropes = NewObject<UInstancedStaticMeshComponent>(this);
		Ropes->SetMobility(EComponentMobility::Movable);
		Ropes->SetupAttachment(RootComponent);
		Ropes->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		Ropes->SetMaterial(0, PlaceMaterials::Create(this, RopeSurface));
		Ropes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ropes->RegisterComponent();
		AddInstanceComponent(Ropes);
	}
	RopeTransforms.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(0.01)), WantedCount);
	Ropes->ClearInstances();
	Ropes->AddInstances(RopeTransforms, false, true);
	Ropes->SetVisibility(true);
}

void AMarchColumnActor::SitDown(const AStoryPlaceActor& Place, EMarchStage Stage)
{
	using namespace MarchColumnSettings;

	Clear();
	auto Sit = [this, &Place](const TCHAR* PersonId, const FString& MarkName, float MotionDistance)
	{
		FTransform Mark;
		AStoryPersonActor* Person = Place.FindMark(MarkName, Mark) ? TakePerson(PersonId, MotionDistance) : nullptr;
		if (Person)
		{
			Person->WalkAt(Mark.GetLocation(), static_cast<float>(Mark.Rotator().Yaw), 0.0f);
			FWalker& Walker = Walkers.AddDefaulted_GetRef();
			Walker.Person = Person;
		}
	};
	Sit(TEXT("MakdongSit"), TEXT("Seat_0"), NamedMotionDistance);
	Sit(TEXT("GopdanSit"), TEXT("Seat_1"), NamedMotionDistance);
	Sit(TEXT("SoliSit"), TEXT("Seat_2"), NamedMotionDistance);
	Sit(TEXT("BauSit"), TEXT("Seat_3"), NamedMotionDistance);
	if (Stage == EMarchStage::SecondNight)
	{
		// 끝쇠는 밥을 들고 온 밤에만 곁에 앉는다.
		Sit(TEXT("KkeutsoeSit"), TEXT("Seat_4"), NamedMotionDistance);
	}
	Sit(TEXT("HandolSit"), TEXT("Seat_5"), NamedMotionDistance);

	const TCHAR* const Guards[] = { TEXT("March_Soldier"), TEXT("March_Soldier2"), TEXT("March_Soldier2"), TEXT("March_Soldier") };
	for (int32 GuardIndex = 0; GuardIndex < UE_ARRAY_COUNT(Guards); ++GuardIndex)
	{
		Sit(Guards[GuardIndex], FString::Printf(TEXT("Guard_%d"), GuardIndex), CrowdMotionDistance);
	}
}

AStoryPersonActor* AMarchColumnActor::FindPerson(const FString& SpeakerId) const
{
	const FWalker* Found = Walkers.FindByPredicate([&SpeakerId](const FWalker& Walker) { return IsValid(Walker.Person) && Walker.Person->GetSpeakerId() == SpeakerId; });
	return Found ? Found->Person : nullptr;
}

void AMarchColumnActor::SetShift(const FString& SpeakerId, float WantedShift)
{
	for (FWalker& Walker : Walkers)
	{
		if (IsValid(Walker.Person) && Walker.Person->GetSpeakerId() == SpeakerId)
		{
			Walker.WantedShift = WantedShift;
		}
	}
}

float AMarchColumnActor::GetRiderAhead() const
{
	return Walkers.IsValidIndex(RiderIndex) ? Walkers[RiderIndex].Ahead : 0.0f;
}

void AMarchColumnActor::FindPlayerSlot(FVector& OutLocation, FVector& OutDirection) const
{
	Road.FindPoint(Head, OutLocation, OutDirection);
}

void AMarchColumnActor::PlaceWalker(const FWalker& Walker, float WalkedDistance) const
{
	if (!IsValid(Walker.Person))
	{
		return;
	}
	FVector RoadPoint;
	FVector Direction;
	Road.FindPoint(Head + Walker.Ahead + Walker.Shift, RoadPoint, Direction);
	const FVector RightSide(-Direction.Y, Direction.X, 0.0);
	FRotator Facing(0.0, Direction.Rotation().Yaw, 0.0);
	if (WalkedDistance > 0.0f)
	{
		// 옆을 보고 서 있던 사람은 첫걸음을 떼며 길 쪽으로 돌아선다. 1cm를 가는 동안 이만큼 돈다. (도)
		constexpr float DegreesPerStep = 2.4f;
		Facing = FMath::RInterpConstantTo(Walker.Person->GetActorRotation(), Facing, WalkedDistance, DegreesPerStep);
	}
	Walker.Person->WalkAt(RoadPoint + RightSide * Walker.Side, static_cast<float>(Facing.Yaw), WalkedDistance);
}

void AMarchColumnActor::Advance(float WalkedDistance, float DeltaTime)
{
	using namespace MarchColumnSettings;

	if (Road.IsEmpty())
	{
		return;
	}
	Head = FMath::Min(Head + WalkedDistance, Road.GetLength());

	for (int32 Index = 0; Index < Walkers.Num(); ++Index)
	{
		FWalker& Walker = Walkers[Index];
		const float PlaceBefore = Walker.Ahead + Walker.Shift;
		Walker.Shift = FMath::FInterpConstantTo(Walker.Shift, Walker.WantedShift, DeltaTime, 34.0f);
		if (Index == RiderIndex && bRiderPassing)
		{
			Walker.Ahead = FMath::Min(Walker.Ahead + (bRiderStopped ? 0.0f : RiderSpeed * DeltaTime), RiderFrontAhead);
			Walker.Side = FMath::Lerp(RiderNearSide, RiderFarSide, FMath::SmoothStep(90.0f, 260.0f, Walker.Ahead));
		}
		// 제자리에 선 사람은 발을 옮기지 않는다.
		const float OwnDistance = WalkedDistance + Walker.Ahead + Walker.Shift - PlaceBefore;
		if (OwnDistance > UE_KINDA_SMALL_NUMBER)
		{
			PlaceWalker(Walker, OwnDistance);
		}
	}
}

void AMarchColumnActor::UpdateRopes(const FVector& PlayerFeet)
{
	using namespace MarchColumnSettings;

	if (!Ropes || RopeLinks.IsEmpty())
	{
		return;
	}

	FVector SlotLocation;
	FVector SlotDirection;
	FindPlayerSlot(SlotLocation, SlotDirection);
	const FTransform PlayerTransform(FRotator(0.0, SlotDirection.Rotation().Yaw, 0.0), PlayerFeet);
	auto FindKnot = [this, &PlayerTransform](int32 WalkerIndex, const FVector& Knot)
	{
		if (WalkerIndex == INDEX_NONE)
		{
			return PlayerTransform.TransformPosition(Knot);
		}
		const AStoryPersonActor* Person = Walkers[WalkerIndex].Person;
		if (!IsValid(Person))
		{
			return PlayerTransform.GetLocation();
		}
		const FVector OwnKnot = Person->GetSpeakerId() == TEXT("Soli") ? Knot * ChildScale : Knot;
		return Person->GetActorTransform().TransformPosition(OwnKnot);
	};

	const double GroundHeight = SlotLocation.Z + RopeThickness;
	int32 SegmentIndex = 0;
	for (const FRopeLink& Link : RopeLinks)
	{
		const FVector Start = FindKnot(Link.Front, WaistKnot);
		const FVector End = FindKnot(Link.Back, Wrists);
		FVector Previous = Start;
		for (int32 Step = 1; Step <= RopeSegments; ++Step, ++SegmentIndex)
		{
			const double Amount = static_cast<double>(Step) / RopeSegments;
			FVector Next = FMath::Lerp(Start, End, Amount);
			Next.Z = FMath::Max(Next.Z - 4.0 * Link.Sag * Amount * (1.0 - Amount), GroundHeight);
			const FVector Along = Next - Previous;
			const double SegmentLength = FMath::Max(Along.Size(), 0.1);
			// 원기둥은 높이와 지름이 모두 100cm이다. 마디가 벌어져 보이지 않게 조금 길게 놓는다.
			RopeTransforms[SegmentIndex] = FTransform(FRotationMatrix::MakeFromZ(Along).ToQuat(), (Previous + Next) * 0.5, FVector(RopeThickness * 0.01, RopeThickness * 0.01, (SegmentLength + RopeThickness * 0.5) * 0.01));
			Previous = Next;
		}
	}
	Ropes->BatchUpdateInstancesTransforms(0, RopeTransforms, true, true, true);
}
