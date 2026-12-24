#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Story/LowStance.h"
#include "MorningAfterActor.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class AStoryPlaceActor;
class URecordBookComponent;
class URescueWidget;
class UTestimonyListenerComponent;

/** 불이 꺼진 뒤의 골목. 남은 사람들을 다시 만나고, 대문의 글자를 발견하고, 책에 두 사람을 남긴다. */
UCLASS()
class AMorningAfterActor : public AActor
{
	GENERATED_BODY()

public:

	AMorningAfterActor();

	void Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter);

	/** 책에 두 사람을 남기고 골목을 나설 때 */
	FSimpleDelegate OnEpisodeOver;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	/** 그날 밤에 물은 것과 가르친 글자에 맞춰 대문의 글을 보인다. */
	void PrepareGate();
	/** 구하지 못한 이웃은 이곳에 없다. */
	void HideMissingPeople();

	void UpdateLetters(float DeltaTime);
	void UpdateGuide(float DeltaTime);
	void RefreshObjectives();

	bool Knows(const FString& Knowledge) const;
	/** 가까이에서 바라보고 있는지 */
	bool IsLookingAt(const FVector& Target, double MaxDistance, double SmallestDot) const;
	APlayerController* GetPlayerController() const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> MorningPlace;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> MorningPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> MorningListener;

	UPROPERTY(Transient)
	TObjectPtr<URecordBookComponent> RecordBook;

	UPROPERTY(Transient)
	TObjectPtr<URescueWidget> GuideWidget;

	FLowStance LowStance;
	FVector GateLocation = FVector::ZeroVector;
	FVector LettersLocation = FVector::ZeroVector;
	bool bHasLetters = false;
	/** 글자를 가까이에서 바라본 시간 */
	float LookedSeconds = 0.0f;
	bool bLettersFound = false;

	bool bKeeperMet = false;
	bool bSealedNoted = false;
	float HeldSeconds = 0.0f;
	bool bLeaving = false;
};
