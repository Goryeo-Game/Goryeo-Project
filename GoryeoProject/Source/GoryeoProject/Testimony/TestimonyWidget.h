#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TestimonyWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UTextBlock;
class UVerticalBox;

/** 아직 이야기를 듣지 않은 사람과 그 머리 위 자리 */
struct FUnheardMark
{
	FName WitnessId;
	FVector Location = FVector::ZeroVector;
};

/** 고르는 화면의 한 줄 */
struct FTestimonyChoice
{
	FText Text;
	/** 오른쪽에 작게 붙는 설명 */
	FText Note;
	/** 이야기를 끝내는 줄인지 여부. 다른 줄과 조금 떼어 놓는다. */
	bool bLeave = false;
};

DECLARE_DELEGATE_OneParam(FOnTestimonyChoicePicked, int32 /*ChoiceIndex*/);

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

	/** 방금 들은 말 아래에 물어볼 말을 늘어놓고 고르게 한다. */
	void ShowChoices(const FText& SpeakerName, const FText& LeftNote, const FText& LastLine, const TArray<FTestimonyChoice>& Choices);
	void HideChoices();

	/** 키보드로 강조된 줄을 위아래로 옮긴다. */
	void MoveHighlight(int32 Step);

	/** 강조된 줄의 번호. 없으면 INDEX_NONE. */
	int32 GetHighlightedChoice() const { return HighlightedChoice; }

	/** 물어볼 말을 눌렀을 때 */
	FOnTestimonyChoicePicked OnChoicePicked;

	void SetHeardCount(int32 HeardCount, int32 TotalCount);

	/** 머리 위에 물음표를 띄울 사람들. 여기에 없는 사람의 물음표는 서서히 사라진다. */
	void SetUnheardMarks(const TArray<FUnheardMark>& NewMarks);

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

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

	/** 고르는 화면의 한 줄. 위젯은 ChoiceBox가 붙들고 있다. */
	struct FChoiceRow
	{
		UBorder* Background = nullptr;
		UTextBlock* KeyBlock = nullptr;
		UTextBlock* TextBlock = nullptr;
		bool bLeave = false;
	};

	FMarkView& FindOrAddMarkView(FName WitnessId);

	void AddChoiceRow(const FTestimonyChoice& Choice);

	FReply PickChoiceAt(const FPointerEvent& InMouseEvent);
	int32 FindChoiceAt(const FVector2D& ScreenPosition) const;
	void SetHighlightedChoice(int32 NewHighlightedChoice);

	UTextBlock* MakeText(int32 FontSize, const FLinearColor& TextColor, FName Typeface = TEXT("Regular"));

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> MarkLayer;

	TMap<FName, FMarkView> MarkViews;

	/** 고르는 동안 마우스 입력을 받는 투명한 막 */
	UPROPERTY(Transient)
	TObjectPtr<UBorder> ChoiceCover;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ChoiceBox;

	TArray<FChoiceRow> ChoiceRows;
	int32 HighlightedChoice = INDEX_NONE;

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
