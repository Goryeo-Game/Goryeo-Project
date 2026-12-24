// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/TimerHandle.h"
#include "GoryeoProjectGameMode.generated.h"

class APawn;
class APlayerController;
class ARescueMissionActor;
class AStoryPlaceActor;
class AWitnessActor;

/**
 *  Simple GameMode for a first person game
 */
UCLASS(abstract)
class AGoryeoProjectGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGoryeoProjectGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:

	/** Builds the episode 1-1 alley and puts the player and the witnesses in it. */
	UPROPERTY(EditDefaultsOnly, Category="Story")
	bool bBuildStoryPlace = true;

	/** Scene file inside the SceneData folder */
	UPROPERTY(EditDefaultsOnly, Category="Story")
	FString StoryPlaceFile = TEXT("GaegyeongNight.scene");

	/** Scene file of the same alley three days later, when it is burning */
	UPROPERTY(EditDefaultsOnly, Category="Story")
	FString BurningPlaceFile = TEXT("GaegyeongFire.scene");

	/** Lets the P key switch between the two scenes. Only until the story connects them. */
	UPROPERTY(EditDefaultsOnly, Category="Prototype")
	bool bAllowPlaceSwitchKey = true;

	/** Walking speed in the alley (cm/s) */
	UPROPERTY(EditDefaultsOnly, Category="Story", meta=(ClampMin="50"))
	float StoryWalkSpeed = 330.0f;

	/** Places the witnesses in front of the player when the alley can't be built. Prototype only. */
	UPROPERTY(EditDefaultsOnly, Category="Prototype")
	bool bSpawnPrototypeWitnesses = true;

private:

	/** Waits for the player pawn, then sets up the story place or the prototype line-up. */
	void PrepareStory();

	/** Fades to black, then opens another scene file. */
	void TravelToPlace(const FString& PlaceFile);
	void FinishTravel();

	bool BuildStoryPlace(const FString& PlaceFile, APlayerController* PlayerController, APawn* PlayerPawn);
	void SpawnWitnesses(const AStoryPlaceActor& StoryPlace);
	void SpawnPrototypeWitnesses(const APawn* PlayerPawn);

	FTimerHandle PrepareStoryTimer;
	FTimerHandle TravelTimer;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> CurrentPlace;

	/** The tasks in the burning alley */
	UPROPERTY(Transient)
	TObjectPtr<ARescueMissionActor> RescueMission;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AWitnessActor>> PlaceWitnesses;

	FString CurrentPlaceFile;
	FString NextPlaceFile;
};



