#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "March/NorthMarch.h"
#include "Story/LowStance.h"
#include "MarchNorthActor.generated.h"

class AGoryeoProjectCharacter;
class AMarchColumnActor;
class APlayerController;
class AStoryPlaceActor;
class AWitnessActor;
class URecordBookComponent;
class URescueWidget;
class UStorySoundSubsystem;
class UTestimonyListenerComponent;

/** 에피소드 1-2의 첫 장면 「끌려가는 길」. 낮에는 줄에 묶여 걷고, 밤에는 옆 사람의 이름을 듣는다. */
UCLASS()
class AMarchNorthActor : public AActor
{
	GENERATED_BODY()

public:

	AMarchNorthActor();

	void Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, EMarchStage NewStage);

	/** 장소가 사라지기 전에 부른다. 만들어 둔 사람들은 다음 때에 다시 쓴다. */
	void Leave();

	/** 하루의 길을 다 걸었거나 눈을 붙였을 때 */
	FSimpleDelegate OnStageOver;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class ERiderEvent : uint8
	{
		None,
		Passing,
		/** 고개를 든 것을 보고 멈춰 섰다. */
		Stopped,
		Leaving,
		Over
	};

	enum class ESoliEvent : uint8
	{
		None,
		FallingBehind,
		/** 넘어진 아이를 기다리는 동안 줄이 멈춰 있다. */
		Fallen,
		Over
	};

	void BeginWalk();
	void BeginNight();
	void SpawnWitnesses();

	void UpdateWalk(float DeltaTime);
	void UpdateNight(float DeltaTime);
	/** 아침에 곱단의 말을 다 들을 때까지 줄은 떠나지 않는다. */
	bool IsWaitingForTalk() const;
	/** 묶인 줄이 닿는 만큼만 움직일 수 있다. 줄에서 앞뒤로 벗어난 거리를 돌려준다. */
	float KeepInLine(float ColumnSpeedNow);
	void UpdateLines(float DeltaTime);
	void UpdateRider(float DeltaTime);
	void UpdateSoli(float DeltaTime, float PlayerAhead);
	void UpdateHints();
	void UpdateSteps(float DeltaTime, float StepDistance);
	void UpdateBookNote();

	bool IsSpeaking() const { return SpeechTimeLeft > 0.0f; }
	void Say(const FMarchLine& Line);
	void SayEvent(FName EventName);
	void RefreshObjectives();
	int32 CountHeard() const;
	void FinishStage();

	bool IsLookingAt(const FVector& Target, double MaxDistance, double SmallestDot) const;
	APlayerController* GetPlayerController() const;
	UStorySoundSubsystem* GetSounds() const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> MarchPlace;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> MarchPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> MarchListener;

	UPROPERTY(Transient)
	TObjectPtr<URecordBookComponent> RecordBook;

	UPROPERTY(Transient)
	TObjectPtr<URescueWidget> GuideWidget;

	UPROPERTY(Transient)
	TObjectPtr<AMarchColumnActor> MarchColumn;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AWitnessActor>> Witnesses;

	EMarchStage Stage = EMarchStage::FirstDay;
	FLowStance LowStance;
	bool bRunning = false;
	bool bStageOver = false;

	/** 아직 하지 않은 말과 아직 지나치지 않은 물건 */
	TArray<FMarchLine> LinesLeft;
	TArray<FMarchHint> HintsLeft;
	float SpeechTimeLeft = 0.0f;

	float LegLength = 0.0f;
	float WalkedDistance = 0.0f;
	float SpeedScale = 0.0f;
	float StepSoundTimeLeft = 0.0f;
	/** 줄이 팽팽하게 당겨진 채로 끌려간 시간 */
	float TightSeconds = 0.0f;
	bool bRopeLineSaid = false;

	ERiderEvent RiderEvent = ERiderEvent::None;
	float RiderSeconds = 0.0f;
	/** 군사가 곁에 있는데 고개를 들고 있던 시간 */
	float ExposedSeconds = 0.0f;

	ESoliEvent SoliEvent = ESoliEvent::None;
	float SoliSeconds = 0.0f;
	float SlowSeconds = 0.0f;

	FVector SeatLocation = FVector::ZeroVector;
	float HeldSeconds = 0.0f;
	float CoughTimeLeft = 0.0f;
	int32 ShownHeardCount = INDEX_NONE;
	int32 JumpCountBefore = 1;
};
