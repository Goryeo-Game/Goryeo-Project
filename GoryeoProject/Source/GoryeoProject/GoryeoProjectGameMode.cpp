// Copyright Epic Games, Inc. All Rights Reserved.

#include "GoryeoProjectGameMode.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "Testimony/GaegyeongWitnesses.h"
#include "Testimony/WitnessActor.h"
#include "TimerManager.h"

AGoryeoProjectGameMode::AGoryeoProjectGameMode()
{
	// stub
}

void AGoryeoProjectGameMode::StartPlay()
{
	Super::StartPlay();

	if (bSpawnPrototypeWitnesses)
	{
		// repeat until the player pawn exists
		GetWorldTimerManager().SetTimer(SpawnWitnessesTimer, this, &AGoryeoProjectGameMode::SpawnPrototypeWitnesses, 0.2f, true);
	}
}

void AGoryeoProjectGameMode::SpawnPrototypeWitnesses()
{
	UWorld* World = GetWorld();
	const APlayerController* PlayerController = World->GetFirstPlayerController();
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(SpawnWitnessesTimer);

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
