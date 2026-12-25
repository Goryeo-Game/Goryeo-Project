#include "Story/ProcessionActor.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GoryeoProject.h"
#include "Sound/StorySoundSubsystem.h"
#include "World/StoryPersonActor.h"
#include "World/StoryPlaceActor.h"

namespace ProcessionSettings
{
	struct FPlacedWalker
	{
		const TCHAR* PersonId;
		float Back;
		float Side;
	};

	constexpr float WalkSpeed = 105.0f;
	/** 문 안에서 보이는 거리보다 넉넉하게 움직인다. (cm) */
	constexpr float MotionDistance = 6000.0f;
	constexpr float TorchCandela = 24.0f;
	constexpr float LanternCandela = 8.0f;
	/** 피란민 한 무리가 지나간 뒤 다음 무리가 나타날 때까지 */
	constexpr float ShortestTownWait = 6.0f;
	constexpr float LongestTownWait = 12.0f;

	constexpr float KingBack = 560.0f;

	/**
	 * 임금의 행렬. 금군 50여 명이 따랐다는 기록보다 적은 수만 보인다.
	 * 두 왕후가 함께 떠났다는 기록에 따라 가마 둘을 두었다. 차례와 차림은 지어낸 것이다.
	 */
	const FPlacedWalker Royal[] =
	{
		{ TEXT("Walk_GuardTorch"), 0.0f, -95.0f }, { TEXT("Walk_GuardTorch"), 30.0f, 100.0f },
		{ TEXT("Walk_Guard"), 120.0f, -120.0f }, { TEXT("Walk_Guard"), 140.0f, 85.0f },
		{ TEXT("Walk_RiderTorch"), 270.0f, -20.0f }, { TEXT("Walk_Guard"), 400.0f, 130.0f }, { TEXT("Walk_GuardTorch"), 470.0f, -130.0f },
		{ TEXT("Walk_King"), KingBack, 10.0f }, { TEXT("Walk_Guard"), 610.0f, 125.0f }, { TEXT("Walk_Rider"), 800.0f, 45.0f },
		{ TEXT("Walk_OfficialLamp"), 940.0f, -105.0f }, { TEXT("Walk_Official"), 960.0f, -20.0f },
		{ TEXT("Walk_Palanquin"), 1160.0f, 0.0f },
		{ TEXT("Walk_Bearer"), 1035.0f, -31.0f }, { TEXT("Walk_Bearer"), 1035.0f, 31.0f }, { TEXT("Walk_Bearer"), 1285.0f, -31.0f }, { TEXT("Walk_Bearer"), 1285.0f, 31.0f },
		{ TEXT("Walk_GuardTorch"), 1150.0f, -150.0f }, { TEXT("Walk_Maid"), 1190.0f, 125.0f },
		{ TEXT("Walk_Palanquin2"), 1540.0f, 0.0f },
		{ TEXT("Walk_Bearer"), 1415.0f, -31.0f }, { TEXT("Walk_Bearer"), 1415.0f, 31.0f }, { TEXT("Walk_Bearer"), 1665.0f, -31.0f }, { TEXT("Walk_Bearer"), 1665.0f, 31.0f },
		{ TEXT("Walk_Maid"), 1520.0f, 130.0f }, { TEXT("Walk_Maid"), 1620.0f, -120.0f },
		{ TEXT("Walk_Official"), 1790.0f, 40.0f }, { TEXT("Walk_Jige"), 1850.0f, -60.0f }, { TEXT("Walk_Sack"), 1930.0f, 55.0f },
		{ TEXT("Walk_Guard"), 2040.0f, -90.0f }, { TEXT("Walk_GuardTorch"), 2060.0f, 80.0f },
	};

	/** 짐을 지고 떠나는 골목 바깥 사람들. 두 사람이 함께 가거나 혼자 간다. */
	const TArray<TArray<FPlacedWalker>>& GetTownParties()
	{
		static const TArray<TArray<FPlacedWalker>> Parties =
		{
			{ { TEXT("Walk_WomanLoad"), 0.0f, -30.0f }, { TEXT("Walk_Child"), 35.0f, 35.0f } },
			{ { TEXT("Walk_TownLamp"), 0.0f, 40.0f }, { TEXT("Walk_WomanBaby"), 70.0f, -25.0f } },
			{ { TEXT("Walk_Jige"), 0.0f, -40.0f } },
			{ { TEXT("Walk_Elder"), 0.0f, 20.0f }, { TEXT("Walk_Grandma"), 45.0f, -45.0f } },
			{ { TEXT("Walk_Sack"), 0.0f, 30.0f } },
		};
		return Parties;
	}
}

AProcessionActor::AProcessionActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AProcessionActor::Begin(const AStoryPlaceActor& Place)
{
	using namespace ProcessionSettings;

	Road.Read(Place);
	if (Road.IsEmpty())
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No road for the procession"));
		return;
	}

	for (const FPlacedWalker& Walker : Royal)
	{
		AddWalker(RoyalParty, Walker.PersonId, Walker.Back, Walker.Side);
	}
	for (const TArray<FPlacedWalker>& Walkers : GetTownParties())
	{
		FParty& Party = TownParties.AddDefaulted_GetRef();
		for (const FPlacedWalker& Walker : Walkers)
		{
			AddWalker(Party, Walker.PersonId, Walker.Back, Walker.Side);
		}
	}
}

void AProcessionActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RoyalParty.Walkers.Reset();
	TownParties.Reset();
	Lamps.Reset();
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

void AProcessionActor::AddWalker(FParty& Party, const FString& PersonId, float Back, float Side)
{
	using namespace ProcessionSettings;

	const TObjectPtr<AStoryPersonActor>* Twin = People.FindByPredicate([&PersonId](const AStoryPersonActor* Other) { return Other->GetPersonId() == PersonId; });

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStoryPersonActor* Person = GetWorld()->SpawnActor<AStoryPersonActor>(GetActorLocation(), FRotator::ZeroRotator, SpawnParameters);
	if (!Person)
	{
		return;
	}
	Person->SetMotionDistance(MotionDistance);
	if (!Person->BuildPerson(PersonId, Twin ? Twin->Get() : nullptr))
	{
		Person->Destroy();
		return;
	}
	Person->SetRhythm(1.7f * People.Num());
	Person->SetActorHiddenInGame(true);
	People.Add(Person);

	FWalker& Walker = Party.Walkers.AddDefaulted_GetRef();
	Walker.Person = Person;
	Walker.Back = Back;
	Walker.Side = Side;

	FVector LampLocation;
	if (Person->FindLamp(LampLocation))
	{
		const bool bTorch = PersonId.EndsWith(TEXT("Torch"));
		Walker.Candela = bTorch ? TorchCandela : LanternCandela;
		UPointLightComponent* Lamp = NewObject<UPointLightComponent>(Person);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetupAttachment(Person->GetRootComponent());
		Lamp->SetRelativeLocation(LampLocation);
		Lamp->IntensityUnits = ELightUnits::Candelas;
		Lamp->Intensity = Walker.Candela;
		Lamp->LightColor = FLinearColor(1.0f, 0.50f, 0.19f).ToFColor(true);
		Lamp->AttenuationRadius = bTorch ? 1100.0f : 650.0f;
		Lamp->SourceRadius = 6.0f;
		Lamp->CastShadows = false;
		Lamp->VolumetricScatteringIntensity = 1.4f;
		Lamp->RegisterComponent();
		Person->AddInstanceComponent(Lamp);
		Lamps.Add(Lamp);
		Walker.Lamp = Lamp;
	}
}

void AProcessionActor::CallRoyalParty()
{
	if (bRoyalCalled || RoyalParty.Walkers.IsEmpty())
	{
		return;
	}
	bRoyalCalled = true;
	StartParty(RoyalParty);

	if (UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>())
	{
		// 눈길을 밟는 발소리와 말발굽 소리가 문 쪽에서 들려온다.
		FVector SoundLocation;
		FVector Direction;
		Road.FindPoint(Road.GetLength() * 0.5f, SoundLocation, Direction);
		SoundLocation += FVector(-Direction.Y, Direction.X, 0.0) * 450.0;
		Sounds->PlayEffect(TEXT("Procession"), 1.3f, &SoundLocation);
	}
}

float AProcessionActor::GetSecondsUntilKing() const
{
	const float KingDistance = RoyalParty.Head - ProcessionSettings::KingBack;
	return RoyalParty.bWalking ? FMath::Max(Road.GetLength() * 0.5f - KingDistance, 0.0f) / ProcessionSettings::WalkSpeed : 0.0f;
}

FVector AProcessionActor::GetWatchPoint() const
{
	if (Road.IsEmpty())
	{
		return GetActorLocation();
	}
	const float Middle = Road.GetLength() * 0.5f;
	const float KingDistance = RoyalParty.bWalking ? RoyalParty.Head - ProcessionSettings::KingBack : Middle;
	FVector WatchPoint;
	FVector Direction;
	Road.FindPoint(FMath::Clamp(KingDistance, Middle - 420.0f, Middle + 260.0f), WatchPoint, Direction);
	return WatchPoint + FVector(0.0, 0.0, 175.0);
}

void AProcessionActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (TownParties.IsEmpty())
	{
		return;
	}

	if (RoyalParty.bWalking)
	{
		MoveParty(RoyalParty, DeltaTime);
	}
	for (FParty& Party : TownParties)
	{
		if (Party.bWalking)
		{
			MoveParty(Party, DeltaTime);
		}
	}

	// 임금의 행렬이 지나는 동안에는 뒤따라 나서는 사람이 없다.
	if (RoyalParty.bWalking)
	{
		return;
	}
	TownWaitSeconds -= DeltaTime;
	FParty& NextParty = TownParties[NextTownParty];
	if (TownWaitSeconds <= 0.0f && !NextParty.bWalking)
	{
		StartParty(NextParty);
		NextTownParty = (NextTownParty + 1) % TownParties.Num();
		TownWaitSeconds = FMath::FRandRange(ProcessionSettings::ShortestTownWait, ProcessionSettings::LongestTownWait);
	}
}

void AProcessionActor::StartParty(FParty& Party)
{
	Party.bWalking = true;
	Party.Head = 0.0f;
}

void AProcessionActor::MoveParty(FParty& Party, float DeltaTime)
{
	const float WalkedDistance = ProcessionSettings::WalkSpeed * DeltaTime;
	Party.Head += WalkedDistance;

	const float Time = GetWorld()->GetTimeSeconds();
	bool bAnyoneLeft = false;
	for (const FWalker& Walker : Party.Walkers)
	{
		if (!IsValid(Walker.Person))
		{
			continue;
		}

		const float Distance = Party.Head - Walker.Back;
		const bool bOnRoad = Distance >= 0.0f && Distance <= Road.GetLength();
		bAnyoneLeft |= Distance <= Road.GetLength();
		if (Walker.Person->IsHidden() == bOnRoad)
		{
			Walker.Person->SetActorHiddenInGame(!bOnRoad);
		}
		if (!bOnRoad)
		{
			continue;
		}

		FVector RoadPoint;
		FVector Direction;
		Road.FindPoint(Distance, RoadPoint, Direction);
		const FVector RightSide(-Direction.Y, Direction.X, 0.0);
		Walker.Person->WalkAt(RoadPoint + RightSide * Walker.Side, static_cast<float>(Direction.Rotation().Yaw), WalkedDistance);
		if (Walker.Lamp)
		{
			const float Flicker = FMath::PerlinNoise1D(Time * 6.0f + Walker.Back * 0.37f);
			Walker.Lamp->SetIntensity(Walker.Candela * (1.0f + 0.35f * Flicker));
		}
	}
	Party.bWalking = bAnyoneLeft;
}
