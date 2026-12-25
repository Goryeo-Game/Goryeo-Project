#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Testimony/WitnessTypes.h"
#include "RecordBookComponent.generated.h"

class APlayerController;
class UEnhancedInputComponent;
class UInputAction;
class UInputMappingContext;
class URecordBookWidget;
class UTestimonyListenerComponent;

/**
 * 기록책. 종이가 모자라 들은 이야기를 모두 남길 수는 없다.
 * R로 펼쳐 만난 사람들을 볼 수 있고, 적을 때가 되면 남길 사람을 마우스로 고른다.
 * 한 번 적으면 되돌릴 수 없다.
 */
UCLASS(ClassGroup=(Goryeo), meta=(BlueprintSpawnableComponent))
class URecordBookComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	/** 캐릭터가 입력을 준비할 때 부른다. */
	void SetupBookInput(UEnhancedInputComponent* InputComponent, UTestimonyListenerComponent* InListener);

	bool IsOpen() const { return bOpen; }

	/** 더는 고칠 수 없게 적었는지 여부 */
	bool IsSealed() const { return bSealed; }

	/** 이곳의 일이 끝나, 이제부터 남길 사람을 고를 수 있다. */
	void AllowWriting() { bMayWrite = true; }

	/** 책을 꺼낼 수 없는 곳에서는 펼치지 못하게 한다. */
	void SetLocked(bool bNewLocked) { bLocked = bNewLocked; }

	/** 고를 사람이 있는지. 아무도 만나지 않았다면 적을 것도 없다. */
	bool HasPeople() const { return !MetWitnesses.IsEmpty(); }

	/** 장면을 골라 중간부터 시작할 때, 앞에서 만난 사람들을 알려 준다. */
	void SetMetWitnesses(const TArray<FWitnessTestimony>& NewWitnesses) { MetWitnesses = NewWitnesses; }

	void OpenBook();

	ERecordChoice GetChoice(FName WitnessId) const;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 종이 수. 한 사람의 이야기에 한 장이 든다. */
	UPROPERTY(EditAnywhere, Category="Record", meta=(ClampMin="1"))
	int32 PaperCount = 2;

private:

	void OnToggleBook();
	void OnPersonPicked(int32 EntryIndex);
	void OnMethodPicked(int32 EntryIndex, ERecordChoice Method);
	void OnConfirm();
	void OnWitnessHeard();

	/** 이 장소에 있는 사람들을 기억해 둔다. 장소가 바뀐 뒤에도 고를 수 있어야 한다. */
	void RememberWitnesses();
	void CloseBook(bool bImmediately);
	void CollectEntries();
	/** 불타는 골목에서 만난 사람들과 주운 글을 화면에 건넨다. */
	void ShowKeepsakes();
	void OnPaperTouched();
	void ShowChoosingPage();
	void ShowSealedPage();

	int32 GetPaperLeft() const;
	bool HasHeard(const FWitnessTestimony& Testimony) const;
	APlayerController* GetLocalController() const;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> BookContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ToggleAction;

	UPROPERTY(Transient)
	TObjectPtr<URecordBookWidget> Widget;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> Listener;

	/** 만난 곳에 있던 증언자들 */
	TArray<FWitnessTestimony> MetWitnesses;

	/** 아는 것에 맞춰 글을 다듬은 증언자들. 적은 뒤에는 바뀌지 않는다. */
	TArray<FWitnessTestimony> Entries;

	TMap<FName, ERecordChoice> Choices;

	TWeakObjectPtr<APlayerController> InputLockedController;

	bool bOpen = false;
	bool bSealed = false;
	bool bMayWrite = false;
	bool bLocked = false;
};
