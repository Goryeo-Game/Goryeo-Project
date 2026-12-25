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

/** 불타는 골목의 이웃이 어떻게 되었는지 */
enum class ERememberedState : uint8
{
	/** 아직 만나지 못했다 */
	Unmet,
	/** 만나서 데리고 나가는 중이다 */
	Following,
	Saved,
	Lost,
	/** 불이 나기 전에 이미 떠났다 */
	Left
};

/** 불타는 골목의 이웃 한 사람 */
struct FRememberedPersonView
{
	FName PersonId;
	FText Name;
	FText Note;
	ERememberedState State = ERememberedState::Unmet;
};

/** 골목에서 주운 글 한 장 */
struct FKeptPaperView
{
	/** 그림 파일의 번호. 1부터 시작한다. */
	int32 PaperNumber = 0;
	FText Title;
	FText Body;
	bool bTaken = false;
	/** 줍지 못한 자리에 보이는 말 */
	FText MissingNote;
};

DECLARE_DELEGATE_OneParam(FOnRecordPersonPicked, int32 /*PersonIndex*/);
DECLARE_DELEGATE_TwoParams(FOnRecordMethodPicked, int32 /*PersonIndex*/, ERecordChoice /*Method*/);

/**
 * 기록책 화면. 화면이 어두워지면서 만난 사람들이 나란히 서고, 마우스로 고른다.
 * 불타는 골목을 지난 뒤에는 함께 나온 사람들과 품에 넣은 글도 위쪽의 이름을 눌러 볼 수 있다.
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

	/** 주운 글을 펼치거나 접을 때 */
	FSimpleDelegate OnPaperTouched;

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

	/** 불타는 골목에서 만난 사람들과 주운 글을 채운다. 둘 다 비어 있으면 위쪽의 이름도 감춘다. */
	void SetKeepsakes(const TArray<FRememberedPersonView>& NewRemembered, const TArray<FKeptPaperView>& NewPapers);

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:

	enum class EBookScene : uint8
	{
		/** 만난 사람들 가운데 남길 사람을 고른다 */
		People,
		/** 적고 난 책 */
		Sealed,
		/** 함께 골목을 나온 사람들 */
		Remembered,
		/** 품에 넣은 글 */
		Papers
	};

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
	void BuildTabs(UCanvasPanel* RootCanvas);
	void BuildRememberedScene(UCanvasPanel* RootCanvas);
	void BuildPapersScene(UCanvasPanel* RootCanvas);
	/** 화면을 채우는 빈 장면에 제목과 설명, 돌아가는 글을 얹는다. */
	UCanvasPanel* MakeKeepsakeScene(UCanvasPanel* RootCanvas, const FText& Title, const FText& Note, UTextBlock*& OutBackBlock);
	void AddPageGlyph(const FString& Glyph, const FVector2D& Center, float FontSize);
	void AddPageEntryMark(int32 ColumnIndex, float Opacity);
	int32 WriteVertically(const FString& SourceText, int32 FirstColumn, double FirstCell, float FontSize, double CellHeight);
	void BuildColumns();
	void AddFigure(FPersonColumn& Column, UVerticalBox* ColumnBox, FName WitnessId);
	void RefreshPeople();

	/** 보이던 장면이 있으면 서서히 바꾸고, 없으면 바로 보인다. */
	void RequestScene(EBookScene NewScene);
	void ApplyWantedScene();
	bool IsSwitching() const { return WantedScene != ShownScene; }
	void RefreshTabs();
	EBookScene GetTabScene(int32 TabIndex) const;

	void OpenPaper(int32 PaperIndex);
	void ClosePaper();
	void RefreshPapers();

	FReply HandleClick(const FPointerEvent& InMouseEvent);
	int32 FindPersonAt(const FVector2D& ScreenPosition) const;
	int32 FindPaperAt(const FVector2D& ScreenPosition) const;
	int32 FindTabAt(const FVector2D& ScreenPosition) const;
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

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> TabBox;

	/** 기록책, 함께 나온 사람들, 품에 넣은 글의 차례 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> TabBlocks;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> RememberedScene;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> RememberedBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RememberedBackBlock;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> PapersScene;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> PaperBox;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UVerticalBox>> PaperColumns;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> PaperImages;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PapersBackBlock;

	/** 펼친 글 한 장 */
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> OpenPaperBox;

	UPROPERTY(Transient)
	TObjectPtr<UImage> OpenPaperImage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> OpenPaperTitleBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> OpenPaperBodyBlock;

	TArray<FKeptPaperView> Papers;
	int32 HoveredPaper = INDEX_NONE;
	int32 HoveredTab = INDEX_NONE;
	int32 OpenedPaper = INDEX_NONE;

	TArray<FPersonColumn> Columns;
	TArray<FRecordPersonView> People;
	int32 HoveredPerson = INDEX_NONE;
	int32 RemainingPaper = 0;
	bool bMayWrite = false;

	bool bOnScreen = false;
	/** 첫 번째 이름을 눌렀을 때 돌아올 장면. 적고 난 뒤에는 책장이 된다. */
	EBookScene RecordScene = EBookScene::People;
	EBookScene ShownScene = EBookScene::People;
	EBookScene WantedScene = EBookScene::People;
	float ScreenAlpha = 0.0f;
	float ScreenTarget = 0.0f;
	float SceneAlpha = 1.0f;
};
