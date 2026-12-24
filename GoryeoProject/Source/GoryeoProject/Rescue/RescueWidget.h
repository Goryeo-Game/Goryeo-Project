#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RescueWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UImage;
class UProgressBar;
class UTextBlock;
class UTexture2D;
class UVerticalBox;

/** 할 일 한 줄 */
struct FRescueObjective
{
	FText Text;
	bool bDone = false;
};

/** 찾아야 할 물건 위에 띄우는 표시 */
struct FRescueMark
{
	/** 같은 물건의 표시를 이어 가기 위한 이름 */
	FName MarkId;
	FText Label;
	FVector Location = FVector::ZeroVector;
};

/** 골목에서 할 일, 안내, 숨, 들리는 말을 보여 주는 화면 */
UCLASS()
class URescueWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	/** 할 일 위에 적는 장면의 이름 */
	void SetTitle(const FText& NewTitle);
	void SetObjectives(const TArray<FRescueObjective>& Objectives);

	/** HoldProgress가 0보다 크면 안내 아래에 채워지는 막대를 보인다. */
	void SetPrompt(const FText& PromptText, float HoldProgress);

	/** 남은 숨 (0~1). 연기가 짙은 만큼 화면이 흐려진다. */
	void SetBreath(float BreathLeft, float SmokeDensity);

	void ShowSpeech(const FText& SpeakerName, const FText& LineText, float Seconds);
	void HideSpeech();

	/** 짙은 연기 덩어리가 옆에서 밀려와 화면을 덮게 한다. 끄면 남은 연기가 지나가며 걷힌다. */
	void SetGust(bool bNewGust) { bGustWanted = bNewGust; }

	/** 그림을 주면 글 위에 함께 보인다. */
	void ShowNote(const FText& Title, const FText& Body, float Seconds, UTexture2D* Picture = nullptr);

	/** 주운 글을 화면 가득 펼친다. 그림이 없으면 글만 보인다. */
	void OpenPaper(const FText& Title, const FText& Body, const FText& Hint, UTexture2D* Picture);
	void ClosePaper();

	/** 여기에 없는 표시는 서서히 사라진다. */
	void SetMarks(const TArray<FRescueMark>& NewMarks);

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	/** 화면에 떠 있는 표시 하나. 위젯은 MarkLayer가 붙들고 있다. */
	struct FMarkView
	{
		UBorder* Badge = nullptr;
		UCanvasPanelSlot* BadgeSlot = nullptr;
		FVector Location = FVector::ZeroVector;
		float Alpha = 0.0f;
		bool bWanted = false;
	};

	void BuildPaperView(UCanvasPanel* RootCanvas);
	void UpdatePaper(float DeltaTime);
	void UpdateMarks(float DeltaTime);
	void BuildSmokePuffs(UCanvasPanel* RootCanvas);
	void UpdateSmokePuffs(const FVector2D& ScreenSize, float DeltaTime);

	UTextBlock* MakeText(int32 FontSize, const FLinearColor& TextColor, FName Typeface = TEXT("Regular"));
	UBorder* MakePanel(UTextBlock*& OutTitle, UTextBlock*& OutBody);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> SmokeCover;

	/** 바람에 밀려 지나가는 연기 덩어리 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> SmokePuffs;

	/** 덩어리마다 화면을 지나온 정도. 0보다 작으면 아직 오지 않았고, 1이 넘으면 지나갔다. */
	TArray<float> PuffProgress;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> MarkLayer;

	TMap<FName, FMarkView> MarkViews;

	UPROPERTY(Transient)
	TObjectPtr<UImage> NotePicture;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ObjectiveBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SceneTitleBlock;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> ObjectiveBlocks;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptBlock;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HoldBar;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> BreathBox;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> BreathBar;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> SpeechPanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SpeakerBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SpeechBlock;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> NotePanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoteTitleBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoteBodyBlock;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> PaperCover;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> PaperBox;

	UPROPERTY(Transient)
	TObjectPtr<UImage> PaperPicture;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PaperTitleBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PaperBodyBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PaperHintBlock;

	/** 종이가 펼쳐진 정도 (0~1) */
	float PaperAmount = 0.0f;
	bool bPaperOpen = false;

	float SpeechTimeLeft = 0.0f;
	float NoteTimeLeft = 0.0f;
	float ShownSmoke = 0.0f;
	float WantedSmoke = 0.0f;
	/** 돌풍이 화면을 덮은 정도 (0~1) */
	float Gust = 0.0f;
	/** 연기가 흐르는 빠르기. 처음 밀려올 때 가장 빠르다. */
	float GustSpeed = 0.0f;
	bool bGustWanted = false;
};
