#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TestimonyWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UTextBlock;

/** 아직 이야기를 듣지 않은 사람과 그 머리 위 자리 */
struct FUnheardMark
{
	FName WitnessId;
	FVector Location = FVector::ZeroVector;
};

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

	/** 머리 위에 물음표를 띄울 사람들. 여기에 없는 사람의 물음표는 서서히 사라진다. */
	void SetUnheardMarks(const TArray<FUnheardMark>& NewMarks);

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	/** 화면에 떠 있는 물음표 하나. 위젯은 MarkLayer가 붙들고 있다. */
	struct FMarkView
	{
		UTextBlock* Block = nullptr;
		UCanvasPanelSlot* BlockSlot = nullptr;
		FVector Location = FVector::ZeroVector;
		float Alpha = 0.0f;
		bool bWanted = false;
	};

	FMarkView& FindOrAddMarkView(FName WitnessId);

	UTextBlock* MakeText(int32 FontSize, const FLinearColor& TextColor, FName Typeface = TEXT("Regular"));

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> MarkLayer;

	TMap<FName, FMarkView> MarkViews;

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
