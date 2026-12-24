// Copyright Epic Games, Inc. All Rights Reserved.

#include "GoryeoProjectGameMode.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "Testimony/GaegyeongWitnesses.h"
#include "Testimony/WitnessActor.h"
#include "TimerManager.h"
#include "World/StoryPlaceActor.h"

AGoryeoProjectGameMode::AGoryeoProjectGameMode()
{
	// stub
}

void AGoryeoProjectGameMode::StartPlay()
{
	Super::StartPlay();

	// keep the screen dark while the alley is being built
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (bBuildStoryPlace && PlayerController && PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
	}

	// repeat until the player pawn exists
	GetWorldTimerManager().SetTimer(PrepareStoryTimer, this, &AGoryeoProjectGameMode::PrepareStory, 0.2f, true);
}

void AGoryeoProjectGameMode::PrepareStory()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PrepareStoryTimer);

	const bool bPlaceBuilt = bBuildStoryPlace && BuildStoryPlace(PlayerController, PlayerPawn);
	if (!bPlaceBuilt && bSpawnPrototypeWitnesses)
	{
		SpawnPrototypeWitnesses(PlayerPawn);
	}

	if (bBuildStoryPlace && PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, bPlaceBuilt ? 4.0f : 0.5f, FLinearColor::Black);
	}
}

bool AGoryeoProjectGameMode::BuildStoryPlace(APlayerController* PlayerController, APawn* PlayerPawn)
{
	UWorld* World = GetWorld();

	// far enough from the template level that none of it can be seen
	const FVector PlaceLocation(0.0, 60000.0, 0.0);
	AStoryPlaceActor* StoryPlace = World->SpawnActor<AStoryPlaceActor>(PlaceLocation, FRotator::ZeroRotator);
	if (!StoryPlace)
	{
		return false;
	}
	if (!StoryPlace->BuildPlace(StoryPlaceFile))
	{
		StoryPlace->Destroy();
		return false;
	}

	FTransform PlayerMark;
	if (StoryPlace->FindMark(TEXT("Player"), PlayerMark))
	{
		const FVector StandingLocation = PlayerMark.GetLocation() + FVector(0.0, 0.0, PlayerPawn->GetSimpleCollisionHalfHeight() + 3.0);
		PlayerPawn->SetActorLocationAndRotation(StandingLocation, PlayerMark.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
		PlayerController->SetControlRotation(PlayerMark.Rotator());
	}

	if (AGoryeoProjectCharacter* PlayerCharacter = Cast<AGoryeoProjectCharacter>(PlayerPawn))
	{
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = StoryWalkSpeed;
		// the template robot arms don't belong in 1010
		PlayerCharacter->GetFirstPersonMesh()->SetHiddenInGame(true);
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FWitnessTestimony& Testimony : GaegyeongWitnesses::GetNightOfDeparture())
	{
		FTransform WitnessMark;
		if (!StoryPlace->FindMark(Testimony.WitnessId.ToString(), WitnessMark))
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("No place for witness %s"), *Testimony.WitnessId.ToString());
			continue;
		}
		if (AWitnessActor* Witness = World->SpawnActor<AWitnessActor>(WitnessMark.GetLocation(), WitnessMark.Rotator(), SpawnParameters))
		{
			Witness->SetTestimony(Testimony);
			// the scene file already holds a figure standing here
			Witness->SetPlaceholderVisible(false);
		}
	}
	return true;
}

void AGoryeoProjectGameMode::SpawnPrototypeWitnesses(const APawn* PlayerPawn)
{
	UWorld* World = GetWorld();

	// witnesses placed by hand in the level take priority
	if (TActorIterator<AWitnessActor>(World))
	{
		return;
	}

	const TArray<FWitnessTestimony> Witnesses = GaegyeongWitnesses::GetNightOfDeparture();
	const FVector PlayerLocation = PlayerPawn->GetActorLocation();
	const float PlayerYaw = PlayerPawn->GetActorRotation().Yaw;
	const float StepDegrees = 30.0f;
	const float FirstDegrees = -StepDegrees * (Witnesses.Num() - 1) * 0.5f;
	const float SpawnDistance = 450.0f;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SpawnPrototypeWitnesses), false, PlayerPawn);

	for (int32 Index = 0; Index < Witnesses.Num(); ++Index)
	{
		const FVector Direction = FRotator(0.0f, PlayerYaw + FirstDegrees + StepDegrees * Index, 0.0f).Vector();
		FVector SpawnLocation = PlayerLocation + Direction * SpawnDistance;

		// stop in front of walls
		FHitResult WallHit;
		if (World->SweepSingleByChannel(WallHit, PlayerLocation, SpawnLocation, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(40.0f), QueryParams))
		{
			SpawnLocation = WallHit.Location;
		}

		// stand on the ground
		FHitResult GroundHit;
		if (World->LineTraceSingleByChannel(GroundHit, SpawnLocation, SpawnLocation - FVector(0.0f, 0.0f, 1000.0f), ECC_Visibility, QueryParams))
		{
			SpawnLocation = GroundHit.ImpactPoint;
		}

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AWitnessActor* Witness = World->SpawnActor<AWitnessActor>(SpawnLocation, (-Direction).Rotation(), SpawnParameters))
		{
			Witness->SetTestimony(Witnesses[Index]);
		}
	}

	UE_LOG(LogGoryeoProject, Log, TEXT("Spawned %d prototype witnesses"), Witnesses.Num());
}
