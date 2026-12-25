#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Story/PassingDaysWidget.h"
#include "PassingDaysActor.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class UStorySoundSubsystem;
class UTestimonyListenerComponent;

/** 검은 화면에 글을 적는 장면 하나 */
struct FPassingDaysScene
{
	TArray<FStoryDay> Days;
	/** 어두워지기 시작할 때까지, 그리고 다 어두워질 때까지 걸리는 시간 */
	float CoverDelay = 0.0f;
	float CoverSeconds = 1.6f;
	float SecondsPerLetter = 0.115f;
	/** 참이면 글을 다 적은 뒤 어둠이 걷히지 않고, 키를 누를 때까지 기다린다. */
	bool bEnding = false;
	/** 마지막 화면에서 키를 기다리는 동안과 누른 뒤에 보이는 안내. 비어 있으면 처음으로 돌아간다고 알린다. */
	FText EndingHint;
	FText ReturningHint;
};

/** 검은 화면에 날이 지나는 글을 적고, 그 뒤에서 다음 장소를 세운 다음 어둠을 걷는다. */
UCLASS()
class APassingDaysActor : public AActor
{
	GENERATED_BODY()

public:

	APassingDaysActor();

	void Begin(AGoryeoProjectCharacter* NewCharacter, const FPassingDaysScene& NewScene);

	/** 글을 다 적었을 때. 화면은 아직 어둠에 덮여 있다. 마지막 화면에서는 키를 누른 뒤에 부른다. */
	FSimpleDelegate OnDaysPassed;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class EStage : uint8
	{
		Covering,
		/** 어둠 속에서 하루가 시작되기를 기다린다 */
		Resting,
		Writing,
		/** 다 적은 글을 읽을 시간 */
		Reading,
		/** 다음 장소가 서고, 어둠이 걷힌다 */
		Opening,
		/** 마지막 화면에서 키를 눌러 돌아가는 중 */
		Returning,
		Finished
	};

	void UpdateCovering();
	void StartDay(int32 NewDayIndex);
	void UpdateWriting(float DeltaTime);
	void UpdateReading();
	void UpdateOpening(float DeltaTime);
	void EnterStage(EStage NewStage);

	/** 넘기는 키를 방금 눌렀는지. 키마다 따로 살펴, 마우스 버튼이 눌린 채로 남아 있어도 다른 키를 알아본다. */
	bool WasSkipPressed() const;
	/** 누르고 있는 동안에는 시간이 빨리 흐른다. */
	float GetHurry();
	void LockPlayer(bool bLock);
	APlayerController* GetPlayerController() const;
	UStorySoundSubsystem* GetSounds() const;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> StoryPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> StoryListener;

	UPROPERTY(Transient)
	TObjectPtr<UPassingDaysWidget> DaysWidget;

	FPassingDaysScene DaysScene;
	EStage Stage = EStage::Covering;
	float StageSeconds = 0.0f;
	int32 DayIndex = 0;
	float WrittenLetters = 0.0f;
	/** 문장이 끝난 자리에서 쉬는 시간 */
	float PauseLeft = 0.0f;
	bool bPlayerLocked = false;
	/** 앞 장면에서 누르고 있던 키를 뗀 뒤에야 빨라진다. */
	bool bMayHurry = false;
};
