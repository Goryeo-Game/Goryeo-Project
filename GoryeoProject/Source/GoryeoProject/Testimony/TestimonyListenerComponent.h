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

/** 앞에 있는 증언자를 찾고, E 키로 이야기를 듣게 해 준다. */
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

	bool IsListening() const { return CurrentWitness != nullptr; }

	/** 기록책을 펼친 동안에는 말을 걸 수 없게 한다. */
	void SetSuspended(bool bNewSuspended);

	/** 끝까지 들은 사람들. 기록책에서 고를 수 있는 사람이 된다. */
	const TSet<FName>& GetHeardWitnessIds() const { return HeardWitnessIds; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 말을 걸 수 있는 거리 (cm) */
	UPROPERTY(EditAnywhere, Category="Testimony", meta=(ClampMin="50"))
	float ListenDistance = 280.0f;

private:

	void OnInteract();
	void StartListening(AWitnessActor* Witness);
	void ShowCurrentLine();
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
	int32 LineIndex = 0;
	bool bSuspended = false;
};
