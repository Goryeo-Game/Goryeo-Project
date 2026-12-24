#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Story/PassingDaysWidget.h"
#include "DepartureNightActor.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class AStoryPlaceActor;
class URescueWidget;
class UStorySoundSubsystem;
class UTestimonyListenerComponent;

/**
 * 임금이 떠나는 밤의 끝. 골목 끝의 문에서 행렬을 바라보며 밤을 마치고,
 * 검은 화면에 사흘의 글을 적은 뒤 불타는 골목으로 잇는다.
 */
UCLASS()
class ADepartureNightActor : public AActor
{
	GENERATED_BODY()

public:

	ADepartureNightActor();

	void Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, int32 NewWitnessCount);

	/** 밤이 끝나 화면이 어두워지기 시작했는지. 이때부터는 장소가 바뀌어도 이 액터가 남는다. */
	bool IsNightOver() const { return Stage != EStage::Alley; }

	/** 사흘이 다 지나 다음 장소를 세울 때. 화면은 어둠에 덮여 있다. */
	FSimpleDelegate OnDaysPassed;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class EStage : uint8
	{
		/** 골목에서 이야기를 듣는 동안 */
		Alley,
		/** 문에서 떠나는 행렬을 바라본다 */
		Watching,
		/** 어둠 속에서 하루가 시작되기를 기다린다 */
		Resting,
		Writing,
		/** 다 적은 글을 읽을 시간 */
		Reading,
		/** 다음 장소가 서고, 어둠이 걷힌다 */
		Opening
	};

	void UpdateAlley(float DeltaTime);
	void StartWatching();
	void UpdateWatching(float DeltaTime);
	void StartDay(int32 NewDayIndex);
	void UpdateWriting(float DeltaTime);
	void UpdateOpening(float DeltaTime);
	void EnterStage(EStage NewStage);

	TArray<FStoryDay> MakeDays() const;
	/** 넘기는 키를 방금 눌렀는지 */
	bool WasSkipPressed();
	void LockPlayer(bool bLock);
	APlayerController* GetPlayerController() const;
	UStorySoundSubsystem* GetSounds() const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> NightPlace;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> NightPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> NightListener;

	/** 할 일과 안내를 보여 주는 화면. 불타는 골목과 같은 것을 쓴다. */
	UPROPERTY(Transient)
	TObjectPtr<URescueWidget> GuideWidget;

	UPROPERTY(Transient)
	TObjectPtr<UPassingDaysWidget> DaysWidget;

	EStage Stage = EStage::Alley;
	float StageSeconds = 0.0f;

	FVector GateLocation = FVector::ZeroVector;
	int32 WitnessCount = 0;
	bool bGuideShown = false;
	float HeldSeconds = 0.0f;

	TArray<FStoryDay> Days;
	int32 DayIndex = 0;
	float WrittenLetters = 0.0f;
	/** 문장이 끝난 자리에서 쉬는 시간 */
	float PauseLeft = 0.0f;

	bool bPlayerLocked = false;
	bool bSkipKeyWasDown = false;
};
