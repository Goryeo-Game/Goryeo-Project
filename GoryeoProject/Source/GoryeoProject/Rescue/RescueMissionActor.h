#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "Story/LowStance.h"
#include "Rescue/GaegyeongRescue.h"
#include "RescueMissionActor.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class AStoryPersonActor;
class AStoryPlaceActor;
class UStaticMeshComponent;
class UStorySoundSubsystem;
class UAlleyStoryComponent;
class URecordBookComponent;
class UTestimonyListenerComponent;
class URescueWidget;

/**
 * 불타는 골목에서 할 일. 막힌 길을 치우고, 연기 속의 이웃을 찾아 큰길까지 데리고 나오고, 흩어진 글을 줍는다.
 * 숨이 다하면 죽는 대신 연기 밖에서 정신을 차리고, 그만큼 시간이 흐른다.
 */
UCLASS()
class ARescueMissionActor : public AActor
{
	GENERATED_BODY()

public:

	ARescueMissionActor();

	void Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter);

	/** 골목을 빠져나와 날이 밝기를 기다릴 때 */
	FSimpleDelegate OnMissionOver;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class ENeighborState : uint8
	{
		/** 이미 떠나서 이곳에 없다 */
		Absent,
		/** 이야기 장면을 마칠 때까지 제자리에 있다 */
		Waiting,
		Calling,
		Following,
		/** 문을 지나 큰길로 나가는 중 */
		Leaving,
		Safe,
		Lost
	};

	struct FNeighbor
	{
		FRescueNeighbor Info;
		TWeakObjectPtr<AStoryPersonActor> Person;
		ENeighborState State = ENeighborState::Absent;
		float CallTimeLeft = 0.0f;
		int32 CallCount = 0;
		/** 플레이어가 지나온 길에서 다음에 밟을 자리 */
		int32 TrailIndex = 0;
		/** 큰길로 나갈 때 문을 지났는지 여부 */
		bool bPassedGate = false;
	};

	/** 길을 막은 들보 하나 */
	struct FBeam
	{
		TWeakObjectPtr<UStaticMeshComponent> Component;
		FTransform Start;
		FTransform End;
		/** 0보다 작으면 아직 밀지 않았다. */
		float Progress = -1.0f;
	};

	struct FBarrier
	{
		TArray<FBeam> Beams;
		FVector Location = FVector::ZeroVector;
		int32 Group = 0;
		int32 MovedStages = 0;
		bool bCleared = false;
		/** 아직 떨어지지 않아 보이지 않는다. 창고 문을 막는 들보만 그렇다. */
		bool bWaiting = false;
		/** 위에서 떨어진 정도 (0~1) */
		float FallAmount = 1.0f;
	};

	enum class EActionKind : uint8
	{
		None,
		PushBeam,
		MeetNeighbor,
		FillBucket,
		PourWater,
		PickPaper,
		/** 이야기 장면의 일. Index는 EAlleyStoryAction이다. */
		Story,
		Leave,
		/** 골목을 빠져나온 뒤 날이 밝기를 기다린다 */
		WaitForMorning
	};

	/** 지금 눈앞에서 할 수 있는 일 */
	struct FAction
	{
		EActionKind Kind = EActionKind::None;
		int32 Index = INDEX_NONE;

		bool operator==(const FAction& Other) const { return Kind == Other.Kind && Index == Other.Index; }
	};

	void SetupBarriers();
	void SetupNeighbors();
	void SetupPapers();

	/** 창고지기가 뛰어든 뒤 창고 문으로 들보를 떨어뜨린다. */
	void BlockGranary();
	/** 이야기 장면을 마친 사람이 플레이어를 따라나선다. */
	void StartFollowing(FName NeighborId);
	/** 이야기 장면이 이어지는 동안의 키. 장면이 키를 쓰면 true */
	bool UpdateStoryKeys(bool bKeyDown, float DeltaTime);

	void UpdateBreath(float DeltaTime);
	void UpdateTrail();
	void UpdateBeams(float DeltaTime);
	void UpdateNeighbors(float DeltaTime);
	void UpdateBucket();
	void UpdateMarks();
	void UpdateGuide(float DeltaTime);
	void UpdateAction(float DeltaTime);
	void RefreshObjectives();

	/** 주운 글을 펼친다. 읽는 동안에는 불도, 숨도, 이웃의 시간도 흐르지 않는다. */
	void StartReading(int32 PaperIndex);
	void UpdateReading();
	void StopReading();

	void Collapse();
	void WakeUp();

	FAction FindAction() const;
	/** 플레이어가 가까이에서 바라보고 있으면 0에서 1 사이의 값, 아니면 음수 */
	double GetAttention(const FVector& Target, double MaxDistance) const;
	FText GetActionPrompt(const FAction& Action) const;
	void DoAction(const FAction& Action);
	void PushBeams(FBarrier& Barrier);
	void FinishMission();

	/** 이 사람이 어떻게 되었는지 아는 것에 더한다. 기록책과 다음 날 아침이 이것을 본다. */
	void Remember(const TCHAR* What, const FNeighbor& Neighbor) const;
	void Say(const FNeighbor& Neighbor, const FString& VoiceSuffix, const FText& Line);
	bool IsReachable(const FNeighbor& Neighbor) const;
	int32 CountNeighbors(ENeighborState State) const;
	APlayerController* GetController() const;
	UStorySoundSubsystem* GetSounds() const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> Place;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> Character;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> Listener;

	UPROPERTY(Transient)
	TObjectPtr<URecordBookComponent> RecordBook;

	UPROPERTY(Transient)
	TObjectPtr<URescueWidget> Widget;

	UPROPERTY()
	TObjectPtr<UAlleyStoryComponent> Story;

	TArray<FBarrier> Barriers;
	TArray<FNeighbor> Neighbors;
	TArray<FRescuePaper> Papers;
	TArray<bool> PaperTaken;

	/** 플레이어가 지나온 자리. 이웃은 이 길을 따라온다. */
	TArray<FVector> Trail;
	TSet<int32> BurningGroups;

	FVector WaterLocation = FVector::ZeroVector;
	FVector ExitLocation = FVector::ZeroVector;
	FTransform SafeTransform;

	/** 불이 번진 정도를 나타내는 시간. 쓰러지면 그만큼 더 흐른다. */
	float FireClock = 0.0f;
	float SpeechPauseLeft = 6.0f;
	float Breath = 1.0f;
	float CoughTimeLeft = 0.0f;
	int32 CoughIndex = 0;

	FLowStance LowStance;

	FAction HeldAction;
	float HeldSeconds = 0.0f;
	/** 한 번 누른 채로 다음 일까지 하지 않게 한다. */
	bool bWaitingForRelease = false;

	/** 처음에 찾아야 할 글의 생김새를 보여 줄 때까지 남은 시간 */
	float GuideDelay = 9.5f;
	bool bGuideShown = false;

	/** 불길에 막혀 물이 필요하다는 것을 알게 되었는지 */
	bool bKnowsWaterNeeded = false;
	bool bHasWater = false;
	bool bBucketTaken = false;
	bool bCollapsed = false;
	bool bReading = false;
	double ReadingStartSeconds = 0.0;
	bool bFinished = false;
	FTimerHandle WakeUpTimer;
};
