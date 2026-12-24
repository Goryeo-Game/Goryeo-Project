#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Rescue/GaegyeongRescue.h"
#include "AlleyStoryComponent.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class AStoryPersonActor;
class AStoryPlaceActor;
class UStaticMeshComponent;
class UStorySoundSubsystem;
class UTestimonyListenerComponent;
class URescueWidget;
struct FRescueMark;

/** 이야기에서 플레이어가 하는 일 */
enum class EAlleyStoryAction : uint8
{
	TalkToGrandmother,
	WriteOnGate,
	HoldKeeper
};

/** 지금 할 수 있는 일과 그것이 있는 자리 */
struct FAlleyStoryTarget
{
	EAlleyStoryAction Action = EAlleyStoryAction::TalkToGrandmother;
	FVector Location = FVector::ZeroVector;
	double MaxDistance = 230.0;
};

/** 불타는 골목의 이야기 장면. 할머니의 대문과 돌이, 창고지기와 장부를 맡는다. */
UCLASS()
class UAlleyStoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UAlleyStoryComponent();

	void Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, UTestimonyListenerComponent* NewListener, URescueWidget* NewWidget);

	/** bCanStart가 거짓이면 새 장면을 시작하지 않고, bQuiet이 거짓이면 먼저 말을 꺼내지 않는다. */
	void UpdateStory(float DeltaTime, bool bCanStart, bool bQuiet);

	/** 장면이 이어지는 동안에는 불도, 숨도, 이웃의 시간도 흐르지 않는다. */
	bool IsHoldingTime() const { return bHoldingTime; }

	/** 장면 속의 말이나 움직임이 차례로 이어지는 중 */
	bool IsPlayingScene() const { return !Beats.IsEmpty(); }

	/** 이야기 속의 말이 아직 화면에 있는지 */
	bool IsTalking() const { return LineTimeLeft > 0.0f; }

	/** 지금 말을 넘길 수 있는지. 말이 막 시작되었을 때에는 넘기지 않는다. */
	bool CanSkipLine() const;

	/** 지금 말을 넘긴다. 움직임은 끝까지 기다린다. */
	void SkipLine();

	/** 다가가서 할 수 있는 일. 대문에 쓰는 일은 장면 안에서 이어지므로 들어 있지 않다. */
	void AddTargets(TArray<FAlleyStoryTarget>& OutTargets) const;
	FText GetPrompt(EAlleyStoryAction Action) const;
	void Act(EAlleyStoryAction Action);

	/** 누르고 있는 동안 부른다. 다 쓰면 true */
	bool WriteOnGate(float DeltaTime);
	float GetWrittenAmount() const;

	void AddMarks(TArray<FRescueMark>& OutMarks) const;

	bool IsGateSceneDone() const { return GateState == EGateState::Done; }
	bool HasKeeperRunIn() const { return KeeperState != EKeeperState::Outside; }
	bool IsKeeperSceneDone() const { return KeeperState == EKeeperState::Done; }

	/** 창고 문을 막은 들보를 다 치웠을 때 알려 준다. */
	void OpenGranary() { bGranaryOpen = true; }

	/** 창고지기가 뛰어든 뒤 들보가 떨어질 때 */
	FSimpleDelegate OnGranaryBlocked;

	/** 이 사람이 이제 플레이어를 따라나선다. */
	TDelegate<void(FName)> OnReadyToFollow;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class EGateState : uint8
	{
		Waiting,
		Talking,
		Writing,
		Printing,
		Done
	};

	enum class EKeeperState : uint8
	{
		Outside,
		RunningIn,
		/** 들보에 막힌 창고 안에서 장부를 찾는 중 */
		Trapped,
		Talking,
		Done
	};

	/** 장면을 이루는 한 토막. 말, 움직임, 멈춤 가운데 하나이거나 말하면서 움직인다. */
	struct FBeat
	{
		FName LineId;
		/** 말이 없는 토막이 이어지는 시간 */
		float Seconds = 0.0f;
		TFunction<void()> OnStart;
		/** 틱마다 부르고, 다 움직이면 true를 돌려준다. */
		TFunction<bool(float)> Move;
	};

	void PlayScene(TArray<FBeat>&& NewBeats, TFunction<void()>&& NewOnSceneDone);
	void UpdateScene(float DeltaTime);

	void StartGateTalk();
	void StartWriting();
	void FinishWriting();
	void StartKeeperRun();
	void StartKeeperTalk();
	void UpdateGate(bool bQuiet);
	void UpdateKeeper(float DeltaTime, bool bCanStart, bool bQuiet);
	void UpdateChild(float DeltaTime);
	void UpdateView(float DeltaTime);
	void UpdateGust(float DeltaTime);

	/** 말 한 마디를 들려주고 걸리는 시간을 돌려준다. 이름을 주면 그 이름으로 보인다. */
	float Say(FName LineId, const FText& ShownName = FText::GetEmpty());

	/** 자리들을 차례로 걸은 뒤 바라볼 곳으로 몸을 돌리는 움직임 */
	TFunction<bool(float)> WalkPath(AStoryPersonActor* Person, TArray<FVector> Points, float Speed, const FVector& FinalLook);
	static TFunction<bool(float)> Face(AStoryPersonActor* Person, const FVector& Target);

	/** 장면이 이어지는 동안 플레이어를 세워 둔다. 고개는 돌릴 수 있다. */
	void HoldPlayer(bool bHold);
	void LookToward(const FVector& Target, float Seconds);
	void FadeView(bool bToBlack, float Seconds) const;

	bool Knows(const TCHAR* Knowledge) const;
	FVector GetMark(const TCHAR* MarkName) const;
	FVector GetPlayerLocation() const;
	APlayerController* GetPlayerController() const;
	UStorySoundSubsystem* GetSounds() const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> StoryPlace;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> StoryPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> StoryListener;

	UPROPERTY(Transient)
	TObjectPtr<URescueWidget> StoryWidget;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPersonActor> Grandmother;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPersonActor> Child;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPersonActor> Keeper;

	TMap<FName, FStoryLine> Lines;

	EGateState GateState = EGateState::Waiting;
	EKeeperState KeeperState = EKeeperState::Outside;

	TArray<FBeat> Beats;
	TFunction<void()> OnSceneDone;
	int32 BeatIndex = 0;
	bool bBeatStarted = false;
	float BeatSeconds = 0.0f;
	float BeatLength = 0.0f;

	/** 대문에 쓰는 글자. 쓰는 차례대로 들어 있다. */
	TArray<TWeakObjectPtr<UStaticMeshComponent>> GateLetters;
	float WrittenLetters = 0.0f;
	int32 ShownLetters = 0;

	float LineTimeLeft = 0.0f;
	bool bHoldingTime = false;
	bool bChildSpoke = false;
	bool bGranaryOpen = false;
	float KeeperCallTimeLeft = 2.5f;
	int32 KeeperCallCount = 0;

	FVector ViewTarget = FVector::ZeroVector;
	float ViewTimeLeft = 0.0f;

	/** 골목을 훑고 지나가는 짙은 연기 (0~1) */
	float Gust = 0.0f;
	float WantedGust = 0.0f;
};
