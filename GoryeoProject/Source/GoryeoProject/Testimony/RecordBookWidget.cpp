#include "Testimony/RecordBookWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "RecordBookWidget"

namespace RecordBookStyle
{
	const FLinearColor Night(0.006f, 0.005f, 0.004f);
	const FLinearColor Light(0.86f, 0.81f, 0.70f);
	const FLinearColor Muted(0.42f, 0.38f, 0.32f);
	const FLinearColor Seal(0.62f, 0.10f, 0.06f);
	const FLinearColor Skin(0.55f, 0.38f, 0.27f);
	const FLinearColor Paper(0.62f, 0.54f, 0.40f);
	const FLinearColor Ink(0.020f, 0.016f, 0.012f);
	const FLinearColor FadedInk(0.020f, 0.016f, 0.012f, 0.50f);

	constexpr float FadePerSecond = 2.2f;
}

UTextBlock* URecordBookWidget::MakeText(int32 FontSize, const FLinearColor& TextColor, FName Typeface)
{
	UTextBlock* NewBlock = WidgetTree->ConstructWidget<UTextBlock>();
	NewBlock->SetFont(FCoreStyle::GetDefaultFontStyle(Typeface, static_cast<float>(FontSize)));
	NewBlock->SetColorAndOpacity(FSlateColor(TextColor));
	return NewBlock;
}

void URecordBookWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = RootCanvas;

	// 화면 전체를 덮는 어둠. 마우스 입력은 여기서 받는다.
	UBorder* NightCover = WidgetTree->ConstructWidget<UBorder>();
	NightCover->SetBrushColor(RecordBookStyle::Night);
	NightCover->SetVisibility(ESlateVisibility::Visible);
	if (UCanvasPanelSlot* CoverSlot = RootCanvas->AddChildToCanvas(NightCover))
	{
		CoverSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		CoverSlot->SetOffsets(FMargin(0.0f));
	}

	BuildPeopleScene(RootCanvas);
	BuildSealedScene(RootCanvas);
	SetRenderOpacity(0.0f);
}

void URecordBookWidget::BuildPeopleScene(UCanvasPanel* RootCanvas)
{
	PeopleScene = WidgetTree->ConstructWidget<UCanvasPanel>();
	PeopleScene->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (UCanvasPanelSlot* SceneSlot = RootCanvas->AddChildToCanvas(PeopleScene))
	{
		SceneSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		SceneSlot->SetOffsets(FMargin(0.0f));
	}

	auto PlaceAt = [this](UWidget* Target, float AnchorX, float AnchorY, float AlignX)
	{
		if (UCanvasPanelSlot* TargetSlot = PeopleScene->AddChildToCanvas(Target))
		{
			TargetSlot->SetAnchors(FAnchors(AnchorX, AnchorY));
			TargetSlot->SetAlignment(FVector2D(AlignX, 0.0));
			TargetSlot->SetAutoSize(true);
		}
	};

	UTextBlock* TitleBlock = MakeText(30, RecordBookStyle::Light, TEXT("Bold"));
	TitleBlock->SetText(LOCTEXT("ChoosingTitle", "누구의 이야기를 남길까"));
	PlaceAt(TitleBlock, 0.5f, 0.08f, 0.5f);

	PaperBlock = MakeText(17, RecordBookStyle::Muted);
	PlaceAt(PaperBlock, 0.5f, 0.145f, 0.5f);

	PeopleBox = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (UCanvasPanelSlot* PeopleSlot = PeopleScene->AddChildToCanvas(PeopleBox))
	{
		PeopleSlot->SetAnchors(FAnchors(0.08f, 0.23f, 0.92f, 0.74f));
		PeopleSlot->SetOffsets(FMargin(0.0f));
	}

	// 가리키거나 고른 사람의 글이 책에 어떻게 남는지 미리 보여 준다.
	PreviewBlock = MakeText(18, RecordBookStyle::Light);
	PreviewBlock->SetAutoWrapText(true);
	PreviewBlock->SetJustification(ETextJustify::Center);
	if (UCanvasPanelSlot* PreviewSlot = PeopleScene->AddChildToCanvas(PreviewBlock))
	{
		PreviewSlot->SetAnchors(FAnchors(0.2f, 0.77f, 0.8f, 0.77f));
		PreviewSlot->SetOffsets(FMargin(0.0f));
		PreviewSlot->SetAutoSize(true);
	}

	BackBlock = MakeText(19, RecordBookStyle::Light);
	BackBlock->SetText(LOCTEXT("Back", "더 둘러보기"));
	PlaceAt(BackBlock, 0.40f, 0.89f, 0.5f);

	ConfirmBlock = MakeText(19, RecordBookStyle::Muted, TEXT("Bold"));
	ConfirmBlock->SetText(LOCTEXT("Confirm", "책에 적기"));
	PlaceAt(ConfirmBlock, 0.60f, 0.89f, 0.5f);
}

void URecordBookWidget::BuildSealedScene(UCanvasPanel* RootCanvas)
{
	SealedScene = WidgetTree->ConstructWidget<UBorder>();
	SealedScene->SetBrushColor(RecordBookStyle::Paper);
	SealedScene->SetPadding(FMargin(56.0f, 48.0f));
	SealedScene->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* SceneSlot = RootCanvas->AddChildToCanvas(SealedScene))
	{
		SceneSlot->SetAnchors(FAnchors(0.26f, 0.5f, 0.74f, 0.5f));
		SceneSlot->SetAlignment(FVector2D(0.0, 0.5));
		SceneSlot->SetOffsets(FMargin(0.0f));
		SceneSlot->SetAutoSize(true);
	}

	UVerticalBox* PageBox = WidgetTree->ConstructWidget<UVerticalBox>();
	SealedScene->SetContent(PageBox);

	UTextBlock* TitleBlock = MakeText(26, RecordBookStyle::Ink, TEXT("Bold"));
	TitleBlock->SetText(LOCTEXT("SealedTitle", "책에 남은 이야기"));
	PageBox->AddChildToVerticalBox(TitleBlock);

	SealedBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UVerticalBoxSlot* SealedSlot = PageBox->AddChildToVerticalBox(SealedBox))
	{
		SealedSlot->SetPadding(FMargin(0.0f, 22.0f));
	}

	CloseBlock = MakeText(17, RecordBookStyle::Ink, TEXT("Bold"));
	CloseBlock->SetText(LOCTEXT("Close", "책을 덮는다"));
	if (UVerticalBoxSlot* CloseSlot = PageBox->AddChildToVerticalBox(CloseBlock))
	{
		CloseSlot->SetHorizontalAlignment(HAlign_Right);
	}
}

void URecordBookWidget::BuildColumns()
{
	PeopleBox->ClearChildren();
	Columns.Reset();

	for (const FRecordPersonView& Person : People)
	{
		FPersonColumn& Column = Columns.AddDefaulted_GetRef();

		UVerticalBox* ColumnBox = WidgetTree->ConstructWidget<UVerticalBox>();
		Column.Area = ColumnBox;
		if (UHorizontalBoxSlot* ColumnSlot = PeopleBox->AddChildToHorizontalBox(ColumnBox))
		{
			ColumnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ColumnSlot->SetPadding(FMargin(12.0f, 0.0f));
		}

		auto AddCentered = [ColumnBox](UWidget* Target, float TopPadding)
		{
			if (UVerticalBoxSlot* TargetSlot = ColumnBox->AddChildToVerticalBox(Target))
			{
				TargetSlot->SetHorizontalAlignment(HAlign_Center);
				TargetSlot->SetPadding(FMargin(0.0f, TopPadding, 0.0f, 0.0f));
			}
		};

		// 인물 모델이 생기기 전까지 쓰는 사람 모양
		UVerticalBox* FigureBox = WidgetTree->ConstructWidget<UVerticalBox>();
		Column.Figure = FigureBox;
		AddCentered(FigureBox, 0.0f);

		Column.Head = WidgetTree->ConstructWidget<UImage>();
		Column.Head->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 36.0f, FVector2f(72.0f, 72.0f)));
		if (UVerticalBoxSlot* HeadSlot = FigureBox->AddChildToVerticalBox(Column.Head))
		{
			HeadSlot->SetHorizontalAlignment(HAlign_Center);
		}

		Column.Body = WidgetTree->ConstructWidget<UImage>();
		Column.Body->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, FVector4(58.0f, 58.0f, 0.0f, 0.0f), FVector2f(128.0f, 190.0f)));
		if (UVerticalBoxSlot* BodySlot = FigureBox->AddChildToVerticalBox(Column.Body))
		{
			BodySlot->SetHorizontalAlignment(HAlign_Center);
			BodySlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
		}

		Column.NameBlock = MakeText(20, RecordBookStyle::Light, TEXT("Bold"));
		Column.NameBlock->SetText(Person.Testimony.DisplayName);
		AddCentered(Column.NameBlock, 20.0f);

		Column.StateBlock = MakeText(16, RecordBookStyle::Muted);
		AddCentered(Column.StateBlock, 6.0f);

		if (Person.Testimony.bDangerousTruth)
		{
			Column.PlainBlock = MakeText(16, RecordBookStyle::Muted);
			Column.PlainBlock->SetText(LOCTEXT("MethodPlain", "들은 그대로 적기"));
			AddCentered(Column.PlainBlock, 14.0f);

			Column.MaskedBlock = MakeText(16, RecordBookStyle::Muted);
			Column.MaskedBlock->SetText(LOCTEXT("MethodMasked", "이름을 가리고 적기"));
			AddCentered(Column.MaskedBlock, 10.0f);
		}
	}
}

void URecordBookWidget::ShowPeople(const TArray<FRecordPersonView>& NewPeople, int32 PaperLeft)
{
	bool bSamePeople = Columns.Num() == NewPeople.Num() && People.Num() == NewPeople.Num();
	for (int32 PersonIndex = 0; bSamePeople && PersonIndex < NewPeople.Num(); ++PersonIndex)
	{
		bSamePeople = People[PersonIndex].Testimony.WitnessId == NewPeople[PersonIndex].Testimony.WitnessId;
	}

	People = NewPeople;
	RemainingPaper = PaperLeft;
	if (!bSamePeople)
	{
		HoveredPerson = INDEX_NONE;
		BuildColumns();
	}

	bSealedVisible = false;
	bSwitchPending = false;
	PeopleScene->SetVisibility(ESlateVisibility::HitTestInvisible);
	SealedScene->SetVisibility(ESlateVisibility::Collapsed);
	RefreshPeople();
}

void URecordBookWidget::RefreshPeople()
{
	const bool bReady = RemainingPaper <= 0;
	PaperBlock->SetText(bReady
		? LOCTEXT("PaperUsed", "종이를 모두 썼습니다. 적고 나면 되돌릴 수 없습니다.")
		: FText::Format(LOCTEXT("PaperLeft", "남은 종이 {0}장"), RemainingPaper));
	ConfirmBlock->SetColorAndOpacity(FSlateColor(bReady ? RecordBookStyle::Light : RecordBookStyle::Muted));

	for (int32 PersonIndex = 0; PersonIndex < Columns.Num(); ++PersonIndex)
	{
		const FRecordPersonView& Person = People[PersonIndex];
		const FPersonColumn& Column = Columns[PersonIndex];
		const bool bChosen = Person.Choice != ERecordChoice::None;
		const bool bHovered = PersonIndex == HoveredPerson && Person.bHeard;

		// 고른 사람은 환하게, 가리킨 사람은 조금 밝게, 나머지는 어둡게
		const float Brightness = bChosen ? 1.0f : bHovered ? 0.72f : Person.bHeard ? 0.38f : 0.12f;
		Column.Head->SetColorAndOpacity(RecordBookStyle::Skin.CopyWithNewOpacity(Brightness));
		Column.Body->SetColorAndOpacity(Person.Testimony.PlaceholderColor.CopyWithNewOpacity(Brightness));
		Column.NameBlock->SetRenderOpacity(FMath::Max(Brightness, 0.45f));

		FText StateText;
		if (!Person.bHeard)
		{
			StateText = LOCTEXT("StateUnheard", "아직 이야기를 듣지 못했다");
		}
		else if (bChosen)
		{
			StateText = LOCTEXT("StateChosen", "책에 남긴다");
		}
		else if (bHovered && bReady)
		{
			StateText = LOCTEXT("StateNoPaper", "종이가 없다");
		}
		Column.StateBlock->SetText(StateText);
		Column.StateBlock->SetColorAndOpacity(FSlateColor(bChosen ? RecordBookStyle::Light : RecordBookStyle::Muted));

		if (Column.PlainBlock && Column.MaskedBlock)
		{
			const ESlateVisibility MethodVisibility = bChosen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
			Column.PlainBlock->SetVisibility(MethodVisibility);
			Column.MaskedBlock->SetVisibility(MethodVisibility);
			Column.PlainBlock->SetColorAndOpacity(FSlateColor(Person.Choice == ERecordChoice::Plain ? RecordBookStyle::Seal : RecordBookStyle::Muted));
			Column.MaskedBlock->SetColorAndOpacity(FSlateColor(Person.Choice == ERecordChoice::Masked ? RecordBookStyle::Light : RecordBookStyle::Muted));
		}
	}

	FText PreviewText;
	if (People.IsValidIndex(HoveredPerson) && People[HoveredPerson].bHeard)
	{
		const FRecordPersonView& Person = People[HoveredPerson];
		PreviewText = Person.Choice == ERecordChoice::Masked ? Person.Testimony.MaskedRecord : Person.Testimony.PlainRecord;
	}
	PreviewBlock->SetText(PreviewText);
}

void URecordBookWidget::ShowSealedPage(const TArray<FText>& WrittenRecords, int32 BlankCount)
{
	SealedBox->ClearChildren();

	auto AddEntry = [this](const FText& EntryText, const FLinearColor& EntryColor)
	{
		UTextBlock* EntryBlock = MakeText(19, EntryColor);
		EntryBlock->SetAutoWrapText(true);
		EntryBlock->SetText(EntryText);
		if (UVerticalBoxSlot* EntrySlot = SealedBox->AddChildToVerticalBox(EntryBlock))
		{
			EntrySlot->SetPadding(FMargin(0.0f, 10.0f));
		}
	};

	for (const FText& WrittenRecord : WrittenRecords)
	{
		AddEntry(WrittenRecord, RecordBookStyle::Ink);
	}
	// 남기지 못한 사람은 이름 없이 빈 줄로 둔다.
	for (int32 BlankIndex = 0; BlankIndex < BlankCount; ++BlankIndex)
	{
		AddEntry(LOCTEXT("BlankLine", "____________________________"), RecordBookStyle::FadedInk);
	}

	if (ScreenAlpha > 0.0f && !bSealedVisible)
	{
		bSwitchPending = true;
	}
	else
	{
		SwitchToSealedScene();
	}
}

void URecordBookWidget::SwitchToSealedScene()
{
	bSwitchPending = false;
	bSealedVisible = true;
	PeopleScene->SetVisibility(ESlateVisibility::Collapsed);
	SealedScene->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URecordBookWidget::FadeIn()
{
	if (!bOnScreen)
	{
		bOnScreen = true;
		AddToViewport(10);
	}
	ScreenTarget = 1.0f;
}

void URecordBookWidget::FadeOut()
{
	ScreenTarget = 0.0f;
}

void URecordBookWidget::RemoveNow()
{
	ScreenAlpha = 0.0f;
	ScreenTarget = 0.0f;
	SetRenderOpacity(0.0f);
	if (bOnScreen)
	{
		bOnScreen = false;
		RemoveFromParent();
	}
}

void URecordBookWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const float FadeStep = RecordBookStyle::FadePerSecond * InDeltaTime;

	// 장면 전환: 사람들이 어둠 속으로 사라진 뒤 책장이 나타난다.
	SceneAlpha = FMath::Clamp(SceneAlpha + (bSwitchPending ? -FadeStep : FadeStep), 0.0f, 1.0f);
	if (bSwitchPending && SceneAlpha <= 0.0f)
	{
		SwitchToSealedScene();
	}
	PeopleScene->SetRenderOpacity(SceneAlpha);
	SealedScene->SetRenderOpacity(SceneAlpha);

	ScreenAlpha = FMath::FInterpConstantTo(ScreenAlpha, ScreenTarget, InDeltaTime, RecordBookStyle::FadePerSecond);
	SetRenderOpacity(ScreenAlpha);

	if (ScreenTarget <= 0.0f && ScreenAlpha <= 0.0f)
	{
		RemoveNow();
	}
}

FReply URecordBookWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	return HandleClick(InMouseEvent);
}

FReply URecordBookWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 빠르게 두 번 누르면 두 번째 클릭이 이쪽으로 들어온다.
	return HandleClick(InMouseEvent);
}

FReply URecordBookWidget::HandleClick(const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || ScreenTarget <= 0.0f || bSwitchPending)
	{
		return FReply::Handled();
	}

	const FVector2D ClickPosition(InMouseEvent.GetScreenSpacePosition());

	if (bSealedVisible)
	{
		if (IsPointInside(CloseBlock, ClickPosition))
		{
			OnBackPicked.ExecuteIfBound();
		}
		return FReply::Handled();
	}

	if (IsPointInside(BackBlock, ClickPosition))
	{
		OnBackPicked.ExecuteIfBound();
		return FReply::Handled();
	}
	if (IsPointInside(ConfirmBlock, ClickPosition))
	{
		OnConfirmPicked.ExecuteIfBound();
		return FReply::Handled();
	}

	const int32 PersonIndex = FindPersonAt(ClickPosition);
	if (PersonIndex != INDEX_NONE)
	{
		const FPersonColumn& Column = Columns[PersonIndex];
		const bool bCanPickMethod = Column.PlainBlock && Column.MaskedBlock && People[PersonIndex].Choice != ERecordChoice::None;
		if (bCanPickMethod && IsPointInside(Column.PlainBlock, ClickPosition))
		{
			OnMethodPicked.ExecuteIfBound(PersonIndex, ERecordChoice::Plain);
		}
		else if (bCanPickMethod && IsPointInside(Column.MaskedBlock, ClickPosition))
		{
			OnMethodPicked.ExecuteIfBound(PersonIndex, ERecordChoice::Masked);
		}
		else
		{
			OnPersonPicked.ExecuteIfBound(PersonIndex);
		}
	}
	return FReply::Handled();
}

FReply URecordBookWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bSealedVisible)
	{
		const int32 NewHoveredPerson = FindPersonAt(FVector2D(InMouseEvent.GetScreenSpacePosition()));
		if (NewHoveredPerson != HoveredPerson)
		{
			HoveredPerson = NewHoveredPerson;
			RefreshPeople();
		}
	}
	return FReply::Handled();
}

int32 URecordBookWidget::FindPersonAt(const FVector2D& ScreenPosition) const
{
	for (int32 PersonIndex = 0; PersonIndex < Columns.Num(); ++PersonIndex)
	{
		if (IsPointInside(Columns[PersonIndex].Area, ScreenPosition))
		{
			return PersonIndex;
		}
	}
	return INDEX_NONE;
}

bool URecordBookWidget::IsPointInside(const UWidget* Target, const FVector2D& ScreenPosition) const
{
	return Target && Target->GetCachedGeometry().IsUnderLocation(ScreenPosition);
}

#undef LOCTEXT_NAMESPACE
