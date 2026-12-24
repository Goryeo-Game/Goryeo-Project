#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PassingDaysWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UTextBlock;
class UVerticalBox;

/** 하루에 적은 글 */
struct FStoryDay
{
	FText DayName;
	/** 한 줄씩 나누어 쓴다. */
	TArray<FText> Rows;
};

/** 검은 화면에 기록자의 글이 하루씩 적히는 장면 */
UCLASS()
class UPassingDaysWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	void SetDays(const TArray<FStoryDay>& NewDays);

	/** 화면을 덮은 어둠의 짙기 (0~1) */
	void SetCover(float CoverAmount);

	/** 글 전체가 또렷한 정도 (0~1) */
	void SetTextAmount(float TextAmount);

	/** 이 날의 글을 앞에서부터 LetterCount만큼 보여 준다. 소수는 막 번지는 글자다. */
	void ShowLetters(int32 DayIndex, float LetterCount);

	/** 지난날의 글은 흐려진다. */
	void SetCurrentDay(int32 DayIndex);

	/** 비어 있으면 안내를 감춘다. */
	void SetHint(const FText& NewHint);

	/** 지난날의 글도 흐려지지 않게 한다. */
	void SetAllDaysClear(bool bNewClear) { bAllDaysClear = bNewClear; }

	int32 GetLetterCount(int32 DayIndex) const;

	/** 이 글자 뒤에서 쉬는지. 문장이 끝나는 자리다. */
	bool IsSentenceEnd(int32 DayIndex, int32 LetterIndex) const;

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	/** 하루치 위젯. WidgetTree가 붙들고 있다. */
	struct FDayView
	{
		UVerticalBox* Area = nullptr;
		UTextBlock* NameBlock = nullptr;
		TArray<UTextBlock*> Letters;
		float Opacity = 0.0f;
	};

	void AddRow(FDayView& View, const FString& RowText);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Cover;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> DayBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintBlock;

	TArray<FDayView> DayViews;
	int32 CurrentDay = INDEX_NONE;
	bool bAllDaysClear = false;
};
