#include "Story/ReturnHintWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Story/StoryFonts.h"

#define LOCTEXT_NAMESPACE "ReturnHintWidget"

void UReturnHintWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	const FLinearColor Paper(0.86f, 0.81f, 0.70f);
	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = RootCanvas;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.82f));
	Panel->SetPadding(FMargin(28.0f, 16.0f));
	if (UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(Panel))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.12f));
		PanelSlot->SetAlignment(FVector2D(0.5, 0.0));
		PanelSlot->SetAutoSize(true);
	}
	UVerticalBox* HintBox = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(HintBox);

	UTextBlock* HintBlock = WidgetTree->ConstructWidget<UTextBlock>();
	HintBlock->SetFont(StoryFonts::Make(StoryFonts::Book, 20.0f));
	HintBlock->SetColorAndOpacity(FSlateColor(Paper));
	HintBlock->SetText(LOCTEXT("Hint", "[M] 꾹 눌러 시작 화면으로 돌아갑니다"));
	HintBox->AddChildToVerticalBox(HintBlock);

	HeldBar = WidgetTree->ConstructWidget<UProgressBar>();
	HeldBar->SetFillColorAndOpacity(Paper);
	if (UVerticalBoxSlot* BarSlot = HintBox->AddChildToVerticalBox(HeldBar))
	{
		BarSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
	}
}

void UReturnHintWidget::SetHeldAmount(float NewAmount)
{
	if (HeldBar)
	{
		HeldBar->SetPercent(NewAmount);
	}
}

#undef LOCTEXT_NAMESPACE
