#include "Yeori/FootprintTrailActor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "World/StoryPlaceActor.h"

namespace FootprintSettings
{
	constexpr int32 SlotCount = 420;
	constexpr double StepLength = 58.0;
	constexpr double FootSpread = 11.0;
	constexpr float RefreshSeconds = 0.2f;
}

AFootprintTrailActor::AFootprintTrailActor()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AFootprintTrailActor::Begin(const AStoryPlaceActor& Place, float NewSecondsToCover)
{
	SecondsToCover = FMath::Max(NewSecondsToCover, 1.0f);
	const UStaticMeshComponent* Pattern = Place.FindProp(TEXT("print"));
	if (!Pattern)
	{
		return;
	}
	Slots.Init(FTransform(FQuat::Identity, GetActorLocation() - FVector(0.0, 0.0, 900.0), FVector(0.01)), FootprintSettings::SlotCount);
	Ages.Init(-1.0f, FootprintSettings::SlotCount);
	Prints = NewObject<UInstancedStaticMeshComponent>(this);
	Prints->SetMobility(EComponentMobility::Movable);
	Prints->SetupAttachment(RootComponent);
	Prints->SetStaticMesh(Pattern->GetStaticMesh());
	Prints->SetMaterial(0, Pattern->GetMaterial(0));
	Prints->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Prints->SetCastShadow(false);
	Prints->RegisterComponent();
	AddInstanceComponent(Prints);
	Prints->AddInstances(Slots, false, true);
}

void AFootprintTrailActor::Step(int32 WalkerIndex, const FVector& Location, float Yaw)
{
	using namespace FootprintSettings;

	if (WalkerIndex < 0)
	{
		return;
	}
	if (Walkers.Num() <= WalkerIndex)
	{
		Walkers.SetNum(WalkerIndex + 1);
	}
	FWalkerStep& Walker = Walkers[WalkerIndex];
	if (Walker.bHasPrint && FVector::Dist2D(Walker.LastPrint, Location) < StepLength)
	{
		return;
	}
	Walker.bHasPrint = true;
	Walker.LastPrint = Location;
	Walker.bLeft = !Walker.bLeft;
	const FVector RightSide = FRotationMatrix(FRotator(0.0, Yaw, 0.0)).GetUnitAxis(EAxis::Y);
	AddPrint(Location + RightSide * (Walker.bLeft ? -FootSpread : FootSpread), Yaw + FMath::FRandRange(-9.0f, 9.0f));
}

void AFootprintTrailActor::AddPrint(const FVector& Location, float Yaw)
{
	if (!Prints)
	{
		return;
	}
	// 숲의 땅은 조금씩 오르내리므로 눈 위로 살짝 띄운다.
	Slots[NextSlot] = FTransform(FRotator(0.0, Yaw, 0.0), Location + FVector(0.0, 0.0, 2.5), FVector(1.25));
	Ages[NextSlot] = 0.0f;
	NextSlot = (NextSlot + 1) % Slots.Num();
}

void AFootprintTrailActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	RefreshTimeLeft -= DeltaTime;
	if (!Prints || RefreshTimeLeft > 0.0f)
	{
		return;
	}
	const float PassedSeconds = FootprintSettings::RefreshSeconds - RefreshTimeLeft;
	RefreshTimeLeft = FootprintSettings::RefreshSeconds;
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (Ages[Index] < 0.0f)
		{
			continue;
		}
		Ages[Index] += PassedSeconds;
		// 가장자리부터 눈이 차올라 작아지다가 사라진다.
		const float Left = 1.0f - Ages[Index] / SecondsToCover;
		Slots[Index].SetScale3D(FVector(FMath::Max(1.25f * FMath::Sqrt(FMath::Max(Left, 0.0f)), 0.01f)));
		if (Left <= 0.0f)
		{
			Ages[Index] = -1.0f;
		}
	}
	Prints->BatchUpdateInstancesTransforms(0, Slots, true, true, true);
}
