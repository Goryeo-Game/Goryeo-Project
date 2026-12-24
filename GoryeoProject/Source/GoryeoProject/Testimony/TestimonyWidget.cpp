#include "Testimony/TestimonyWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/BorderSlot.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "TestimonyWidget"

namespace
{
	const FLinearColor PaperColor(0.86f, 0.81f, 0.70f);
	const FLinearColor MutedColor(0.55f, 0.51f, 0.43f);
	const FLinearColor PanelColor(0.012f, 0.010f, 0.008f, 0.90f);
	const FLinearColor RowColor(1.0f, 0.93f, 0.78f, 0.045f);
	const FLinearColor HighlightedRowColor(1.0f, 0.80f, 0.45f, 0.20f);
	const FLinearColor HighlightedTextColor(1.0f, 0.93f, 0.76f);
	const FLinearColor MarkColor(1.0f, 0.70f, 0.24f);

	constexpr float MarkFontSize = 40.0f;
	constexpr float MarkFadePerSecond = 4.0f;
	/** 이 거리(cm)까지는 제 크기로 보이고, 더 멀어지면 작아진다. */
	constexpr double MarkFullSizeDistance = 700.0;
	constexpr double MarkSmallestScale = 0.45;
}

UTextBlock* UTestimonyWidget::MakeText(int32 FontSize, const FLinearColor& TextColor, FName Typeface)
{
	UTextBlock* NewBlock = WidgetTree->ConstructWidget<UTextBlock>();
	// 편집기에서는 한글이 나온다. 게임으로 배포하기 전에는 한글 글꼴을 따로 넣어야 한다.
	NewBlock->SetFont(FCoreStyle::GetDefaultFontStyle(Typeface, static_cast<float>(FontSize)));
	NewBlock->SetColorAndOpacity(FSlateColor(TextColor));
	NewBlock->SetShadowOffset(FVector2D(1.0, 1.0));
	NewBlock->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
	return NewBlock;
}

void UTestimonyWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = RootCanvas;

	// 가장 뒤: 사람들 머리 위의 물음표
	MarkLayer = WidgetTree->ConstructWidget<UCanvasPanel>();
	MarkLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* LayerSlot = RootCanvas->AddChildToCanvas(MarkLayer))
	{
		LayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		LayerSlot->SetOffsets(FMargin(0.0f));
	}

	// 화면 가운데 조금 아래: 말 걸기 안내
	PromptBlock = MakeText(18, PaperColor);
	if (UCanvasPanelSlot* PromptSlot = RootCanvas->AddChildToCanvas(PromptBlock))
	{
		PromptSlot->SetAnchors(FAnchors(0.5f, 0.6f));
		PromptSlot->SetAlignment(FVector2D(0.5, 0.0));
		PromptSlot->SetAutoSize(true);
	}

	// 오른쪽 위: 이야기를 들은 사람 수
	HeardBlock = MakeText(16, PaperColor);
	if (UCanvasPanelSlot* HeardSlot = RootCanvas->AddChildToCanvas(HeardBlock))
	{
		HeardSlot->SetAnchors(FAnchors(1.0f, 0.0f));
		HeardSlot->SetAlignment(FVector2D(1.0, 0.0));
		HeardSlot->SetPosition(FVector2D(-40.0, 32.0));
		HeardSlot->SetAutoSize(true);
	}

	ChoiceCover = WidgetTree->ConstructWidget<UBorder>();
	ChoiceCover->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.18f));
	ChoiceCover->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* CoverSlot = RootCanvas->AddChildToCanvas(ChoiceCover))
	{
		CoverSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CoverSlot->SetOffsets(FMargin(0.0f));
	}

	// 화면 아래: 증언 내용
	LinePanel = WidgetTree->ConstructWidget<UBorder>();
	LinePanel->SetBrushColor(PanelColor);
	LinePanel->SetPadding(FMargin(34.0f, 22.0f));
	if (UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(LinePanel))
	{
		PanelSlot->SetAnchors(FAnchors(0.19f, 1.0f, 0.81f, 1.0f));
		PanelSlot->SetAlignment(FVector2D(0.0, 1.0));
		PanelSlot->SetOffsets(FMargin(0.0f, -44.0f, 0.0f, 0.0f));
		PanelSlot->SetAutoSize(true);
	}

	UVerticalBox* LineBox = WidgetTree->ConstructWidget<UVerticalBox>();
	LinePanel->SetContent(LineBox);

	// 첫 줄: 왼쪽에 이름, 오른쪽에 출처나 남은 횟수
	UHorizontalBox* HeaderBox = WidgetTree->ConstructWidget<UHorizontalBox>();
	LineBox->AddChildToVerticalBox(HeaderBox);

	SpeakerBlock = MakeText(20, PaperColor, TEXT("Bold"));
	if (UHorizontalBoxSlot* SpeakerSlot = HeaderBox->AddChildToHorizontalBox(SpeakerBlock))
	{
		SpeakerSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		SpeakerSlot->SetVerticalAlignment(VAlign_Center);
	}

	SourceBlock = MakeText(12, MutedColor);
	if (UHorizontalBoxSlot* SourceSlot = HeaderBox->AddChildToHorizontalBox(SourceBlock))
	{
		SourceSlot->SetVerticalAlignment(VAlign_Center);
	}

	LineBlock = MakeText(23, PaperColor);
	LineBlock->SetAutoWrapText(true);
	if (UVerticalBoxSlot* LineSlot = LineBox->AddChildToVerticalBox(LineBlock))
	{
		LineSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 14.0f));
	}

	ChoiceBox = WidgetTree->ConstructWidget<UVerticalBox>();
	ChoiceBox->SetVisibility(ESlateVisibility::Collapsed);
	if (UVerticalBoxSlot* ChoiceSlot = LineBox->AddChildToVerticalBox(ChoiceBox))
	{
		ChoiceSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}

	HintBlock = MakeText(14, MutedColor);
	if (UVerticalBoxSlot* HintSlot = LineBox->AddChildToVerticalBox(HintBlock))
	{
		HintSlot->SetHorizontalAlignment(HAlign_Right);
	}

	HidePrompt();
	HideLine();
	SetHeardCount(0, 0);
}

void UTestimonyWidget::ShowPrompt(const FText& PromptText)
{
	PromptBlock->SetText(PromptText);
	PromptBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UTestimonyWidget::HidePrompt()
{
	PromptBlock->SetVisibility(ESlateVisibility::Collapsed);
}

void UTestimonyWidget::ShowLine(const FText& SpeakerName, const FText& SourceNote, const FText& LineText, const FText& HintText)
{
	SpeakerBlock->SetText(SpeakerName);
	SourceBlock->SetText(SourceNote);
	LineBlock->SetText(LineText);
	LineBlock->SetColorAndOpacity(FSlateColor(PaperColor));
	LineBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
	HintBlock->SetText(HintText);
	LinePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UTestimonyWidget::HideLine()
{
	LinePanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UTestimonyWidget::ShowChoices(const FText& SpeakerName, const FText& LeftNote, const FText& LastLine, const TArray<FTestimonyChoice>& Choices)
{
	ChoiceBox->ClearChildren();
	ChoiceRows.Reset();
	HighlightedChoice = INDEX_NONE;
	for (const FTestimonyChoice& Choice : Choices)
	{
		AddChoiceRow(Choice);
	}

	SpeakerBlock->SetText(SpeakerName);
	SourceBlock->SetText(LeftNote);

	// 방금 들은 말을 흐리게 남겨 두어 무엇에 답하는지 잊지 않게 한다.
	LineBlock->SetText(LastLine);
	LineBlock->SetColorAndOpacity(FSlateColor(MutedColor));
	LineBlock->SetVisibility(LastLine.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);

	HintBlock->SetText(LOCTEXT("HintChoose", "숫자 키나 마우스로 고르기   ·   ↑ ↓ 로 옮기고 E로 고르기"));
	ChoiceBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	LinePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	ChoiceCover->SetVisibility(ESlateVisibility::Visible);
}

void UTestimonyWidget::AddChoiceRow(const FTestimonyChoice& Choice)
{
	FChoiceRow& Row = ChoiceRows.AddDefaulted_GetRef();
	Row.bLeave = Choice.bLeave;

	Row.Background = WidgetTree->ConstructWidget<UBorder>();
	Row.Background->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 3.0f, FVector2f(32.0f, 32.0f)));
	Row.Background->SetBrushColor(RowColor);
	Row.Background->SetPadding(FMargin(16.0f, 10.0f));
	if (UVerticalBoxSlot* RowSlot = ChoiceBox->AddChildToVerticalBox(Row.Background))
	{
		RowSlot->SetPadding(FMargin(0.0f, Choice.bLeave ? 14.0f : 6.0f, 0.0f, 0.0f));
	}

	UHorizontalBox* RowBox = WidgetTree->ConstructWidget<UHorizontalBox>();
	Row.Background->SetContent(RowBox);

	auto AddToRow = [RowBox](UWidget* Target, ESlateSizeRule::Type SizeRule, float RightPadding)
	{
		if (UHorizontalBoxSlot* CellSlot = RowBox->AddChildToHorizontalBox(Target))
		{
			CellSlot->SetSize(FSlateChildSize(SizeRule));
			CellSlot->SetPadding(FMargin(0.0f, 0.0f, RightPadding, 0.0f));
			CellSlot->SetVerticalAlignment(VAlign_Center);
		}
	};

	Row.KeyBlock = MakeText(18, MutedColor, TEXT("Bold"));
	Row.KeyBlock->SetText(FText::AsNumber(ChoiceRows.Num()));
	AddToRow(Row.KeyBlock, ESlateSizeRule::Automatic, 18.0f);

	Row.TextBlock = MakeText(21, Choice.bLeave ? MutedColor : PaperColor);
	Row.TextBlock->SetText(Choice.Text);
	Row.TextBlock->SetAutoWrapText(true);
	AddToRow(Row.TextBlock, ESlateSizeRule::Fill, 12.0f);

	if (!Choice.Note.IsEmpty())
	{
		UTextBlock* NoteBlock = MakeText(14, MutedColor);
		NoteBlock->SetText(Choice.Note);
		AddToRow(NoteBlock, ESlateSizeRule::Automatic, 0.0f);
	}
}

void UTestimonyWidget::HideChoices()
{
	ChoiceCover->SetVisibility(ESlateVisibility::Collapsed);
	ChoiceBox->SetVisibility(ESlateVisibility::Collapsed);
	HighlightedChoice = INDEX_NONE;
}

void UTestimonyWidget::MoveHighlight(int32 Step)
{
	if (ChoiceRows.IsEmpty())
	{
		return;
	}
	const int32 RowCount = ChoiceRows.Num();
	const int32 NewHighlight = HighlightedChoice == INDEX_NONE
		? (Step > 0 ? 0 : RowCount - 1)
		: (HighlightedChoice + Step + RowCount) % RowCount;
	SetHighlightedChoice(NewHighlight);
}

FReply UTestimonyWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return PickChoiceAt(InMouseEvent);
}

FReply UTestimonyWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return PickChoiceAt(InMouseEvent);
}

FReply UTestimonyWidget::PickChoiceAt(const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const int32 ChoiceIndex = FindChoiceAt(FVector2D(InMouseEvent.GetScreenSpacePosition()));
		if (ChoiceIndex != INDEX_NONE)
		{
			OnChoicePicked.ExecuteIfBound(ChoiceIndex);
		}
	}
	return FReply::Handled();
}

FReply UTestimonyWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 줄 밖으로 나가도 강조를 지우지 않아 키보드로 고른 줄이 흔들리지 않는다.
	const int32 ChoiceIndex = FindChoiceAt(FVector2D(InMouseEvent.GetScreenSpacePosition()));
	if (ChoiceIndex != INDEX_NONE)
	{
		SetHighlightedChoice(ChoiceIndex);
	}
	return FReply::Handled();
}

int32 UTestimonyWidget::FindChoiceAt(const FVector2D& ScreenPosition) const
{
	if (ChoiceCover->IsVisible())
	{
		for (int32 ChoiceIndex = 0; ChoiceIndex < ChoiceRows.Num(); ++ChoiceIndex)
		{
			if (ChoiceRows[ChoiceIndex].Background->GetCachedGeometry().IsUnderLocation(ScreenPosition))
			{
				return ChoiceIndex;
			}
		}
	}
	return INDEX_NONE;
}

void UTestimonyWidget::SetHighlightedChoice(int32 NewHighlightedChoice)
{
	if (HighlightedChoice == NewHighlightedChoice)
	{
		return;
	}
	HighlightedChoice = NewHighlightedChoice;
	for (int32 ChoiceIndex = 0; ChoiceIndex < ChoiceRows.Num(); ++ChoiceIndex)
	{
		const FChoiceRow& Row = ChoiceRows[ChoiceIndex];
		const bool bHighlighted = ChoiceIndex == HighlightedChoice;
		Row.Background->SetBrushColor(bHighlighted ? HighlightedRowColor : RowColor);
		Row.KeyBlock->SetColorAndOpacity(FSlateColor(bHighlighted ? HighlightedTextColor : MutedColor));
		Row.TextBlock->SetColorAndOpacity(FSlateColor(bHighlighted ? HighlightedTextColor : Row.bLeave ? MutedColor : PaperColor));
	}
}

void UTestimonyWidget::SetHeardCount(int32 HeardCount, int32 TotalCount)
{
	if (TotalCount <= 0)
	{
		HeardBlock->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	HeardBlock->SetText(FText::Format(LOCTEXT("HeardCount", "들은 이야기 {0} / {1}    [R] 기록책"), HeardCount, TotalCount));
	HeardBlock->SetVisibility(ESlateVisibility::HitTestInvisible);
}

UTestimonyWidget::FMarkView& UTestimonyWidget::FindOrAddMarkView(FName WitnessId)
{
	FMarkView& View = MarkViews.FindOrAdd(WitnessId);
	if (!View.Block)
	{
		FSlateFontInfo MarkFont = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), MarkFontSize);
		MarkFont.OutlineSettings = FFontOutlineSettings(2, FLinearColor(0.0f, 0.0f, 0.0f, 0.85f));

		View.Block = MakeText(FMath::RoundToInt32(MarkFontSize), MarkColor, TEXT("Bold"));
		View.Block->SetFont(MarkFont);
		View.Block->SetText(INVTEXT("?"));
		View.Block->SetRenderTransformPivot(FVector2D(0.5, 1.0));
		View.Block->SetRenderOpacity(0.0f);
		View.BlockSlot = MarkLayer->AddChildToCanvas(View.Block);
		if (View.BlockSlot)
		{
			View.BlockSlot->SetAlignment(FVector2D(0.5, 1.0));
			View.BlockSlot->SetAutoSize(true);
		}
	}
	return View;
}

void UTestimonyWidget::SetUnheardMarks(const TArray<FUnheardMark>& NewMarks)
{
	for (TPair<FName, FMarkView>& Pair : MarkViews)
	{
		Pair.Value.bWanted = false;
	}
	for (const FUnheardMark& Mark : NewMarks)
	{
		FMarkView& View = FindOrAddMarkView(Mark.WitnessId);
		View.Location = Mark.Location;
		View.bWanted = true;
	}
}

void UTestimonyWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const APlayerController* Controller = GetOwningPlayer();
	const APlayerCameraManager* CameraManager = Controller ? Controller->PlayerCameraManager.Get() : nullptr;
	if (!CameraManager)
	{
		return;
	}

	// 화면이 어둠에서 밝아질 때 물음표만 먼저 떠 있지 않게 한다.
	const float ScreenBrightness = 1.0f - FMath::Clamp(CameraManager->FadeAmount, 0.0f, 1.0f);
	const FVector CameraLocation = CameraManager->GetCameraLocation();

	for (TPair<FName, FMarkView>& Pair : MarkViews)
	{
		FMarkView& View = Pair.Value;
		if (!View.Block || !View.BlockSlot)
		{
			continue;
		}

		View.Alpha = FMath::FInterpConstantTo(View.Alpha, View.bWanted ? 1.0f : 0.0f, InDeltaTime, MarkFadePerSecond);

		FVector2D ScreenPosition = FVector2D::ZeroVector;
		const bool bInFront = UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(Controller, View.Location, ScreenPosition, false);
		View.Block->SetRenderOpacity(bInFront ? View.Alpha * ScreenBrightness : 0.0f);
		if (bInFront)
		{
			const double Distance = FMath::Max(FVector::Dist(CameraLocation, View.Location), 1.0);
			const double MarkScale = FMath::Clamp(MarkFullSizeDistance / Distance, MarkSmallestScale, 1.0);
			View.Block->SetRenderScale(FVector2D(MarkScale));
			View.BlockSlot->SetPosition(ScreenPosition);
		}
	}
}

#undef LOCTEXT_NAMESPACE
