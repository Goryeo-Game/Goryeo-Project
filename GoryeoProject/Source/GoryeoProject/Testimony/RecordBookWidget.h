#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Testimony/WitnessTypes.h"
#include "RecordBookWidget.generated.h"

class UCanvasPanel;
class UHorizontalBox;
class UImage;
class UScaleBox;
class UTextBlock;
class UVerticalBox;
class UWidget;

/** 선택 화면에 서 있는 한 사람의 상태 */
struct FRecordPersonView
{
	FWitnessTestimony Testimony;
	bool bHeard = false;
	ERecordChoice Choice = ERecordChoice::None;
};

DECLARE_DELEGATE_OneParam(FOnRecordPersonPicked, int32 /*PersonIndex*/);
DECLARE_DELEGATE_TwoParams(FOnRecordMethodPicked, int32 /*PersonIndex*/, ERecordChoice /*Method*/);

/**
 * 기록책 화면. 화면이 어두워지면서 만난 사람들이 나란히 서고, 마우스로 고른다.
 * 무엇을 적을 수 있는지는 URecordBookComponent가 정하고, 여기서는 보여 주고 알려 주기만 한다.
 */
UCLASS()
class URecordBookWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	/** 사람을 눌렀을 때 */
	FOnRecordPersonPicked OnPersonPicked;

	/** 위험한 진실을 적는 방법을 눌렀을 때 */
	FOnRecordMethodPicked OnMethodPicked;

	/** '책에 적기'를 눌렀을 때 */
	FSimpleDelegate OnConfirmPicked;

	/** '돌아가기'나 '책을 덮는다'를 눌렀을 때 */
	FSimpleDelegate OnBackPicked;

	/** 화면을 띄우고 서서히 어두워지게 한다. */
	void FadeIn();

	/** 서서히 밝아진 뒤 화면에서 사라진다. */
	void FadeOut();

	/** 기다리지 않고 바로 없앤다. */
	void RemoveNow();

	/** 사람을 고르는 장면. 아직 적을 때가 아니면 둘러보기만 한다. */
	void ShowPeople(const TArray<FRecordPersonView>& NewPeople, int32 PaperLeft, bool bNewMayWrite);

	/** 책에 남은 글을 보여 주는 장면. 고르는 장면이 보이고 있었다면 서서히 바뀐다. */
	void ShowSealedPage(const TArray<FText>& WrittenRecords, int32 BlankCount);

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:

	/** 한 사람이 차지하는 세로 칸. 위젯들은 WidgetTree가 붙들고 있다. */
	struct FPersonColumn
	{
		UWidget* Area = nullptr;
		UImage* Portrait = nullptr;
		/** 사진이 없는 사람은 단순한 도형으로 보인다. */
		UImage* Head = nullptr;
		UImage* Body = nullptr;
		UTextBlock* NameBlock = nullptr;
		UTextBlock* StateBlock = nullptr;
		UTextBlock* PlainBlock = nullptr;
		UTextBlock* MaskedBlock = nullptr;
	};

	UTextBlock* MakeText(int32 FontSize, const FLinearColor& TextColor, FName Typeface = TEXT("Regular"));
	void BuildPeopleScene(UCanvasPanel* RootCanvas);
	void BuildSealedScene(UCanvasPanel* RootCanvas);
	void AddPageGlyph(const FString& Glyph, const FVector2D& Center, float FontSize);
	void AddPageEntryMark(int32 ColumnIndex, float Opacity);
	int32 WriteVertically(const FString& SourceText, int32 FirstColumn, double FirstCell, float FontSize, double CellHeight);
	void BuildColumns();
	void AddFigure(FPersonColumn& Column, UVerticalBox* ColumnBox, FName WitnessId);
	void RefreshPeople();
	void SwitchToSealedScene();

	FReply HandleClick(const FPointerEvent& InMouseEvent);
	int32 FindPersonAt(const FVector2D& ScreenPosition) const;
	bool IsPointInside(const UWidget* Target, const FVector2D& ScreenPosition) const;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> PeopleScene;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ChoosingTitleBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PaperBlock;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> PeopleBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PreviewBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ConfirmBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BackBlock;

	UPROPERTY(Transient)
	TObjectPtr<UScaleBox> SealedScene;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> SealedPage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CloseBlock;

	TArray<FPersonColumn> Columns;
	TArray<FRecordPersonView> People;
	int32 HoveredPerson = INDEX_NONE;
	int32 RemainingPaper = 0;
	bool bMayWrite = false;

	bool bOnScreen = false;
	bool bSealedVisible = false;
	bool bSwitchPending = false;
	float ScreenAlpha = 0.0f;
	float ScreenTarget = 0.0f;
	float SceneAlpha = 1.0f;
};
