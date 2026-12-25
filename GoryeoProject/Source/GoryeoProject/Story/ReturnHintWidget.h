#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ReturnHintWidget.generated.h"

class UProgressBar;

/** 키를 누르고 있는 동안, 시작 화면으로 돌아간다고 알리는 띠 */
UCLASS()
class UReturnHintWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	/** 누르고 있은 만큼 (0~1) 막대가 찬다. */
	void SetHeldAmount(float NewAmount);

protected:

	virtual void NativeOnInitialized() override;

private:

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HeldBar;
};
