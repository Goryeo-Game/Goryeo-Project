#include "Story/StartMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "Story/StoryFonts.h"

#define LOCTEXT_NAMESPACE "StartMenuWidget"

namespace StartMenuStyle
{
	const FLinearColor Paper(0.86f, 0.81f, 0.70f);
	const FLinearColor Quiet(0.52f, 0.48f, 0.41f);
	const FLinearColor Muted(0.36f, 0.33f, 0.28f);
	/** 고른 줄 앞에 긋는 붉은 먹 */
	const FLinearColor RedInk(0.52f, 0.045f, 0.022f);

	/** 왼쪽 여백 (화면 너비에 대한 비율) */
	constexpr float LeftEdge = 0.075f;
	const TCHAR* const TitlePicture = TEXT("Title.jpg");
	constexpr float PictureFadePerSecond = 1.6f;
}

void UStartMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	using namespace StartMenuStyle;

	Scenes = StoryScenes::GetAll();

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	RootCanvas->SetClipping(EWidgetClipping::ClipToBounds);
	WidgetTree->RootWidget = RootCanvas;

	auto AddCover = [this, RootCanvas]()
	{
		UBorder* NewCover = WidgetTree->ConstructWidget<UBorder>();
		NewCover->SetBrushColor(FLinearColor::Black);
		if (UCanvasPanelSlot* CoverSlot = RootCanvas->AddChildToCanvas(NewCover))
		{
			CoverSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			CoverSlot->SetOffsets(FMargin(0.0f));
		}
		return NewCover;
	};
	AddCover();
	BackPicture = AddFullPicture(RootCanvas);
	FrontPicture = AddFullPicture(RootCanvas);
	if (UTexture2D* Shade = LoadMenuPicture(TEXT("Shade.png")))
	{
		// 왼쪽의 글이 잘 읽히도록 그림 위에 어둠을 드리운다.
		UImage* ShadeImage = AddFullPicture(RootCanvas);
		ShadeImage->SetBrushFromTexture(Shade);
		ShadeImage->SetRenderOpacity(1.0f);
	}
	AddTitlePage(RootCanvas);
	AddScenesPage(RootCanvas);

	Cover = AddCover();
	Cover->SetVisibility(ESlateVisibility::HitTestInvisible);
	Cover->SetRenderOpacity(0.0f);
	WaitingBlock = MakeText(StoryFonts::Brush, 54.0f, Paper, FText::GetEmpty());
	WaitingBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
	WaitingBlock->SetRenderOpacity(0.0f);
	if (UCanvasPanelSlot* WaitingSlot = RootCanvas->AddChildToCanvas(WaitingBlock))
	{
		WaitingSlot->SetAnchors(FAnchors(0.5f, 0.48f));
		WaitingSlot->SetAlignment(FVector2D(0.5, 0.5));
		WaitingSlot->SetAutoSize(true);
	}

	ShowScenes(false);
}

UTextBlock* UStartMenuWidget::MakeText(const TCHAR* FontFile, float FontSize, const FLinearColor& TextColor, const FText& BlockText) const
{
	UTextBlock* NewBlock = WidgetTree->ConstructWidget<UTextBlock>();
	NewBlock->SetFont(StoryFonts::Make(FontFile, FontSize));
	NewBlock->SetColorAndOpacity(FSlateColor(TextColor));
	NewBlock->SetText(BlockText);
	return NewBlock;
}

UImage* UStartMenuWidget::AddFullPicture(UCanvasPanel* RootCanvas) const
{
	// 화면의 비율이 달라도 그림이 찌그러지지 않고 꽉 차게 한다.
	UScaleBox* Scaler = WidgetTree->ConstructWidget<UScaleBox>();
	Scaler->SetStretch(EStretch::ScaleToFill);
	Scaler->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* ScalerSlot = RootCanvas->AddChildToCanvas(Scaler))
	{
		ScalerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		ScalerSlot->SetOffsets(FMargin(0.0f));
	}
	USizeBox* PictureBox = WidgetTree->ConstructWidget<USizeBox>();
	PictureBox->SetWidthOverride(1920.0f);
	PictureBox->SetHeightOverride(1080.0f);
	Scaler->SetContent(PictureBox);
	UImage* Picture = WidgetTree->ConstructWidget<UImage>();
	Picture->SetRenderOpacity(0.0f);
	PictureBox->SetContent(Picture);
	return Picture;
}

UCanvasPanel* UStartMenuWidget::AddPage(UCanvasPanel* RootCanvas) const
{
	UCanvasPanel* Page = WidgetTree->ConstructWidget<UCanvasPanel>();
	if (UCanvasPanelSlot* PageSlot = RootCanvas->AddChildToCanvas(Page))
	{
		PageSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		PageSlot->SetOffsets(FMargin(0.0f));
	}
	return Page;
}

void UStartMenuWidget::AddTitlePage(UCanvasPanel* RootCanvas)
{
	using namespace StartMenuStyle;

	TitlePage = AddPage(RootCanvas);
	UVerticalBox* TitleBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* TitleSlot = TitlePage->AddChildToCanvas(TitleBox))
	{
		TitleSlot->SetAnchors(FAnchors(LeftEdge, 0.44f));
		TitleSlot->SetAlignment(FVector2D(0.0, 0.5));
		TitleSlot->SetAutoSize(true);
	}
	TitleBox->AddChildToVerticalBox(MakeText(StoryFonts::Brush, 132.0f, Paper, LOCTEXT("Title", "고려 기록자")));
	if (UVerticalBoxSlot* LineSlot = TitleBox->AddChildToVerticalBox(MakeText(StoryFonts::Book, 22.0f, Quiet, LOCTEXT("Subtitle", "전쟁이 지나간 자리에서, 사람들의 이야기를 적습니다."))))
	{
		LineSlot->SetPadding(FMargin(6.0f, 4.0f, 0.0f, 64.0f));
	}
	AddRow(TitleRows, TitleBox, LOCTEXT("NewGame", "처음부터"), 32.0f, EStartMenuAction::NewGame, INDEX_NONE, 0.0f);
	AddRow(TitleRows, TitleBox, LOCTEXT("OpenScenes", "장면 고르기"), 32.0f, EStartMenuAction::OpenScenes, INDEX_NONE, 8.0f);
	AddRow(TitleRows, TitleBox, LOCTEXT("Quit", "끝내기"), 32.0f, EStartMenuAction::Quit, INDEX_NONE, 8.0f);

	UVerticalBox* NoteBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* NoteSlot = TitlePage->AddChildToCanvas(NoteBox))
	{
		NoteSlot->SetAnchors(FAnchors(LeftEdge, 0.94f));
		NoteSlot->SetAlignment(FVector2D(0.0, 1.0));
		NoteSlot->SetAutoSize(true);
	}
	NoteBox->AddChildToVerticalBox(MakeText(StoryFonts::Book, 16.0f, Quiet, LOCTEXT("Note_Fiction", "전쟁의 큰 줄기는 사료를 따랐고, 사람들의 이야기는 지어냈습니다. 목소리는 모두 AI로 만들었습니다.")));
	if (UVerticalBoxSlot* KeySlot = NoteBox->AddChildToVerticalBox(MakeText(StoryFonts::Book, 16.0f, Quiet, LOCTEXT("Note_Return", "게임을 하다가 [M]을 꾹 누르면 이 화면으로 돌아옵니다."))))
	{
		KeySlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	}
}

void UStartMenuWidget::AddScenesPage(UCanvasPanel* RootCanvas)
{
	using namespace StartMenuStyle;

	ScenesPage = AddPage(RootCanvas);
	UVerticalBox* ListBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* ListSlot = ScenesPage->AddChildToCanvas(ListBox))
	{
		ListSlot->SetAnchors(FAnchors(LeftEdge, 0.5f));
		ListSlot->SetAlignment(FVector2D(0.0, 0.5));
		ListSlot->SetAutoSize(true);
	}
	ListBox->AddChildToVerticalBox(MakeText(StoryFonts::Brush, 66.0f, Paper, LOCTEXT("ScenesTitle", "장면 고르기")));

	FText ShownEpisode;
	for (int32 SceneIndex = 0; SceneIndex < Scenes.Num(); ++SceneIndex)
	{
		const FStorySceneInfo& SceneInfo = Scenes[SceneIndex];
		if (!SceneInfo.EpisodeName.EqualTo(ShownEpisode))
		{
			ShownEpisode = SceneInfo.EpisodeName;
			if (UVerticalBoxSlot* HeadingSlot = ListBox->AddChildToVerticalBox(MakeText(StoryFonts::Book, 18.0f, Quiet, ShownEpisode)))
			{
				HeadingSlot->SetPadding(FMargin(4.0f, 24.0f, 0.0f, 6.0f));
			}
		}
		AddRow(SceneRows, ListBox, SceneInfo.SceneName, 24.0f, EStartMenuAction::StartScene, SceneIndex, 0.0f);
	}
	AddRow(SceneRows, ListBox, LOCTEXT("Back", "돌아가기"), 24.0f, EStartMenuAction::BackToTitle, INDEX_NONE, 26.0f);
	AddSceneInfo();
}

void UStartMenuWidget::AddSceneInfo()
{
	using namespace StartMenuStyle;

	UVerticalBox* InfoBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* InfoSlot = ScenesPage->AddChildToCanvas(InfoBox))
	{
		InfoSlot->SetAnchors(FAnchors(0.42f, 0.90f));
		InfoSlot->SetAlignment(FVector2D(0.0, 1.0));
		InfoSlot->SetAutoSize(true);
	}
	SceneNameBlock = MakeText(StoryFonts::Brush, 72.0f, Paper, FText::GetEmpty());
	InfoBox->AddChildToVerticalBox(SceneNameBlock);
	SummaryBlock = MakeText(StoryFonts::Book, 21.0f, Paper, FText::GetEmpty());
	SummaryBlock->SetAutoWrapText(true);
	USizeBox* SummaryBox = WidgetTree->ConstructWidget<USizeBox>();
	SummaryBox->SetWidthOverride(820.0f);
	SummaryBox->SetContent(SummaryBlock);
	InfoBox->AddChildToVerticalBox(SummaryBox);

	EarlierBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UVerticalBoxSlot* EarlierSlot = InfoBox->AddChildToVerticalBox(EarlierBox))
	{
		EarlierSlot->SetPadding(FMargin(0.0f, 30.0f, 0.0f, 0.0f));
	}
	EarlierBox->AddChildToVerticalBox(MakeText(StoryFonts::Book, 16.0f, Quiet, LOCTEXT("Earlier", "앞의 이야기 (좌우 키로도 바꿀 수 있습니다)")));
	UHorizontalBox* EarlierRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (UVerticalBoxSlot* RowSlot = EarlierBox->AddChildToVerticalBox(EarlierRow))
	{
		RowSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	}
	AskedBlock = MakeText(StoryFonts::Book, 21.0f, Paper, LOCTEXT("Asked", "많이 묻고, 모두 구했습니다"));
	SilentBlock = MakeText(StoryFonts::Book, 21.0f, Muted, LOCTEXT("Silent", "거의 묻지 않고, 이웃을 구하지 못했습니다"));
	for (UTextBlock* OptionBlock : { AskedBlock.Get(), SilentBlock.Get() })
	{
		if (UHorizontalBoxSlot* OptionSlot = EarlierRow->AddChildToHorizontalBox(OptionBlock))
		{
			OptionSlot->SetPadding(FMargin(0.0f, 4.0f, 46.0f, 4.0f));
		}
	}
}

void UStartMenuWidget::AddRow(TArray<FMenuRow>& Rows, UVerticalBox* Box, const FText& RowText, float FontSize, EStartMenuAction Action, int32 SceneIndex, float GapBefore) const
{
	using namespace StartMenuStyle;

	FMenuRow& Row = Rows.AddDefaulted_GetRef();
	Row.Action = Action;
	Row.SceneIndex = SceneIndex;

	// 글자 사이의 빈 곳을 눌러도 고를 수 있게, 보이지 않는 바탕을 넓게 깐다.
	Row.Background = WidgetTree->ConstructWidget<UBorder>();
	Row.Background->SetBrushColor(FLinearColor::Transparent);
	Row.Background->SetPadding(FMargin(0.0f, 3.0f, 80.0f, 3.0f));
	if (UVerticalBoxSlot* RowSlot = Box->AddChildToVerticalBox(Row.Background))
	{
		RowSlot->SetPadding(FMargin(0.0f, GapBefore, 0.0f, 0.0f));
		RowSlot->SetHorizontalAlignment(HAlign_Fill);
	}
	UHorizontalBox* RowBox = WidgetTree->ConstructWidget<UHorizontalBox>();
	Row.Background->SetContent(RowBox);

	Row.Stroke = WidgetTree->ConstructWidget<UBorder>();
	Row.Stroke->SetBrushColor(RedInk);
	Row.Stroke->SetRenderOpacity(0.0f);
	USizeBox* StrokeBox = WidgetTree->ConstructWidget<USizeBox>();
	StrokeBox->SetWidthOverride(4.0f);
	StrokeBox->SetHeightOverride(FontSize * 1.05f);
	StrokeBox->SetContent(Row.Stroke);
	if (UHorizontalBoxSlot* StrokeSlot = RowBox->AddChildToHorizontalBox(StrokeBox))
	{
		StrokeSlot->SetPadding(FMargin(4.0f, 0.0f, 16.0f, 0.0f));
		StrokeSlot->SetVerticalAlignment(VAlign_Center);
	}

	Row.TextBlock = MakeText(StoryFonts::Book, FontSize, Quiet, RowText);
	if (UHorizontalBoxSlot* TextSlot = RowBox->AddChildToHorizontalBox(Row.TextBlock))
	{
		TextSlot->SetVerticalAlignment(VAlign_Center);
	}
}

void UStartMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const float StepSeconds = FMath::Min(InDeltaTime, 0.05f);
	PictureSeconds += StepSeconds;
	// 앞의 그림이 다 떠오른 뒤에만 다음 그림으로 바꾼다. 줄 위를 빠르게 지나가도 그림이 깜빡이지 않는다.
	if (PictureAmount >= 1.0f && ShownPicture != WantedPicture)
	{
		if (UTexture2D* OldPicture = LoadMenuPicture(ShownPicture))
		{
			BackPicture->SetBrushFromTexture(OldPicture);
			BackPicture->SetRenderOpacity(1.0f);
		}
		ShownPicture = WantedPicture;
		UTexture2D* NewPicture = LoadMenuPicture(ShownPicture);
		if (NewPicture)
		{
			FrontPicture->SetBrushFromTexture(NewPicture);
		}
		PictureAmount = NewPicture ? 0.0f : 1.0f;
	}
	PictureAmount = FMath::Min(PictureAmount + StepSeconds * StartMenuStyle::PictureFadePerSecond, 1.0f);
	FrontPicture->SetRenderOpacity(FMath::SmoothStep(0.0f, 1.0f, PictureAmount));

	// 그림이 아주 천천히 다가왔다 물러난다.
	const double Nearness = 1.035 + 0.03 * FMath::Sin(PictureSeconds * 0.09);
	FrontPicture->SetRenderScale(FVector2D(Nearness, Nearness));
	BackPicture->SetRenderScale(FVector2D(Nearness, Nearness));
}

UTexture2D* UStartMenuWidget::LoadMenuPicture(const FString& FileName)
{
	if (const TObjectPtr<UTexture2D>* FoundPicture = Pictures.Find(FileName))
	{
		return *FoundPicture;
	}
	const FString FilePath = FPaths::ProjectDir() / TEXT("SceneData/Menu") / FileName;
	if (FileName.IsEmpty() || !FPaths::FileExists(FilePath))
	{
		return nullptr;
	}
	UTexture2D* Picture = FImageUtils::ImportFileAsTexture2D(FilePath);
	if (Picture)
	{
		Pictures.Add(FileName, Picture);
	}
	return Picture;
}

void UStartMenuWidget::ShowPicture(const FString& FileName)
{
	WantedPicture = FileName;
}

void UStartMenuWidget::ShowScenes(bool bNewShown)
{
	bScenesShown = bNewShown;
	TitlePage->SetVisibility(bScenesShown ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	ScenesPage->SetVisibility(bScenesShown ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Highlight = INDEX_NONE;
	// 장면을 고르다 돌아오면 「장면 고르기」에 그대로 놓인다.
	SetHighlight(bScenesShown || TitleRows.IsEmpty() || ShownPicture.IsEmpty() ? 0 : 1);
	if (!bScenesShown)
	{
		ShowPicture(StartMenuStyle::TitlePicture);
	}
}

void UStartMenuWidget::SetHighlight(int32 NewHighlight)
{
	const TArray<FMenuRow>& Rows = GetRows();
	if (Highlight == NewHighlight || !Rows.IsValidIndex(NewHighlight))
	{
		return;
	}
	Highlight = NewHighlight;
	for (int32 RowIndex = 0; RowIndex < Rows.Num(); ++RowIndex)
	{
		const bool bHighlighted = RowIndex == Highlight;
		Rows[RowIndex].TextBlock->SetColorAndOpacity(FSlateColor(bHighlighted ? StartMenuStyle::Paper : StartMenuStyle::Quiet));
		Rows[RowIndex].Stroke->SetRenderOpacity(bHighlighted ? 1.0f : 0.0f);
	}
	RefreshSceneInfo();
}

void UStartMenuWidget::RefreshSceneInfo()
{
	const TArray<FMenuRow>& Rows = GetRows();
	if (!bScenesShown || !Rows.IsValidIndex(Highlight) || !Scenes.IsValidIndex(Rows[Highlight].SceneIndex))
	{
		return;
	}
	const FStorySceneInfo& SceneInfo = Scenes[Rows[Highlight].SceneIndex];
	SceneNameBlock->SetText(SceneInfo.SceneName);
	SummaryBlock->SetText(SceneInfo.Summary);
	// 첫 장면에는 앞의 이야기가 없다.
	EarlierBox->SetVisibility(SceneInfo.Scene == EStoryScene::Departure ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	AskedBlock->SetColorAndOpacity(FSlateColor(bAskedMuch ? StartMenuStyle::Paper : StartMenuStyle::Muted));
	SilentBlock->SetColorAndOpacity(FSlateColor(bAskedMuch ? StartMenuStyle::Muted : StartMenuStyle::Paper));
	ShowPicture(SceneInfo.PictureFile);
}

void UStartMenuWidget::SetAskedMuch(bool bNewAskedMuch)
{
	bAskedMuch = bNewAskedMuch;
	RefreshSceneInfo();
}

void UStartMenuWidget::MoveHighlight(int32 Step)
{
	const int32 RowCount = GetRows().Num();
	if (!bClosed && RowCount > 0)
	{
		SetHighlight((Highlight + Step + RowCount) % RowCount);
	}
}

void UStartMenuWidget::ToggleEarlierStory()
{
	if (!bClosed && bScenesShown && EarlierBox->IsVisible())
	{
		SetAskedMuch(!bAskedMuch);
	}
}

void UStartMenuWidget::PickHighlighted()
{
	Pick(Highlight);
}

void UStartMenuWidget::GoBack()
{
	if (!bClosed && bScenesShown)
	{
		ShowScenes(false);
	}
}

void UStartMenuWidget::Pick(int32 RowIndex)
{
	const TArray<FMenuRow>& Rows = GetRows();
	if (bClosed || !Rows.IsValidIndex(RowIndex))
	{
		return;
	}
	const EStartMenuAction Action = Rows[RowIndex].Action;
	const int32 SceneIndex = Rows[RowIndex].SceneIndex;
	switch (Action)
	{
	case EStartMenuAction::OpenScenes:
		ShowScenes(true);
		break;
	case EStartMenuAction::BackToTitle:
		ShowScenes(false);
		break;
	case EStartMenuAction::StartScene:
		if (Scenes.IsValidIndex(SceneIndex))
		{
			CloseChoices(Scenes[SceneIndex].SceneName);
			OnScenePicked.ExecuteIfBound(Scenes[SceneIndex].Scene, bAskedMuch);
		}
		break;
	default:
		OnActionPicked.ExecuteIfBound(Action);
		break;
	}
}

int32 UStartMenuWidget::FindRowAt(const FVector2D& ScreenPosition) const
{
	return GetRows().IndexOfByPredicate([&ScreenPosition](const FMenuRow& Row) { return Row.Background->GetCachedGeometry().IsUnderLocation(ScreenPosition); });
}

FReply UStartMenuWidget::PickAt(const FPointerEvent& InMouseEvent)
{
	if (bClosed || InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Handled();
	}
	const FVector2D ScreenPosition(InMouseEvent.GetScreenSpacePosition());
	if (bScenesShown && EarlierBox->IsVisible())
	{
		const bool bOnAsked = AskedBlock->GetCachedGeometry().IsUnderLocation(ScreenPosition);
		if (bOnAsked || SilentBlock->GetCachedGeometry().IsUnderLocation(ScreenPosition))
		{
			SetAskedMuch(bOnAsked);
			return FReply::Handled();
		}
	}
	const int32 RowIndex = FindRowAt(ScreenPosition);
	if (RowIndex != INDEX_NONE)
	{
		SetHighlight(RowIndex);
		Pick(RowIndex);
	}
	return FReply::Handled();
}

FReply UStartMenuWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return PickAt(InMouseEvent);
}

FReply UStartMenuWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return PickAt(InMouseEvent);
}

FReply UStartMenuWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 줄 밖으로 나가도 강조를 지우지 않아, 오른쪽의 글을 누르러 가는 동안 고른 장면이 바뀌지 않는다.
	const int32 RowIndex = bClosed ? INDEX_NONE : FindRowAt(FVector2D(InMouseEvent.GetScreenSpacePosition()));
	if (RowIndex != INDEX_NONE)
	{
		SetHighlight(RowIndex);
	}
	return FReply::Handled();
}

void UStartMenuWidget::CloseChoices(const FText& WaitingText)
{
	bClosed = true;
	WaitingBlock->SetText(WaitingText);
}

void UStartMenuWidget::SetCoverAmount(float NewAmount)
{
	Cover->SetRenderOpacity(NewAmount);
	WaitingBlock->SetRenderOpacity(FMath::SmoothStep(0.55f, 1.0f, NewAmount));
}

void UStartMenuWidget::SetScreenAmount(float NewAmount)
{
	SetRenderOpacity(NewAmount);
}

#undef LOCTEXT_NAMESPACE
