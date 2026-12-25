#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Story/PassingDaysActor.h"
#include "Story/SnowLesson.h"
#include "DepartureNightActor.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class AProcessionActor;
class AStoryPlaceActor;
class URescueWidget;
class UTestimonyListenerComponent;

/** 임금이 떠나는 밤의 끝. 골목 끝의 문에서 떠나는 행렬을 바라보며 밤을 마친다. */
UCLASS()
class ADepartureNightActor : public AActor
{
	GENERATED_BODY()

public:

	ADepartureNightActor();

	void Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, int32 NewWitnessCount);

	/** 밤이 끝나 행렬을 바라보기 시작할 때. 사흘의 글을 함께 건넨다. */
	TDelegate<void(const FPassingDaysScene&)> OnNightOver;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	void UpdateGuide(float DeltaTime);
	/** 돌이에게 글자를 가르칠 때 눈 위에 쓰는 장면을 시작한다. */
	bool OnAskPicked(FName AskId);
	void StartWatching();
	/** 천천히 행렬 쪽으로 고개를 돌린다. */
	void WatchProcession(float DeltaTime) const;

	TArray<FStoryDay> MakeDays() const;
	APlayerController* GetPlayerController() const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> NightPlace;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> NightPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> NightListener;

	/** 문밖의 큰길을 지나는 사람들 */
	UPROPERTY(Transient)
	TObjectPtr<AProcessionActor> Procession;

	/** 할 일과 안내를 보여 주는 화면. 불타는 골목과 같은 것을 쓴다. */
	UPROPERTY(Transient)
	TObjectPtr<URescueWidget> GuideWidget;

	FSnowLesson SnowLesson;

	bool bWatching = false;
	FVector GateLocation = FVector::ZeroVector;
	int32 WitnessCount = 0;
	bool bGuideShown = false;
	float HeldSeconds = 0.0f;
};
