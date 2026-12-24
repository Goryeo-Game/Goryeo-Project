// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Engine/TimerHandle.h"
#include "GoryeoProjectGameMode.generated.h"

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

protected:

	/** Places the Gaegyeong (episode 1-1) witnesses in front of the player when the level has none. Prototype only. */
	UPROPERTY(EditDefaultsOnly, Category="Prototype")
	bool bSpawnPrototypeWitnesses = true;

private:

	void SpawnPrototypeWitnesses();

	FTimerHandle SpawnWitnessesTimer;
};



