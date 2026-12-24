#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TestimonyWidget.generated.h"

class UBorder;
class UTextBlock;

/** 말 걸기 안내, 증언 내용, 들은 사람 수를 보여 주는 화면 */
UCLASS()
class UTestimonyWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	void ShowPrompt(const FText& PromptText);
	void HidePrompt();

	void ShowLine(const FText& SpeakerName, const FText& SourceNote, const FText& LineText, const FText& HintText);
	void HideLine();

	void SetHeardCount(int32 HeardCount, int32 TotalCount);

protected:

	virtual void NativeOnInitialized() override;

private:

	UTextBlock* MakeText(int32 FontSize, const FLinearColor& TextColor, FName Typeface = TEXT("Regular"));

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HeardBlock;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> LinePanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SpeakerBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SourceBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LineBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintBlock;
};
