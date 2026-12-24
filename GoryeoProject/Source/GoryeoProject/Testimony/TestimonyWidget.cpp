#include "Testimony/TestimonyWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "TestimonyWidget"

namespace
{
	const FLinearColor PaperColor(0.86f, 0.81f, 0.70f);
	const FLinearColor MutedColor(0.55f, 0.51f, 0.43f);
	const FLinearColor PanelColor(0.012f, 0.010f, 0.008f, 0.88f);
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

	// 화면 아래: 증언 내용
	LinePanel = WidgetTree->ConstructWidget<UBorder>();
	LinePanel->SetBrushColor(PanelColor);
	LinePanel->SetPadding(FMargin(36.0f, 26.0f));
	if (UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(LinePanel))
	{
		PanelSlot->SetAnchors(FAnchors(0.2f, 1.0f, 0.8f, 1.0f));
		PanelSlot->SetAlignment(FVector2D(0.0, 1.0));
		PanelSlot->SetOffsets(FMargin(0.0f, -56.0f, 0.0f, 0.0f));
		PanelSlot->SetAutoSize(true);
	}

	UVerticalBox* LineBox = WidgetTree->ConstructWidget<UVerticalBox>();
	LinePanel->SetContent(LineBox);

	SpeakerBlock = MakeText(20, PaperColor, TEXT("Bold"));
	LineBox->AddChildToVerticalBox(SpeakerBlock);

	SourceBlock = MakeText(12, MutedColor);
	LineBox->AddChildToVerticalBox(SourceBlock);

	LineBlock = MakeText(22, PaperColor);
	LineBlock->SetAutoWrapText(true);
	if (UVerticalBoxSlot* LineSlot = LineBox->AddChildToVerticalBox(LineBlock))
	{
		LineSlot->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 16.0f));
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
	HintBlock->SetText(HintText);
	LinePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UTestimonyWidget::HideLine()
{
	LinePanel->SetVisibility(ESlateVisibility::Collapsed);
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
