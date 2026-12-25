#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Story/StoryScenes.h"
#include "StartMenuWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;
class UVerticalBox;

/** 시작 화면에서 고른 것 */
enum class EStartMenuAction : uint8
{
	NewGame,
	OpenScenes,
	Quit,
	BackToTitle,
	StartScene
};

/** 게임의 시작 화면. 왼쪽에 고를 것을 늘어놓고, 뒤에 그 장면의 그림을 보여 준다. */
UCLASS()
class UStartMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	/** 새로 하기와 끝내기를 골랐을 때 */
	TDelegate<void(EStartMenuAction /*Action*/)> OnActionPicked;
	TDelegate<void(EStoryScene /*Scene*/, bool /*bAskedMuch*/)> OnScenePicked;

	void MoveHighlight(int32 Step);
	/** 앞에서 많이 물어본 상태와 거의 묻지 않은 상태를 바꾼다. */
	void ToggleEarlierStory();
	void PickHighlighted();
	void GoBack();

	/** 고른 뒤에는 화면을 검게 덮고 여는 장면의 이름만 남긴다. (0~1) */
	void SetCoverAmount(float NewAmount);
	/** 화면 전체의 짙기. 0이 되면 뒤의 장소가 보인다. */
	void SetScreenAmount(float NewAmount);
	/** 더는 고를 수 없게 하고, 장소를 여는 동안 보일 글을 정한다. */
	void CloseChoices(const FText& WaitingText);

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:

	struct FMenuRow
	{
		UBorder* Background = nullptr;
		UBorder* Stroke = nullptr;
		UTextBlock* TextBlock = nullptr;
		EStartMenuAction Action = EStartMenuAction::NewGame;
		int32 SceneIndex = INDEX_NONE;
	};

	UTextBlock* MakeText(const TCHAR* FontFile, float FontSize, const FLinearColor& TextColor, const FText& BlockText) const;
	UCanvasPanel* AddPage(UCanvasPanel* RootCanvas) const;
	UImage* AddFullPicture(UCanvasPanel* RootCanvas) const;
	void AddTitlePage(UCanvasPanel* RootCanvas);
	void AddScenesPage(UCanvasPanel* RootCanvas);
	void AddSceneInfo();
	void AddRow(TArray<FMenuRow>& Rows, UVerticalBox* Box, const FText& RowText, float FontSize, EStartMenuAction Action, int32 SceneIndex, float GapBefore) const;

	const TArray<FMenuRow>& GetRows() const { return bScenesShown ? SceneRows : TitleRows; }
	int32 FindRowAt(const FVector2D& ScreenPosition) const;
	void SetHighlight(int32 NewHighlight);
	void ShowScenes(bool bNewShown);
	void SetAskedMuch(bool bNewAskedMuch);
	void RefreshSceneInfo();
	void Pick(int32 RowIndex);
	FReply PickAt(const FPointerEvent& InMouseEvent);
	void ShowPicture(const FString& FileName);
	/** SceneData/Menu 폴더의 그림. 한 번 읽은 그림은 화면이 닫힐 때까지 다시 쓴다. */
	UTexture2D* LoadMenuPicture(const FString& FileName);

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UTexture2D>> Pictures;

	/** 앞의 그림이 뒤의 그림 위로 떠오른다. */
	UPROPERTY(Transient)
	TObjectPtr<UImage> BackPicture;

	UPROPERTY(Transient)
	TObjectPtr<UImage> FrontPicture;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> TitlePage;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> ScenesPage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SceneNameBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SummaryBlock;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> EarlierBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AskedBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SilentBlock;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Cover;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WaitingBlock;

	/** 위젯은 WidgetTree가 붙들고 있다. */
	TArray<FMenuRow> TitleRows;
	TArray<FMenuRow> SceneRows;
	TArray<FStorySceneInfo> Scenes;

	FString ShownPicture;
	FString WantedPicture;
	int32 Highlight = INDEX_NONE;
	bool bScenesShown = false;
	bool bAskedMuch = true;
	bool bClosed = false;
	/** 막 바뀐 그림이 떠오른 정도 (0~1) */
	float PictureAmount = 1.0f;
	float PictureSeconds = 0.0f;
};
