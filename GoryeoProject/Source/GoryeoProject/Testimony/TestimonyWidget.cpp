#include "Testimony/TestimonyWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "TestimonyWidget"

namespace
{
	const FLinearColor PaperColor(0.86f, 0.81f, 0.70f);
	const FLinearColor MutedColor(0.55f, 0.51f, 0.43f);
	const FLinearColor PanelColor(0.012f, 0.010f, 0.008f, 0.88f);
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

#undef LOCTEXT_NAMESPACE
