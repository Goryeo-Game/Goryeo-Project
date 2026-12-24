#include "Rescue/RescueWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "RescueWidget"

namespace RescueWidgetStyle
{
	const FLinearColor Paper(0.86f, 0.81f, 0.70f);
	const FLinearColor Muted(0.55f, 0.51f, 0.43f);
	const FLinearColor Panel(0.012f, 0.010f, 0.008f, 0.88f);
	const FLinearColor Warm(1.0f, 0.70f, 0.24f);
	const FLinearColor Smoke(0.030f, 0.022f, 0.019f);

	/** 표시는 이 거리(cm)부터 보이기 시작해 조금 더 다가가면 또렷해진다. */
	constexpr double MarkFarDistance = 1250.0;
	constexpr double MarkClearDistance = 950.0;
	constexpr double MarkFullSizeDistance = 450.0;
	constexpr double MarkSmallestScale = 0.6;
	constexpr float MarkFadePerSecond = 3.0f;
	const FVector2D PictureSize(420.0, 260.0);
	/** 펼친 종이. 그림의 비율은 1200x860이다. */
	const FVector2D PaperSize(1000.0, 717.0);
	constexpr float PaperOpenPerSecond = 3.2f;
}

UTextBlock* URescueWidget::MakeText(int32 FontSize, const FLinearColor& TextColor, FName Typeface)
{
	UTextBlock* NewBlock = WidgetTree->ConstructWidget<UTextBlock>();
	NewBlock->SetFont(FCoreStyle::GetDefaultFontStyle(Typeface, static_cast<float>(FontSize)));
	NewBlock->SetColorAndOpacity(FSlateColor(TextColor));
	NewBlock->SetShadowOffset(FVector2D(1.0, 1.0));
	NewBlock->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));
	return NewBlock;
}

UBorder* URescueWidget::MakePanel(UTextBlock*& OutTitle, UTextBlock*& OutBody)
{
	UBorder* NewPanel = WidgetTree->ConstructWidget<UBorder>();
	NewPanel->SetBrushColor(RescueWidgetStyle::Panel);
	NewPanel->SetPadding(FMargin(28.0f, 16.0f));
	NewPanel->SetVisibility(ESlateVisibility::Collapsed);

	UVerticalBox* TextBox = WidgetTree->ConstructWidget<UVerticalBox>();
	NewPanel->SetContent(TextBox);
	OutTitle = MakeText(15, RescueWidgetStyle::Muted, TEXT("Bold"));
	TextBox->AddChildToVerticalBox(OutTitle);
	OutBody = MakeText(21, RescueWidgetStyle::Paper);
	OutBody->SetAutoWrapText(true);
	if (UVerticalBoxSlot* BodySlot = TextBox->AddChildToVerticalBox(OutBody))
	{
		BodySlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	}
	return NewPanel;
}

void URescueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = RootCanvas;

	// 가장 뒤: 연기가 짙을수록 화면을 덮는 막
	SmokeCover = WidgetTree->ConstructWidget<UBorder>();
	SmokeCover->SetBrushColor(FLinearColor::Transparent);
	if (UCanvasPanelSlot* CoverSlot = RootCanvas->AddChildToCanvas(SmokeCover))
	{
		CoverSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CoverSlot->SetOffsets(FMargin(0.0f));
	}

	// 물건 위의 표시. 연기에 가려지지 않게 막보다 앞에 둔다.
	MarkLayer = WidgetTree->ConstructWidget<UCanvasPanel>();
	if (UCanvasPanelSlot* LayerSlot = RootCanvas->AddChildToCanvas(MarkLayer))
	{
		LayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		LayerSlot->SetOffsets(FMargin(0.0f));
	}

	// 왼쪽 위: 할 일
	ObjectiveBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* ObjectiveSlot = RootCanvas->AddChildToCanvas(ObjectiveBox))
	{
		ObjectiveSlot->SetPosition(FVector2D(40.0, 32.0));
		ObjectiveSlot->SetAutoSize(true);
	}
	SceneTitleBlock = MakeText(18, RescueWidgetStyle::Paper, TEXT("Bold"));
	SceneTitleBlock->SetText(LOCTEXT("Title", "불타는 골목"));
	ObjectiveBox->AddChildToVerticalBox(SceneTitleBlock);

	// 가운데 조금 아래: 안내와 채워지는 막대
	UVerticalBox* PromptBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* PromptSlot = RootCanvas->AddChildToCanvas(PromptBox))
	{
		PromptSlot->SetAnchors(FAnchors(0.5f, 0.6f));
		PromptSlot->SetAlignment(FVector2D(0.5, 0.0));
		PromptSlot->SetAutoSize(true);
	}
	PromptBlock = MakeText(18, RescueWidgetStyle::Paper);
	if (UVerticalBoxSlot* TextSlot = PromptBox->AddChildToVerticalBox(PromptBlock))
	{
		TextSlot->SetHorizontalAlignment(HAlign_Center);
	}
	HoldBar = WidgetTree->ConstructWidget<UProgressBar>();
	HoldBar->SetFillColorAndOpacity(RescueWidgetStyle::Warm);
	if (UVerticalBoxSlot* HoldSlot = PromptBox->AddChildToVerticalBox(HoldBar))
	{
		HoldSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
		HoldSlot->SetHorizontalAlignment(HAlign_Fill);
	}

	// 왼쪽 아래: 남은 숨
	BreathBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* BreathSlot = RootCanvas->AddChildToCanvas(BreathBox))
	{
		BreathSlot->SetAnchors(FAnchors(0.0f, 1.0f));
		BreathSlot->SetAlignment(FVector2D(0.0, 1.0));
		BreathSlot->SetPosition(FVector2D(40.0, -48.0));
		BreathSlot->SetAutoSize(true);
	}
	UTextBlock* BreathBlock = MakeText(15, RescueWidgetStyle::Paper);
	BreathBlock->SetText(LOCTEXT("Breath", "숨이 차다    [C] 몸을 낮춘다"));
	BreathBox->AddChildToVerticalBox(BreathBlock);
	BreathBar = WidgetTree->ConstructWidget<UProgressBar>();
	if (UVerticalBoxSlot* BarSlot = BreathBox->AddChildToVerticalBox(BreathBar))
	{
		BarSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}
	BreathBox->SetVisibility(ESlateVisibility::Collapsed);

	// 아래: 들리는 말
	UTextBlock* TitleText = nullptr;
	UTextBlock* BodyText = nullptr;
	SpeechPanel = MakePanel(TitleText, BodyText);
	SpeakerBlock = TitleText;
	SpeechBlock = BodyText;
	if (UCanvasPanelSlot* SpeechSlot = RootCanvas->AddChildToCanvas(SpeechPanel))
	{
		SpeechSlot->SetAnchors(FAnchors(0.29f, 1.0f, 0.71f, 1.0f));
		SpeechSlot->SetAlignment(FVector2D(0.0, 1.0));
		SpeechSlot->SetOffsets(FMargin(0.0f, -44.0f, 0.0f, 0.0f));
		SpeechSlot->SetAutoSize(true);
	}

	// 위: 주운 글이나 알림
	NotePanel = MakePanel(TitleText, BodyText);
	NoteTitleBlock = TitleText;
	NoteBodyBlock = BodyText;
	NotePicture = WidgetTree->ConstructWidget<UImage>();
	NotePicture->SetVisibility(ESlateVisibility::Collapsed);
	if (UVerticalBox* NoteBox = Cast<UVerticalBox>(NotePanel->GetContent()))
	{
		if (UVerticalBoxSlot* PictureSlot = NoteBox->AddChildToVerticalBox(NotePicture))
		{
			PictureSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 4.0f));
			PictureSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}
	if (UCanvasPanelSlot* NoteSlot = RootCanvas->AddChildToCanvas(NotePanel))
	{
		NoteSlot->SetAnchors(FAnchors(0.29f, 0.14f, 0.71f, 0.14f));
		NoteSlot->SetOffsets(FMargin(0.0f));
		NoteSlot->SetAutoSize(true);
	}

	BuildPaperView(RootCanvas);

	SetPrompt(FText::GetEmpty(), 0.0f);
}

void URescueWidget::BuildPaperView(UCanvasPanel* RootCanvas)
{
	// 가장 앞: 주운 글을 펼친 화면
	PaperCover = WidgetTree->ConstructWidget<UBorder>();
	PaperCover->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.78f));
	PaperCover->SetHorizontalAlignment(HAlign_Center);
	PaperCover->SetVerticalAlignment(VAlign_Center);
	PaperCover->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* CoverSlot = RootCanvas->AddChildToCanvas(PaperCover))
	{
		CoverSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CoverSlot->SetOffsets(FMargin(0.0f));
	}

	PaperBox = WidgetTree->ConstructWidget<UVerticalBox>();
	PaperCover->SetContent(PaperBox);
	auto AddCentered = [this](UWidget* Child, float TopPadding)
	{
		if (UVerticalBoxSlot* ChildSlot = PaperBox->AddChildToVerticalBox(Child))
		{
			ChildSlot->SetHorizontalAlignment(HAlign_Center);
			ChildSlot->SetPadding(FMargin(0.0f, TopPadding, 0.0f, 0.0f));
		}
	};
	PaperPicture = WidgetTree->ConstructWidget<UImage>();
	AddCentered(PaperPicture, 0.0f);
	// 붓글씨가 읽기 어려운 사람을 위해 같은 글을 반듯한 글씨로도 보여 준다.
	PaperTitleBlock = MakeText(16, RescueWidgetStyle::Warm, TEXT("Bold"));
	AddCentered(PaperTitleBlock, 12.0f);
	PaperBodyBlock = MakeText(17, RescueWidgetStyle::Paper);
	AddCentered(PaperBodyBlock, 8.0f);
	PaperHintBlock = MakeText(14, RescueWidgetStyle::Muted);
	AddCentered(PaperHintBlock, 16.0f);
}

void URescueWidget::OpenPaper(const FText& Title, const FText& Body, const FText& Hint, UTexture2D* Picture)
{
	PaperPicture->SetVisibility(Picture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Picture)
	{
		FSlateBrush PictureBrush;
		PictureBrush.SetResourceObject(Picture);
		PictureBrush.ImageSize = FVector2f(RescueWidgetStyle::PaperSize);
		PaperPicture->SetBrush(PictureBrush);
	}
	PaperTitleBlock->SetText(Title);
	PaperBodyBlock->SetText(Body);
	PaperHintBlock->SetText(Hint);
	PaperCover->SetVisibility(ESlateVisibility::HitTestInvisible);
	bPaperOpen = true;
}

void URescueWidget::ClosePaper()
{
	bPaperOpen = false;
}

void URescueWidget::UpdatePaper(float DeltaTime)
{
	if (!bPaperOpen && PaperAmount <= 0.0f)
	{
		return;
	}

	PaperAmount = FMath::FInterpConstantTo(PaperAmount, bPaperOpen ? 1.0f : 0.0f, DeltaTime, RescueWidgetStyle::PaperOpenPerSecond);
	const float Eased = FMath::SmoothStep(0.0f, 1.0f, PaperAmount);
	PaperCover->SetRenderOpacity(Eased);
	// 손에 든 종이를 눈앞으로 들어 올리는 것처럼 아래에서 올라온다.
	PaperBox->SetRenderTranslation(FVector2D(0.0, (1.0 - Eased) * 150.0));
	PaperPicture->SetRenderTransformAngle((1.0f - Eased) * 5.0f - 0.8f);
	if (!bPaperOpen && PaperAmount <= 0.0f)
	{
		PaperCover->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void URescueWidget::SetTitle(const FText& NewTitle)
{
	SceneTitleBlock->SetText(NewTitle);
}

void URescueWidget::SetObjectives(const TArray<FRescueObjective>& Objectives)
{
	while (ObjectiveBlocks.Num() < Objectives.Num())
	{
		UTextBlock* NewBlock = MakeText(15, RescueWidgetStyle::Paper);
		if (UVerticalBoxSlot* LineSlot = ObjectiveBox->AddChildToVerticalBox(NewBlock))
		{
			LineSlot->SetPadding(FMargin(0.0f, 7.0f, 0.0f, 0.0f));
		}
		ObjectiveBlocks.Add(NewBlock);
	}
	for (int32 Index = 0; Index < Objectives.Num(); ++Index)
	{
		const FRescueObjective& Objective = Objectives[Index];
		ObjectiveBlocks[Index]->SetText(FText::Format(Objective.bDone ? LOCTEXT("Done", "●  {0}") : LOCTEXT("Todo", "○  {0}"), Objective.Text));
		ObjectiveBlocks[Index]->SetColorAndOpacity(FSlateColor(Objective.bDone ? RescueWidgetStyle::Muted : RescueWidgetStyle::Paper));
	}
}

void URescueWidget::SetPrompt(const FText& PromptText, float HoldProgress)
{
	PromptBlock->SetText(PromptText);
	PromptBlock->SetVisibility(PromptText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	HoldBar->SetPercent(HoldProgress);
	HoldBar->SetVisibility(HoldProgress > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void URescueWidget::SetBreath(float BreathLeft, float SmokeDensity)
{
	// 숨이 줄수록 시야도 더 어두워진다.
	WantedSmoke = FMath::Clamp(SmokeDensity * 0.40f + (1.0f - BreathLeft) * 0.52f, 0.0f, 0.90f);
	BreathBar->SetPercent(BreathLeft);
	BreathBar->SetFillColorAndOpacity(BreathLeft < 0.35f ? FLinearColor(0.85f, 0.16f, 0.06f) : RescueWidgetStyle::Paper);
	BreathBox->SetVisibility(BreathLeft < 0.985f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void URescueWidget::ShowSpeech(const FText& SpeakerName, const FText& LineText, float Seconds)
{
	SpeakerBlock->SetText(SpeakerName);
	SpeechBlock->SetText(LineText);
	SpeechPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	SpeechTimeLeft = Seconds;
}

void URescueWidget::HideSpeech()
{
	SpeechTimeLeft = 0.0f;
	SpeechPanel->SetVisibility(ESlateVisibility::Collapsed);
}

void URescueWidget::ShowNote(const FText& Title, const FText& Body, float Seconds, UTexture2D* Picture)
{
	NotePicture->SetVisibility(Picture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Picture)
	{
		FSlateBrush PictureBrush;
		PictureBrush.SetResourceObject(Picture);
		PictureBrush.ImageSize = FVector2f(RescueWidgetStyle::PictureSize);
		NotePicture->SetBrush(PictureBrush);
	}
	NoteTitleBlock->SetText(Title);
	NoteBodyBlock->SetText(Body);
	NotePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	NoteTimeLeft = Seconds;
}

void URescueWidget::SetMarks(const TArray<FRescueMark>& NewMarks)
{
	for (TPair<FName, FMarkView>& Pair : MarkViews)
	{
		Pair.Value.bWanted = false;
	}
	for (const FRescueMark& Mark : NewMarks)
	{
		FMarkView& View = MarkViews.FindOrAdd(Mark.MarkId);
		if (!View.Badge)
		{
			UBorder* Badge = WidgetTree->ConstructWidget<UBorder>();
			Badge->SetBrush(FSlateRoundedBoxBrush(RescueWidgetStyle::Panel, 7.0f, RescueWidgetStyle::Warm, 1.5f));
			Badge->SetPadding(FMargin(11.0f, 5.0f));
			UTextBlock* LabelBlock = MakeText(17, RescueWidgetStyle::Warm, TEXT("Bold"));
			LabelBlock->SetText(Mark.Label);
			Badge->SetContent(LabelBlock);
			Badge->SetRenderOpacity(0.0f);
			View.Badge = Badge;
			View.BadgeSlot = MarkLayer->AddChildToCanvas(Badge);
			if (View.BadgeSlot)
			{
				View.BadgeSlot->SetAutoSize(true);
				View.BadgeSlot->SetAlignment(FVector2D(0.5, 1.0));
			}
		}
		View.Location = Mark.Location;
		View.bWanted = true;
	}
}

void URescueWidget::UpdateMarks(float DeltaTime)
{
	using namespace RescueWidgetStyle;

	const APlayerController* Controller = GetOwningPlayer();
	const APlayerCameraManager* CameraManager = Controller ? Controller->PlayerCameraManager.Get() : nullptr;
	if (!CameraManager)
	{
		return;
	}

	const float ScreenBrightness = 1.0f - FMath::Clamp(CameraManager->FadeAmount, 0.0f, 1.0f);
	for (TPair<FName, FMarkView>& Pair : MarkViews)
	{
		FMarkView& View = Pair.Value;
		if (!View.Badge || !View.BadgeSlot)
		{
			continue;
		}

		const double Distance = FMath::Max(FVector::Dist(CameraManager->GetCameraLocation(), View.Location), 1.0);
		const float Nearness = static_cast<float>(FMath::Clamp((MarkFarDistance - Distance) / (MarkFarDistance - MarkClearDistance), 0.0, 1.0));
		View.Alpha = FMath::FInterpConstantTo(View.Alpha, View.bWanted ? Nearness : 0.0f, DeltaTime, MarkFadePerSecond);

		FVector2D ScreenPosition = FVector2D::ZeroVector;
		const bool bInFront = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Controller, View.Location, ScreenPosition, false);
		View.Badge->SetRenderOpacity(bInFront ? View.Alpha * ScreenBrightness : 0.0f);
		if (bInFront)
		{
			View.Badge->SetRenderScale(FVector2D(FMath::Clamp(MarkFullSizeDistance / Distance, MarkSmallestScale, 1.0)));
			View.BadgeSlot->SetPosition(ScreenPosition);
		}
	}
}

void URescueWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 글을 읽는 동안에는 다른 안내도 기다린다.
	auto CountDown = [this, InDeltaTime](float& TimeLeft, UBorder* Panel)
	{
		if (TimeLeft > 0.0f && !bPaperOpen)
		{
			TimeLeft -= InDeltaTime;
			Panel->SetRenderOpacity(FMath::Clamp(TimeLeft / 0.5f, 0.0f, 1.0f));
			if (TimeLeft <= 0.0f)
			{
				Panel->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	};
	CountDown(SpeechTimeLeft, SpeechPanel);
	CountDown(NoteTimeLeft, NotePanel);

	UpdateMarks(InDeltaTime);
	UpdatePaper(InDeltaTime);

	ShownSmoke = FMath::FInterpTo(ShownSmoke, WantedSmoke, InDeltaTime, 2.5f);
	SmokeCover->SetBrushColor(RescueWidgetStyle::Smoke.CopyWithNewOpacity(FMath::Max(ShownSmoke, Gust * 0.985f)));
}

#undef LOCTEXT_NAMESPACE
