#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TestimonyListenerComponent.generated.h"

class APlayerController;
class AWitnessActor;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;
class UTestimonyWidget;
struct FWitnessTestimony;

/** 앞에 있는 증언자를 찾고, E 키로 이야기를 듣고, 물어볼 말을 고르게 해 준다. */
UCLASS(ClassGroup=(Goryeo), meta=(BlueprintSpawnableComponent))
class UTestimonyListenerComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UTestimonyListenerComponent();

	/** 캐릭터가 입력을 준비할 때 부른다. */
	void SetupListenerInput(UEnhancedInputComponent* InputComponent);

	/** 한 사람의 이야기를 끝까지 들었을 때 */
	FSimpleDelegate OnWitnessHeard;

	/** 말을 골랐을 때 대답보다 먼저 보여 줄 것이 있는지 묻는다. true를 돌려주면 ContinueAnswer를 부를 때까지 기다린다. */
	TDelegate<bool(FName /*AskId*/)> OnAskPicked;
	void ContinueAnswer();

	bool IsListening() const { return CurrentWitness != nullptr; }

	/** 기록책을 펼친 동안에는 말을 걸 수 없게 한다. */
	void SetSuspended(bool bNewSuspended);
	bool IsSuspended() const { return bSuspended; }

	/** 끝까지 들은 사람들. 기록책에서 고를 수 있는 사람이 된다. */
	const TSet<FName>& GetHeardWitnessIds() const { return HeardWitnessIds; }

	/** 지금까지 알게 된 것. 이야기를 들은 사람의 이름과 물어본 말의 이름이 들어 있다. */
	const TSet<FName>& GetKnowledge() const { return Knowledge; }

	/** 이야기 밖에서 겪은 일도 아는 것에 더한다. */
	void AddKnowledge(FName NewKnowledge) { Knowledge.Add(NewKnowledge); }

	/** 장면을 골라 중간부터 시작할 때, 앞에서 이미 이야기를 들은 것으로 한다. */
	void AddHeardWitness(FName WitnessId)
	{
		HeardWitnessIds.Add(WitnessId);
		Knowledge.Add(WitnessId);
	}

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 말을 걸 수 있는 거리 (cm) */
	UPROPERTY(EditAnywhere, Category="Testimony", meta=(ClampMin="50"))
	float ListenDistance = 280.0f;

private:

	void OnInteract();

	/** 듣는 동안 마우스를 눌렀을 때. 말을 거는 데에는 쓰지 않는다. */
	void OnAdvance();
	void OnNumberPressed(int32 ChoiceIndex);
	void OnHighlightMoved(int32 Step);
	void SkipToNextLine();
	void StartListening(AWitnessActor* Witness);
	void PlayLines(const TArray<FText>& NewLines, const FString& VoiceGroup, bool bNewFarewell);
	void ShowCurrentLine();
	void OnLinesFinished();

	/** 물어볼 말이 남아 있으면 고르게 하고, 없으면 헤어진다. */
	void OfferChoices();
	void OnChoicePicked(int32 ChoiceIndex);
	void SayFarewell();
	void SetChoosing(bool bNewChoosing);

	/** 이 사람에게 지금 고를 수 있는 말들의 번호 */
	TArray<int32> FindAvailableAsks(const FWitnessTestimony& Testimony) const;
	int32 CountAsksLeft(const FWitnessTestimony& Testimony) const;

	void StopListening(bool bHeardToEnd);

	AWitnessActor* FindWitnessInView() const;
	void RefreshPrompt();
	void RefreshHeardCount();
	void RefreshUnheardMarks();
	bool EnsureWidget();
	APlayerController* GetLocalController() const;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> AdvanceAction;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> NumberActions;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HighlightUpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HighlightDownAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> InteractContext;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyWidget> Widget;

	UPROPERTY(Transient)
	TObjectPtr<AWitnessActor> FocusedWitness;

	UPROPERTY(Transient)
	TObjectPtr<AWitnessActor> CurrentWitness;

	/** 이동을 막은 컨트롤러. 막은 만큼만 되돌리려고 기억해 둔다. */
	TWeakObjectPtr<APlayerController> MoveLockedController;

	TSet<FName> HeardWitnessIds;
	TSet<FName> Knowledge;

	/** 지금 듣고 있는 말의 묶음 */
	TArray<FText> CurrentLines;
	FString CurrentVoiceGroup;
	int32 LineIndex = 0;
	bool bSayingFarewell = false;
	/** 고른 말의 대답이 장면 뒤에 기다리고 있는지 */
	bool bAnswerWaiting = false;
	/** 이 말을 보여 준 때. 잘못 두 번 눌러 말을 놓치지 않게 한다. */
	double LineShownSeconds = 0.0;

	/** 고르는 화면에 늘어놓은 말들의 번호 */
	TArray<int32> OfferedAsks;
	bool bChoosing = false;
	/** 고르는 동안 마우스를 보여 준 컨트롤러 */
	TWeakObjectPtr<APlayerController> CursorController;
	bool bSuspended = false;
};
