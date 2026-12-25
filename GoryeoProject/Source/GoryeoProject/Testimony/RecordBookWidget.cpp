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
#include "Fonts/SlateFontInfo.h"
#include "InputCoreTypes.h"
#include "Story/StoryFonts.h"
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
	const FVector2f RememberedSize(231.0f, 308.0f);
	/** 주운 글의 그림은 1200x860이다. */
	const FVector2f PaperSmallSize(352.0f, 252.0f);
	const FVector2f PaperOpenSize(850.0f, 609.0f);

	void PlaceInScene(UCanvasPanel* Scene, UWidget* Target, float AnchorX, float AnchorY)
	{
		if (UCanvasPanelSlot* TargetSlot = Scene->AddChildToCanvas(Target))
		{
			TargetSlot->SetAnchors(FAnchors(AnchorX, AnchorY));
			TargetSlot->SetAlignment(FVector2D(0.5, 0.0));
			TargetSlot->SetAutoSize(true);
		}
	}

	void FillParent(UCanvasPanel* Parent, UWidget* Target)
	{
		if (UCanvasPanelSlot* TargetSlot = Parent->AddChildToCanvas(Target))
		{
			TargetSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
			TargetSlot->SetOffsets(FMargin(0.0f));
		}
	}

	UVerticalBoxSlot* AddCentered(UVerticalBox* Box, UWidget* Target, float TopPadding)
	{
		UVerticalBoxSlot* TargetSlot = Box->AddChildToVerticalBox(Target);
		if (TargetSlot)
		{
			TargetSlot->SetHorizontalAlignment(HAlign_Center);
			TargetSlot->SetPadding(FMargin(0.0f, TopPadding, 0.0f, 0.0f));
		}
		return TargetSlot;
	}

	FSlateBrush MakePictureBrush(UTexture2D* Picture, const FVector2f& PictureSize)
	{
		// SetDesiredSizeOverride는 화면에 올라가기 전에 부르면 아무 일도 하지 않으므로 크기를 브러시에 적는다.
		FSlateBrush PictureBrush;
		PictureBrush.SetResourceObject(Picture);
		PictureBrush.ImageSize = PictureSize;
		return PictureBrush;
	}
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

	FSlateFontInfo MakeFont(float FontSize)
	{
		return StoryFonts::Make(StoryFonts::Book, FontSize);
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
	BuildRememberedScene(RootCanvas);
	BuildPapersScene(RootCanvas);
	BuildTabs(RootCanvas);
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

	ChoosingTitleBlock = MakeText(30, RecordBookStyle::Light, TEXT("Bold"));
	RecordBookStyle::PlaceInScene(PeopleScene, ChoosingTitleBlock, 0.5f, 0.08f);

	PaperBlock = MakeText(17, RecordBookStyle::Muted);
	RecordBookStyle::PlaceInScene(PeopleScene, PaperBlock, 0.5f, 0.145f);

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
	RecordBookStyle::PlaceInScene(PeopleScene, BackBlock, 0.40f, 0.89f);

	ConfirmBlock = MakeText(19, RecordBookStyle::Muted, TEXT("Bold"));
	ConfirmBlock->SetText(LOCTEXT("Confirm", "책에 적기"));
	RecordBookStyle::PlaceInScene(PeopleScene, ConfirmBlock, 0.60f, 0.89f);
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

		AddFigure(Column, ColumnBox, Person.Testimony.WitnessId);

		Column.NameBlock = MakeText(20, RecordBookStyle::Light, TEXT("Bold"));
		Column.NameBlock->SetText(Person.Testimony.DisplayName);
		RecordBookStyle::AddCentered(ColumnBox, Column.NameBlock, 12.0f);

		Column.StateBlock = MakeText(16, RecordBookStyle::Muted);
		RecordBookStyle::AddCentered(ColumnBox, Column.StateBlock, 6.0f);

		if (Person.Testimony.bDangerousTruth)
		{
			Column.PlainBlock = MakeText(16, RecordBookStyle::Muted);
			Column.PlainBlock->SetText(LOCTEXT("MethodPlain", "들은 그대로 적기"));
			RecordBookStyle::AddCentered(ColumnBox, Column.PlainBlock, 14.0f);

			Column.MaskedBlock = MakeText(16, RecordBookStyle::Muted);
			Column.MaskedBlock->SetText(LOCTEXT("MethodMasked", "이름을 가리고 적기"));
			RecordBookStyle::AddCentered(ColumnBox, Column.MaskedBlock, 10.0f);
		}
	}
}

void URecordBookWidget::AddFigure(FPersonColumn& Column, UVerticalBox* ColumnBox, FName WitnessId)
{
	if (UTexture2D* PortraitTexture = PlaceMaterials::LoadPicture(FString::Printf(TEXT("Portraits/%s.png"), *WitnessId.ToString())))
	{
		Column.Portrait = WidgetTree->ConstructWidget<UImage>();
		Column.Portrait->SetBrush(RecordBookStyle::MakePictureBrush(PortraitTexture, RecordBookStyle::PortraitSize));
		RecordBookStyle::AddCentered(ColumnBox, Column.Portrait, 0.0f);
		return;
	}

	Column.Head = WidgetTree->ConstructWidget<UImage>();
	Column.Head->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, 36.0f, FVector2f(72.0f, 72.0f)));
	RecordBookStyle::AddCentered(ColumnBox, Column.Head, 0.0f);

	Column.Body = WidgetTree->ConstructWidget<UImage>();
	Column.Body->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, FVector4(58.0f, 58.0f, 0.0f, 0.0f), FVector2f(128.0f, 190.0f)));
	RecordBookStyle::AddCentered(ColumnBox, Column.Body, 8.0f);
}

void URecordBookWidget::ShowPeople(const TArray<FRecordPersonView>& NewPeople, int32 PaperLeft, bool bNewMayWrite)
{
	bool bSamePeople = Columns.Num() == NewPeople.Num() && People.Num() == NewPeople.Num();
	for (int32 PersonIndex = 0; bSamePeople && PersonIndex < NewPeople.Num(); ++PersonIndex)
	{
		bSamePeople = People[PersonIndex].Testimony.WitnessId == NewPeople[PersonIndex].Testimony.WitnessId;
	}

	People = NewPeople;
	RemainingPaper = PaperLeft;
	bMayWrite = bNewMayWrite;
	if (!bSamePeople)
	{
		HoveredPerson = INDEX_NONE;
		BuildColumns();
	}

	RecordScene = EBookScene::People;
	RequestScene(EBookScene::People);
	RefreshPeople();
}

void URecordBookWidget::RefreshPeople()
{
	const bool bReady = bMayWrite && RemainingPaper <= 0;
	ChoosingTitleBlock->SetText(bMayWrite ? LOCTEXT("ChoosingTitle", "누구의 이야기를 남길까") : LOCTEXT("MeetingTitle", "만난 사람들"));
	ConfirmBlock->SetVisibility(bMayWrite ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	if (!bMayWrite)
	{
		PaperBlock->SetText(FText::Format(LOCTEXT("PaperWaiting", "아직 적을 때가 아닙니다. 남은 종이는 {0}장입니다."), RemainingPaper));
	}
	else
	{
		PaperBlock->SetText(bReady
			? LOCTEXT("PaperUsed", "종이를 모두 썼습니다. 적고 나면 되돌릴 수 없습니다.")
			: FText::Format(LOCTEXT("PaperLeft", "남은 종이 {0}장"), RemainingPaper));
	}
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

	RecordScene = EBookScene::Sealed;
	RequestScene(EBookScene::Sealed);
}

UCanvasPanel* URecordBookWidget::MakeKeepsakeScene(UCanvasPanel* RootCanvas, const FText& Title, const FText& Note, UTextBlock*& OutBackBlock)
{
	UCanvasPanel* NewScene = WidgetTree->ConstructWidget<UCanvasPanel>();
	NewScene->SetVisibility(ESlateVisibility::Collapsed);
	RecordBookStyle::FillParent(RootCanvas, NewScene);

	UTextBlock* TitleBlock = MakeText(30, RecordBookStyle::Light, TEXT("Bold"));
	TitleBlock->SetText(Title);
	RecordBookStyle::PlaceInScene(NewScene, TitleBlock, 0.5f, 0.08f);

	UTextBlock* NoteBlock = MakeText(17, RecordBookStyle::Muted);
	NoteBlock->SetText(Note);
	RecordBookStyle::PlaceInScene(NewScene, NoteBlock, 0.5f, 0.145f);

	OutBackBlock = MakeText(19, RecordBookStyle::Light);
	OutBackBlock->SetText(LOCTEXT("KeepsakeClose", "책을 덮는다"));
	RecordBookStyle::PlaceInScene(NewScene, OutBackBlock, 0.5f, 0.89f);
	return NewScene;
}

void URecordBookWidget::BuildRememberedScene(UCanvasPanel* RootCanvas)
{
	UTextBlock* SceneBackBlock = nullptr;
	RememberedScene = MakeKeepsakeScene(RootCanvas, LOCTEXT("RememberedTitle", "불타는 골목의 사람들"),
		LOCTEXT("RememberedNote", "이 사람들까지 적을 종이는 없다. 잊지 않는 수밖에 없다."), SceneBackBlock);
	RememberedBackBlock = SceneBackBlock;

	RememberedBox = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (UCanvasPanelSlot* BoxSlot = RememberedScene->AddChildToCanvas(RememberedBox))
	{
		BoxSlot->SetAnchors(FAnchors(0.06f, 0.24f, 0.94f, 0.84f));
		BoxSlot->SetOffsets(FMargin(0.0f));
	}
}

void URecordBookWidget::BuildPapersScene(UCanvasPanel* RootCanvas)
{
	UTextBlock* SceneBackBlock = nullptr;
	PapersScene = MakeKeepsakeScene(RootCanvas, LOCTEXT("PapersTitle", "품에 넣은 글"),
		LOCTEXT("PapersNote", "붉은 끈으로 묶여 있던 글이다. 누르면 펼쳐 볼 수 있다."), SceneBackBlock);
	PapersBackBlock = SceneBackBlock;

	PaperBox = WidgetTree->ConstructWidget<UHorizontalBox>();
	if (UCanvasPanelSlot* BoxSlot = PapersScene->AddChildToCanvas(PaperBox))
	{
		BoxSlot->SetAnchors(FAnchors(0.06f, 0.32f, 0.94f, 0.80f));
		BoxSlot->SetOffsets(FMargin(0.0f));
	}

	OpenPaperBox = WidgetTree->ConstructWidget<UVerticalBox>();
	OpenPaperBox->SetVisibility(ESlateVisibility::Collapsed);
	RecordBookStyle::PlaceInScene(PapersScene, OpenPaperBox, 0.5f, 0.18f);
	OpenPaperImage = WidgetTree->ConstructWidget<UImage>();
	RecordBookStyle::AddCentered(OpenPaperBox, OpenPaperImage, 0.0f);
	OpenPaperTitleBlock = MakeText(17, RecordBookStyle::Muted, TEXT("Bold"));
	RecordBookStyle::AddCentered(OpenPaperBox, OpenPaperTitleBlock, 14.0f);
	OpenPaperBodyBlock = MakeText(19, RecordBookStyle::Light);
	RecordBookStyle::AddCentered(OpenPaperBox, OpenPaperBodyBlock, 8.0f);
}

void URecordBookWidget::BuildTabs(UCanvasPanel* RootCanvas)
{
	TabBox = WidgetTree->ConstructWidget<UHorizontalBox>();
	TabBox->SetVisibility(ESlateVisibility::Collapsed);
	// 펼친 책 그림의 위쪽 빈자리에 들어가는 높이다.
	RecordBookStyle::PlaceInScene(RootCanvas, TabBox, 0.5f, 0.008f);

	const FText TabNames[] =
	{
		LOCTEXT("TabRecord", "기록책"),
		LOCTEXT("TabRemembered", "불타는 골목의 사람들"),
		LOCTEXT("TabPapers", "품에 넣은 글")
	};
	for (const FText& TabName : TabNames)
	{
		UTextBlock* TabBlock = MakeText(17, RecordBookStyle::Muted, TEXT("Bold"));
		TabBlock->SetText(TabName);
		if (UHorizontalBoxSlot* TabSlot = TabBox->AddChildToHorizontalBox(TabBlock))
		{
			TabSlot->SetPadding(FMargin(26.0f, 0.0f));
		}
		TabBlocks.Add(TabBlock);
	}
}

URecordBookWidget::EBookScene URecordBookWidget::GetTabScene(int32 TabIndex) const
{
	return TabIndex == 1 ? EBookScene::Remembered : TabIndex == 2 ? EBookScene::Papers : RecordScene;
}

void URecordBookWidget::RefreshTabs()
{
	for (int32 TabIndex = 0; TabIndex < TabBlocks.Num(); ++TabIndex)
	{
		const bool bCurrent = GetTabScene(TabIndex) == WantedScene;
		TabBlocks[TabIndex]->SetColorAndOpacity(FSlateColor(bCurrent || TabIndex == HoveredTab ? RecordBookStyle::Light : RecordBookStyle::Muted));
		TabBlocks[TabIndex]->SetRenderOpacity(bCurrent ? 1.0f : 0.75f);
	}
}

void URecordBookWidget::RequestScene(EBookScene NewScene)
{
	WantedScene = NewScene;
	if (ScreenAlpha <= 0.0f)
	{
		ApplyWantedScene();
	}
	RefreshTabs();
}

void URecordBookWidget::ApplyWantedScene()
{
	ShownScene = WantedScene;
	auto ShowOnly = [this](UWidget* Scene, EBookScene Kind)
	{
		Scene->SetVisibility(ShownScene == Kind ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	};
	ShowOnly(PeopleScene, EBookScene::People);
	ShowOnly(SealedScene, EBookScene::Sealed);
	ShowOnly(RememberedScene, EBookScene::Remembered);
	ShowOnly(PapersScene, EBookScene::Papers);
	ClosePaper();
}

void URecordBookWidget::SetKeepsakes(const TArray<FRememberedPersonView>& NewRemembered, const TArray<FKeptPaperView>& NewPapers)
{
	const bool bHasKeepsakes = !NewRemembered.IsEmpty() || !NewPapers.IsEmpty();
	TabBox->SetVisibility(bHasKeepsakes ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	RememberedBox->ClearChildren();
	for (const FRememberedPersonView& Person : NewRemembered)
	{
		UVerticalBox* ColumnBox = WidgetTree->ConstructWidget<UVerticalBox>();
		if (UHorizontalBoxSlot* ColumnSlot = RememberedBox->AddChildToHorizontalBox(ColumnBox))
		{
			ColumnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ColumnSlot->SetPadding(FMargin(14.0f, 0.0f));
		}

		const bool bSaved = Person.State == ERememberedState::Saved;
		const bool bWithMe = bSaved || Person.State == ERememberedState::Following;
		if (UTexture2D* PortraitTexture = PlaceMaterials::LoadPicture(FString::Printf(TEXT("Portraits/%s.png"), *Person.PersonId.ToString())))
		{
			// 데리고 나오지 못한 사람은 어둠 속의 윤곽으로만 남는다.
			const float Shade = bSaved ? 1.0f : bWithMe ? 0.45f : 0.03f;
			UImage* Portrait = WidgetTree->ConstructWidget<UImage>();
			Portrait->SetBrush(RecordBookStyle::MakePictureBrush(PortraitTexture, RecordBookStyle::RememberedSize));
			Portrait->SetColorAndOpacity(FLinearColor(Shade, Shade, Shade, 1.0f));
			RecordBookStyle::AddCentered(ColumnBox, Portrait, 0.0f);
		}

		UTextBlock* NameBlock = MakeText(18, bWithMe ? RecordBookStyle::Light : RecordBookStyle::Muted, TEXT("Bold"));
		NameBlock->SetText(Person.Name);
		RecordBookStyle::AddCentered(ColumnBox, NameBlock, 12.0f);

		UTextBlock* NoteBlock = MakeText(16, bSaved ? RecordBookStyle::Light : RecordBookStyle::Muted);
		NoteBlock->SetAutoWrapText(true);
		NoteBlock->SetJustification(ETextJustify::Center);
		NoteBlock->SetText(Person.Note);
		if (UVerticalBoxSlot* NoteSlot = RecordBookStyle::AddCentered(ColumnBox, NoteBlock, 10.0f))
		{
			// 줄을 바꾸려면 칸의 너비를 모두 써야 한다.
			NoteSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}

	Papers = NewPapers;
	HoveredPaper = INDEX_NONE;
	PaperBox->ClearChildren();
	PaperColumns.Reset();
	PaperImages.Reset();
	for (const FKeptPaperView& Paper : Papers)
	{
		UVerticalBox* ColumnBox = WidgetTree->ConstructWidget<UVerticalBox>();
		if (UHorizontalBoxSlot* ColumnSlot = PaperBox->AddChildToHorizontalBox(ColumnBox))
		{
			ColumnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			ColumnSlot->SetPadding(FMargin(14.0f, 0.0f));
		}

		UImage* PaperImage = WidgetTree->ConstructWidget<UImage>();
		UTexture2D* PaperTexture = Paper.bTaken ? PlaceMaterials::LoadPicture(FString::Printf(TEXT("Portraits/Paper_%d.png"), Paper.PaperNumber)) : nullptr;
		if (PaperTexture)
		{
			PaperImage->SetBrush(RecordBookStyle::MakePictureBrush(PaperTexture, RecordBookStyle::PaperSmallSize));
		}
		else
		{
			PaperImage->SetBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 4.0f, RecordBookStyle::Muted.CopyWithNewOpacity(0.35f), 1.5f, RecordBookStyle::PaperSmallSize));
		}
		RecordBookStyle::AddCentered(ColumnBox, PaperImage, 0.0f);

		UTextBlock* TitleBlock = MakeText(18, Paper.bTaken ? RecordBookStyle::Light : RecordBookStyle::Muted, Paper.bTaken ? TEXT("Bold") : TEXT("Regular"));
		TitleBlock->SetText(Paper.bTaken ? Paper.Title : Paper.MissingNote);
		RecordBookStyle::AddCentered(ColumnBox, TitleBlock, 14.0f);

		PaperColumns.Add(ColumnBox);
		PaperImages.Add(PaperImage);
	}
	ClosePaper();
	RefreshPapers();
	RefreshTabs();
}

void URecordBookWidget::RefreshPapers()
{
	for (int32 PaperIndex = 0; PaperIndex < PaperImages.Num(); ++PaperIndex)
	{
		const float Shade = !Papers[PaperIndex].bTaken || PaperIndex == HoveredPaper ? 1.0f : 0.62f;
		PaperImages[PaperIndex]->SetColorAndOpacity(FLinearColor(Shade, Shade, Shade, 1.0f));
	}
}

void URecordBookWidget::OpenPaper(int32 PaperIndex)
{
	UTexture2D* PaperTexture = PlaceMaterials::LoadPicture(FString::Printf(TEXT("Portraits/Paper_%d.png"), Papers[PaperIndex].PaperNumber));
	OpenPaperImage->SetVisibility(PaperTexture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (PaperTexture)
	{
		OpenPaperImage->SetBrush(RecordBookStyle::MakePictureBrush(PaperTexture, RecordBookStyle::PaperOpenSize));
	}
	OpenPaperTitleBlock->SetText(Papers[PaperIndex].Title);
	OpenPaperBodyBlock->SetText(Papers[PaperIndex].Body);
	PaperBox->SetVisibility(ESlateVisibility::Collapsed);
	OpenPaperBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	PapersBackBlock->SetText(LOCTEXT("PaperFold", "접어 넣는다"));
	OpenedPaper = PaperIndex;
	OnPaperTouched.ExecuteIfBound();
}

void URecordBookWidget::ClosePaper()
{
	OpenedPaper = INDEX_NONE;
	OpenPaperBox->SetVisibility(ESlateVisibility::Collapsed);
	PaperBox->SetVisibility(ESlateVisibility::HitTestInvisible);
	PapersBackBlock->SetText(LOCTEXT("KeepsakeClose", "책을 덮는다"));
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

	// 장면 전환: 보이던 것이 어둠 속으로 사라진 뒤 다음 장면이 나타난다.
	SceneAlpha = FMath::Clamp(SceneAlpha + (IsSwitching() ? -FadeStep : FadeStep), 0.0f, 1.0f);
	if (IsSwitching() && SceneAlpha <= 0.0f)
	{
		ApplyWantedScene();
	}
	PeopleScene->SetRenderOpacity(SceneAlpha);
	SealedScene->SetRenderOpacity(SceneAlpha);
	RememberedScene->SetRenderOpacity(SceneAlpha);
	PapersScene->SetRenderOpacity(SceneAlpha);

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
	if (InMouseEvent.GetEffectingButton() != EKeys::LeftMouseButton || ScreenTarget <= 0.0f || IsSwitching())
	{
		return FReply::Handled();
	}

	const FVector2D ClickPosition(InMouseEvent.GetScreenSpacePosition());

	const int32 TabIndex = FindTabAt(ClickPosition);
	if (TabIndex != INDEX_NONE)
	{
		if (GetTabScene(TabIndex) != ShownScene)
		{
			RequestScene(GetTabScene(TabIndex));
		}
		return FReply::Handled();
	}

	if (ShownScene == EBookScene::Papers)
	{
		if (OpenedPaper != INDEX_NONE)
		{
			// 펼친 글은 어디를 눌러도 접힌다.
			ClosePaper();
			OnPaperTouched.ExecuteIfBound();
			return FReply::Handled();
		}
		const int32 PaperIndex = FindPaperAt(ClickPosition);
		if (PaperIndex != INDEX_NONE)
		{
			OpenPaper(PaperIndex);
			return FReply::Handled();
		}
	}
	if (ShownScene != EBookScene::People)
	{
		const UWidget* SceneBack = ShownScene == EBookScene::Sealed ? CloseBlock : ShownScene == EBookScene::Papers ? PapersBackBlock : RememberedBackBlock;
		if (IsPointInside(SceneBack, ClickPosition))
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
	const FVector2D PointerPosition(InMouseEvent.GetScreenSpacePosition());
	const int32 NewHoveredTab = FindTabAt(PointerPosition);
	if (NewHoveredTab != HoveredTab)
	{
		HoveredTab = NewHoveredTab;
		RefreshTabs();
	}
	if (ShownScene == EBookScene::Papers)
	{
		const int32 NewHoveredPaper = OpenedPaper == INDEX_NONE ? FindPaperAt(PointerPosition) : INDEX_NONE;
		if (NewHoveredPaper != HoveredPaper)
		{
			HoveredPaper = NewHoveredPaper;
			RefreshPapers();
		}
	}
	else if (ShownScene == EBookScene::People)
	{
		const int32 NewHoveredPerson = FindPersonAt(PointerPosition);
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

int32 URecordBookWidget::FindPaperAt(const FVector2D& ScreenPosition) const
{
	for (int32 PaperIndex = 0; PaperIndex < PaperImages.Num(); ++PaperIndex)
	{
		if (Papers[PaperIndex].bTaken && IsPointInside(PaperColumns[PaperIndex], ScreenPosition))
		{
			return PaperIndex;
		}
	}
	return INDEX_NONE;
}

int32 URecordBookWidget::FindTabAt(const FVector2D& ScreenPosition) const
{
	if (TabBox->GetVisibility() == ESlateVisibility::Collapsed)
	{
		return INDEX_NONE;
	}
	for (int32 TabIndex = 0; TabIndex < TabBlocks.Num(); ++TabIndex)
	{
		if (IsPointInside(TabBlocks[TabIndex], ScreenPosition))
		{
			return TabIndex;
		}
	}
	return INDEX_NONE;
}

bool URecordBookWidget::IsPointInside(const UWidget* Target, const FVector2D& ScreenPosition) const
{
	return Target && Target->GetCachedGeometry().IsUnderLocation(ScreenPosition);
}

#undef LOCTEXT_NAMESPACE
