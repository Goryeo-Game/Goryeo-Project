#include "Testimony/RecordBookWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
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
#include "Fonts/CompositeFont.h"
#include "Fonts/SlateFontInfo.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "World/PlaceMaterials.h"

#define LOCTEXT_NAMESPACE "RecordBookWidget"

namespace RecordBookStyle
{
	const FLinearColor Night(0.006f, 0.005f, 0.004f);
	const FLinearColor Light(0.86f, 0.81f, 0.70f);
	const FLinearColor Muted(0.42f, 0.38f, 0.32f);
	const FLinearColor Seal(0.62f, 0.10f, 0.06f);
	const FLinearColor Skin(0.55f, 0.38f, 0.27f);
	const FLinearColor Paper(0.62f, 0.54f, 0.40f);

	constexpr float FadePerSecond = 2.2f;

	const FVector2f PortraitSize(300.0f, 400.0f);
}

/** 펼친 옛 책의 자리. tools/scene/book.py가 그린 그림의 픽셀과 같다. */
namespace OldBook
{
	const FVector2f PictureSize(1920.0f, 1080.0f);
	const FLinearColor BrushInk(0.012f, 0.009f, 0.007f, 0.92f);

	constexpr int32 ColumnsPerPage = 10;
	constexpr int32 ColumnCount = ColumnsPerPage * 2;
	constexpr double ColumnWidth = 58.0;
	constexpr double RightPageEdge = 1610.0;
	constexpr double LeftPageEdge = 890.0;
	constexpr double TextTop = 182.0;
	constexpr double TextHeight = 686.0;

	constexpr double TextCell = 42.0;
	constexpr double TitleCell = 50.0;
	constexpr float TextFontSize = 28.0f;
	constexpr float TitleFontSize = 32.0f;
	/** 띄어쓰기의 크기. 글자 한 칸이 1이다. */
	constexpr double WordGap = 0.4;

	/** 0번 줄이 오른쪽 끝이고, 왼쪽으로 갈수록 커진다. */
	double GetColumnCenter(int32 ColumnIndex)
	{
		const double PageEdge = ColumnIndex < ColumnsPerPage ? RightPageEdge : LeftPageEdge;
		return PageEdge - (ColumnIndex % ColumnsPerPage + 0.5) * ColumnWidth;
	}

	bool IsSmallStop(TCHAR Letter)
	{
		return Letter == TEXT('.') || Letter == TEXT(',');
	}

	/** 송명체 (SIL OFL 1.1). 파일이 없으면 기본 글꼴을 쓴다. */
	FSlateFontInfo MakeFont(float FontSize)
	{
		static TSharedPtr<const FCompositeFont> BookFont;
		if (!BookFont.IsValid())
		{
			const FString FontPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("SceneData/Fonts/SongMyung-Regular.ttf"));
			if (!FPaths::FileExists(FontPath))
			{
				return FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), FontSize);
			}
			BookFont = MakeShared<FCompositeFont>(NAME_None, FontPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
		}
		return FSlateFontInfo(BookFont, FontSize);
	}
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
		PeopleSlot->SetAnchors(FAnchors(0.06f, 0.185f, 0.94f, 0.75f));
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
	// 펼친 책 그림과 글자의 자리가 어긋나지 않도록, 그림 크기 그대로 짠 뒤 통째로 늘이거나 줄인다.
	SealedScene = WidgetTree->ConstructWidget<UScaleBox>();
	SealedScene->SetStretch(EStretch::ScaleToFit);
	SealedScene->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* SceneSlot = RootCanvas->AddChildToCanvas(SealedScene))
	{
		SceneSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		SceneSlot->SetOffsets(FMargin(0.0f));
	}

	USizeBox* PictureBox = WidgetTree->ConstructWidget<USizeBox>();
	PictureBox->SetWidthOverride(OldBook::PictureSize.X);
	PictureBox->SetHeightOverride(OldBook::PictureSize.Y);
	SealedScene->AddChild(PictureBox);

	UCanvasPanel* PictureCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	PictureBox->AddChild(PictureCanvas);

	UImage* BookImage = WidgetTree->ConstructWidget<UImage>();
	if (UTexture2D* BookTexture = PlaceMaterials::LoadPicture(TEXT("Portraits/RecordBook.png")))
	{
		FSlateBrush BookBrush;
		BookBrush.SetResourceObject(BookTexture);
		BookBrush.ImageSize = OldBook::PictureSize;
		BookImage->SetBrush(BookBrush);
	}
	else
	{
		BookImage->SetColorAndOpacity(RecordBookStyle::Paper);
	}

	SealedPage = WidgetTree->ConstructWidget<UCanvasPanel>();
	for (UWidget* Layer : TArray<UWidget*>{ BookImage, SealedPage.Get() })
	{
		if (UCanvasPanelSlot* LayerSlot = PictureCanvas->AddChildToCanvas(Layer))
		{
			LayerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			LayerSlot->SetOffsets(FMargin(0.0f));
		}
	}

	CloseBlock = MakeText(20, RecordBookStyle::Light);
	CloseBlock->SetFont(OldBook::MakeFont(22.0f));
	CloseBlock->SetText(LOCTEXT("Close", "책을 덮는다"));
	if (UCanvasPanelSlot* CloseSlot = PictureCanvas->AddChildToCanvas(CloseBlock))
	{
		CloseSlot->SetPosition(FVector2D(960.0, 990.0));
		CloseSlot->SetAlignment(FVector2D(0.5, 0.5));
		CloseSlot->SetAutoSize(true);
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

		AddFigure(Column, ColumnBox, Person.Testimony.WitnessId);

		Column.NameBlock = MakeText(20, RecordBookStyle::Light, TEXT("Bold"));
		Column.NameBlock->SetText(Person.Testimony.DisplayName);
		AddCentered(Column.NameBlock, 12.0f);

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

void URecordBookWidget::AddFigure(FPersonColumn& Column, UVerticalBox* ColumnBox, FName WitnessId)
{
	auto AddCentered = [ColumnBox](UWidget* Target, float TopPadding)
	{
		if (UVerticalBoxSlot* TargetSlot = ColumnBox->AddChildToVerticalBox(Target))
		{
			TargetSlot->SetHorizontalAlignment(HAlign_Center);
			TargetSlot->SetPadding(FMargin(0.0f, TopPadding, 0.0f, 0.0f));
		}
	};

	if (UTexture2D* PortraitTexture = PlaceMaterials::LoadPicture(FString::Printf(TEXT("Portraits/%s.png"), *WitnessId.ToString())))
	{
		Column.Portrait = WidgetTree->ConstructWidget<UImage>();
		// SetDesiredSizeOverride는 화면에 올라가기 전에 부르면 아무 일도 하지 않으므로 크기를 브러시에 적는다.
		FSlateBrush PortraitBrush;
		PortraitBrush.SetResourceObject(PortraitTexture);
		PortraitBrush.ImageSize = RecordBookStyle::PortraitSize;
		Column.Portrait->SetBrush(PortraitBrush);
		AddCentered(Column.Portrait, 0.0f);
		return;
	}

	Column.Head = WidgetTree->ConstructWidget<UImage>();
	Column.Head->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 36.0f, FVector2f(72.0f, 72.0f)));
	AddCentered(Column.Head, 0.0f);

	Column.Body = WidgetTree->ConstructWidget<UImage>();
	Column.Body->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, FVector4(58.0f, 58.0f, 0.0f, 0.0f), FVector2f(128.0f, 190.0f)));
	AddCentered(Column.Body, 8.0f);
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
		if (Column.Portrait)
		{
			// 아직 만나지 않은 사람은 어둠 속의 윤곽으로만 보인다.
			const float Shade = Person.bHeard ? Brightness : 0.03f;
			Column.Portrait->SetColorAndOpacity(FLinearColor(Shade, Shade, Shade, 1.0f));
		}
		else
		{
			Column.Head->SetColorAndOpacity(RecordBookStyle::Skin.CopyWithNewOpacity(Brightness));
			Column.Body->SetColorAndOpacity(Person.Testimony.PlaceholderColor.CopyWithNewOpacity(Brightness));
		}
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

void URecordBookWidget::AddPageGlyph(const FString& Glyph, const FVector2D& Center, float FontSize)
{
	UTextBlock* GlyphBlock = WidgetTree->ConstructWidget<UTextBlock>();
	GlyphBlock->SetFont(OldBook::MakeFont(FontSize));
	GlyphBlock->SetColorAndOpacity(FSlateColor(OldBook::BrushInk));
	GlyphBlock->SetText(FText::FromString(Glyph));
	if (UCanvasPanelSlot* GlyphSlot = SealedPage->AddChildToCanvas(GlyphBlock))
	{
		GlyphSlot->SetPosition(Center);
		GlyphSlot->SetAlignment(FVector2D(0.5, 0.5));
		GlyphSlot->SetAutoSize(true);
	}
}

void URecordBookWidget::AddPageEntryMark(int32 ColumnIndex, float Opacity)
{
	if (ColumnIndex >= OldBook::ColumnCount)
	{
		return;
	}

	UImage* MarkImage = WidgetTree->ConstructWidget<UImage>();
	MarkImage->SetBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 11.0f, OldBook::BrushInk.CopyWithNewOpacity(Opacity), 2.5f, FVector2f(22.0f, 22.0f)));
	if (UCanvasPanelSlot* MarkSlot = SealedPage->AddChildToCanvas(MarkImage))
	{
		MarkSlot->SetPosition(FVector2D(OldBook::GetColumnCenter(ColumnIndex), OldBook::TextTop + OldBook::TextCell * 0.5));
		MarkSlot->SetAlignment(FVector2D(0.5, 0.5));
		MarkSlot->SetAutoSize(true);
	}
}

/** 위에서 아래로, 오른쪽에서 왼쪽으로 쓴다. 다음 글이 시작될 줄 번호를 돌려준다. */
int32 URecordBookWidget::WriteVertically(const FString& SourceText, int32 FirstColumn, double FirstCell, float FontSize, double CellHeight)
{
	const double CellsPerColumn = OldBook::TextHeight / CellHeight;
	int32 ColumnIndex = FirstColumn;
	double Cell = FirstCell;

	TArray<FString> Words;
	SourceText.ParseIntoArrayWS(Words);
	for (const FString& Word : Words)
	{
		int32 LetterCount = 0;
		for (const TCHAR Letter : Word)
		{
			LetterCount += OldBook::IsSmallStop(Letter) ? 0 : 1;
		}
		// 낱말이 줄 끝에서 끊기지 않게 한다.
		if (Cell > 0.0 && Cell + LetterCount > CellsPerColumn)
		{
			++ColumnIndex;
			Cell = 0.0;
		}

		for (const TCHAR Letter : Word)
		{
			const bool bSmallStop = OldBook::IsSmallStop(Letter);
			if (!bSmallStop && Cell + 1.0 > CellsPerColumn)
			{
				++ColumnIndex;
				Cell = 0.0;
			}
			if (ColumnIndex >= OldBook::ColumnCount)
			{
				return ColumnIndex;
			}

			// 마침표와 쉼표는 자리를 차지하지 않고 앞 글자의 오른쪽 아래에 찍는다.
			const double StopOffset = bSmallStop ? FontSize * 0.72 : 0.0;
			const double CenterCell = bSmallStop ? Cell - 0.5 : Cell + 0.5;
			AddPageGlyph(FString::Chr(Letter), FVector2D(OldBook::GetColumnCenter(ColumnIndex) + StopOffset, OldBook::TextTop + CenterCell * CellHeight), FontSize);
			Cell += bSmallStop ? 0.0 : 1.0;
		}
		Cell += OldBook::WordGap;
	}
	return ColumnIndex + 1;
}

void URecordBookWidget::ShowSealedPage(const TArray<FText>& WrittenRecords, int32 BlankCount)
{
	SealedPage->ClearChildren();

	// 제목과 이야기들 사이에는 한 줄씩 비워 둔다.
	int32 NextColumn = WriteVertically(LOCTEXT("SealedTitle", "책에 남은 이야기").ToString(), 0, 0.0, OldBook::TitleFontSize, OldBook::TitleCell) + 1;

	for (const FText& WrittenRecord : WrittenRecords)
	{
		AddPageEntryMark(NextColumn, 0.9f);
		NextColumn = WriteVertically(WrittenRecord.ToString(), NextColumn, 1.0 + OldBook::WordGap, OldBook::TextFontSize, OldBook::TextCell) + 1;
	}
	// 남기지 못한 사람은 이름 없이, 첫머리 표시만 흐리게 남은 빈 줄로 둔다.
	for (int32 BlankIndex = 0; BlankIndex < BlankCount; ++BlankIndex)
	{
		AddPageEntryMark(NextColumn, 0.35f);
		NextColumn += 2;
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
