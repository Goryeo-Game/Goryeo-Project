#include "Story/PassingDaysWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Story/StoryFonts.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "PassingDaysWidget"

namespace PassingDaysStyle
{
	const FLinearColor Ink(0.86f, 0.81f, 0.70f);
	const FLinearColor Muted(0.42f, 0.38f, 0.32f);
	constexpr float NameFontSize = 19.0f;
	constexpr float LetterFontSize = 46.0f;
	constexpr float WordGap = 13.0f;
	constexpr float DayGap = 58.0f;
	constexpr float PastDayOpacity = 0.36f;
	constexpr float OpacityPerSecond = 0.9f;
}

void UPassingDaysWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = RootCanvas;

	Cover = WidgetTree->ConstructWidget<UBorder>();
	Cover->SetBrushColor(FLinearColor::Black);
	Cover->SetRenderOpacity(0.0f);
	if (UCanvasPanelSlot* CoverSlot = RootCanvas->AddChildToCanvas(Cover))
	{
		CoverSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CoverSlot->SetOffsets(FMargin(0.0f));
	}

	DayBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* DaySlot = RootCanvas->AddChildToCanvas(DayBox))
	{
		DaySlot->SetAnchors(FAnchors(0.5f, 0.47f));
		DaySlot->SetAlignment(FVector2D(0.5, 0.5));
		DaySlot->SetAutoSize(true);
	}

	HintBlock = WidgetTree->ConstructWidget<UTextBlock>();
	HintBlock->SetFont(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 14.0f));
	HintBlock->SetColorAndOpacity(FSlateColor(PassingDaysStyle::Muted));
	HintBlock->SetText(LOCTEXT("Hint", "[E] 넘기기"));
	HintBlock->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* HintSlot = RootCanvas->AddChildToCanvas(HintBlock))
	{
		HintSlot->SetAnchors(FAnchors(1.0f, 1.0f));
		HintSlot->SetAlignment(FVector2D(1.0, 1.0));
		HintSlot->SetPosition(FVector2D(-48.0, -40.0));
		HintSlot->SetAutoSize(true);
	}
}

void UPassingDaysWidget::SetDays(const TArray<FStoryDay>& NewDays)
{
	DayBox->ClearChildren();
	DayViews.Reset();
	for (const FStoryDay& Day : NewDays)
	{
		FDayView& View = DayViews.AddDefaulted_GetRef();
		View.Area = WidgetTree->ConstructWidget<UVerticalBox>();
		View.Area->SetRenderOpacity(0.0f);
		if (UVerticalBoxSlot* AreaSlot = DayBox->AddChildToVerticalBox(View.Area))
		{
			AreaSlot->SetPadding(FMargin(0.0f, DayViews.Num() > 1 ? PassingDaysStyle::DayGap : 0.0f, 0.0f, 0.0f));
		}

		View.NameBlock = WidgetTree->ConstructWidget<UTextBlock>();
		View.NameBlock->SetFont(StoryFonts::Make(StoryFonts::Book, PassingDaysStyle::NameFontSize));
		View.NameBlock->SetColorAndOpacity(FSlateColor(PassingDaysStyle::Muted));
		View.NameBlock->SetText(Day.DayName);
		if (UVerticalBoxSlot* NameSlot = View.Area->AddChildToVerticalBox(View.NameBlock))
		{
			NameSlot->SetPadding(FMargin(4.0f, 0.0f, 0.0f, 6.0f));
		}
		for (const FText& Row : Day.Rows)
		{
			AddRow(View, Row.ToString());
		}
	}
}

void UPassingDaysWidget::AddRow(FDayView& View, const FString& RowText)
{
	// 글자가 하나씩 번지듯 나타나게 하려고 글자마다 따로 둔다. 자리는 처음부터 차지한다.
	UHorizontalBox* RowBox = WidgetTree->ConstructWidget<UHorizontalBox>();
	View.Area->AddChildToVerticalBox(RowBox);
	float GapBefore = 0.0f;
	for (const TCHAR Letter : RowText)
	{
		if (FChar::IsWhitespace(Letter))
		{
			GapBefore = PassingDaysStyle::WordGap;
			continue;
		}

		UTextBlock* LetterBlock = WidgetTree->ConstructWidget<UTextBlock>();
		LetterBlock->SetFont(StoryFonts::Make(StoryFonts::Brush, PassingDaysStyle::LetterFontSize));
		LetterBlock->SetColorAndOpacity(FSlateColor(PassingDaysStyle::Ink));
		LetterBlock->SetText(FText::FromString(FString::Chr(Letter)));
		LetterBlock->SetRenderOpacity(0.0f);
		if (UHorizontalBoxSlot* LetterSlot = RowBox->AddChildToHorizontalBox(LetterBlock))
		{
			LetterSlot->SetPadding(FMargin(GapBefore, 0.0f, 0.0f, 0.0f));
		}
		View.Letters.Add(LetterBlock);
		GapBefore = 0.0f;
	}
}

void UPassingDaysWidget::SetCover(float CoverAmount)
{
	Cover->SetRenderOpacity(CoverAmount);
}

void UPassingDaysWidget::SetTextAmount(float TextAmount)
{
	DayBox->SetRenderOpacity(TextAmount);
}

void UPassingDaysWidget::ShowLetters(int32 DayIndex, float LetterCount)
{
	if (!DayViews.IsValidIndex(DayIndex))
	{
		return;
	}
	const TArray<UTextBlock*>& Letters = DayViews[DayIndex].Letters;
	// 먹이 번지는 동안 다음 글자가 이어서 나타난다.
	constexpr float SoftLetters = 2.2f;
	for (int32 LetterIndex = 0; LetterIndex < Letters.Num(); ++LetterIndex)
	{
		Letters[LetterIndex]->SetRenderOpacity(FMath::Clamp((LetterCount - LetterIndex) / SoftLetters, 0.0f, 1.0f));
	}
}

void UPassingDaysWidget::SetCurrentDay(int32 DayIndex)
{
	CurrentDay = DayIndex;
}

void UPassingDaysWidget::SetHintVisible(bool bNewVisible)
{
	HintBlock->SetVisibility(bNewVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

int32 UPassingDaysWidget::GetLetterCount(int32 DayIndex) const
{
	return DayViews.IsValidIndex(DayIndex) ? DayViews[DayIndex].Letters.Num() : 0;
}

bool UPassingDaysWidget::IsSentenceEnd(int32 DayIndex, int32 LetterIndex) const
{
	return DayViews.IsValidIndex(DayIndex) && DayViews[DayIndex].Letters.IsValidIndex(LetterIndex)
		&& DayViews[DayIndex].Letters[LetterIndex]->GetText().ToString() == TEXT(".");
}

void UPassingDaysWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	for (int32 DayIndex = 0; DayIndex < DayViews.Num(); ++DayIndex)
	{
		FDayView& View = DayViews[DayIndex];
		const float WantedOpacity = DayIndex == CurrentDay ? 1.0f : DayIndex < CurrentDay ? PassingDaysStyle::PastDayOpacity : 0.0f;
		View.Opacity = FMath::FInterpConstantTo(View.Opacity, WantedOpacity, InDeltaTime, PassingDaysStyle::OpacityPerSecond);
		View.Area->SetRenderOpacity(View.Opacity);
	}
}

#undef LOCTEXT_NAMESPACE
