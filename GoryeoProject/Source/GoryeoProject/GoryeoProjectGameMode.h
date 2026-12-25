// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/TimerHandle.h"
#include "March/NorthMarch.h"
#include "GoryeoProjectGameMode.generated.h"

class APawn;
class APlayerController;
class ARescueMissionActor;
class ADepartureNightActor;
class AMarchNorthActor;
class AMorningAfterActor;
class APassingDaysActor;
class APrologueActor;
class AStoryPlaceActor;
class AWitnessActor;
struct FPassingDaysScene;
struct FWitnessTestimony;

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

	/** Shows how the war began before the first night */
	UPROPERTY(EditDefaultsOnly, Category="Story")
	bool bPlayPrologue = true;

	/** Scene file inside the SceneData folder */
	UPROPERTY(EditDefaultsOnly, Category="Story")
	FString StoryPlaceFile = TEXT("GaegyeongNight.scene");

	/** Scene file of the same alley three days later, when it is burning */
	UPROPERTY(EditDefaultsOnly, Category="Story")
	FString BurningPlaceFile = TEXT("GaegyeongFire.scene");

	/** Scene file of the alley on the morning after the fire */
	UPROPERTY(EditDefaultsOnly, Category="Story")
	FString MorningPlaceFile = TEXT("GaegyeongAfter.scene");

	/** Scene files of episode 1-2: the road north by day, and the camp by night */
	UPROPERTY(EditDefaultsOnly, Category="Story")
	FString MarchDayFile = TEXT("MarchDay.scene");

	UPROPERTY(EditDefaultsOnly, Category="Story")
	FString MarchNightFile = TEXT("MarchNight.scene");

	/** Lets the P key jump from scene to scene for testing. The story connects them on its own. */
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
	void OpenFirstPlace();

	/** Fades to black, then opens another scene file. */
	void TravelToPlace(const FString& PlaceFile, EMarchStage NewMarchStage = EMarchStage::FirstDay);
	void TravelToNextPlace();
	void FinishTravel();

	/** Writes the passing days on a dark screen and builds the next place behind it. */
	void PassDays(const FPassingDaysScene& DaysScene, const FString& PlaceFile);
	void OnDaysPassed();

	void OnNightOver(const FPassingDaysScene& DaysScene);
	void OnFireOver();
	void OnEpisodeOver();

	/** Episode 1-2, told in turns of walking by day and listening by night */
	const FString& GetMarchFile(EMarchStage Stage) const;
	void StartMarchStage(EMarchStage Stage);
	void BeginNextEpisode();
	void OnMarchStageOver();

	bool BuildStoryPlace(const FString& PlaceFile, APlayerController* PlayerController, APawn* PlayerPawn);
	void SpawnWitnesses(const AStoryPlaceActor& StoryPlace, const TArray<FWitnessTestimony>& Testimonies);
	void SpawnPrototypeWitnesses(const APawn* PlayerPawn);

	FTimerHandle PrepareStoryTimer;
	FTimerHandle TravelTimer;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> CurrentPlace;

	/** Ends the night at the far gate */
	UPROPERTY(Transient)
	TObjectPtr<ADepartureNightActor> DepartureNight;

	UPROPERTY(Transient)
	TObjectPtr<AMorningAfterActor> MorningAfter;

	/** Stays from the first day of the march to the last, so its people are built only once */
	UPROPERTY(Transient)
	TObjectPtr<AMarchNorthActor> MarchNorth;

	/** The dark screen between two places. It removes itself when the dark lifts. */
	UPROPERTY(Transient)
	TObjectPtr<APassingDaysActor> PassingDays;

	/** Covers the screen while the first place is built and removes itself afterwards */
	UPROPERTY(Transient)
	TObjectPtr<APrologueActor> Prologue;

	/** The tasks in the burning alley */
	UPROPERTY(Transient)
	TObjectPtr<ARescueMissionActor> RescueMission;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AWitnessActor>> PlaceWitnesses;

	FString CurrentPlaceFile;
	FString NextPlaceFile;

	/** Which part of the march the next march place is built for */
	EMarchStage MarchStage = EMarchStage::FirstDay;
	/** The last screen leads on to the next episode instead of the beginning */
	bool bNextEpisodeWaiting = false;
};



