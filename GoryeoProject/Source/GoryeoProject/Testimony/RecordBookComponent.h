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
 * 이곳 사람들의 이야기를 모두 들으면 저절로 펼쳐지고, R로도 펼칠 수 있다.
 * 마우스로 고르며, 한 번 적으면 되돌릴 수 없다.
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

	void OpenBook();
	void CloseBook(bool bImmediately);
	void CollectEntries();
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

	/** 책을 펼쳤을 때 이곳에 있던 증언자들. 적은 뒤에는 바뀌지 않는다. */
	TArray<FWitnessTestimony> Entries;

	TMap<FName, ERecordChoice> Choices;

	TWeakObjectPtr<APlayerController> InputLockedController;

	bool bOpen = false;
	bool bSealed = false;
	bool bOpenedAutomatically = false;
};
