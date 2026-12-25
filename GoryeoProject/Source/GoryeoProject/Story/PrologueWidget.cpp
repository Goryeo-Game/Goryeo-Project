#include "Story/PrologueWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/ScaleBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Math/RandomStream.h"
#include "Misc/Paths.h"
#include "Story/StoryFonts.h"

#define LOCTEXT_NAMESPACE "PrologueWidget"

namespace PrologueStyle
{
	/** 그림을 놓는 무대의 크기. 화면이 더 넓거나 높으면 꽉 차도록 키운다. */
	const FVector2D StageSize(1920.0, 1080.0);

	const FLinearColor Paper(0.86f, 0.81f, 0.70f);
	const FLinearColor Muted(0.50f, 0.46f, 0.39f);
	const FLinearColor MapInk(0.030f, 0.022f, 0.016f);
	const FLinearColor RouteInk(0.36f, 0.030f, 0.016f);
	const FLinearColor Mist(0.50f, 0.55f, 0.62f);
	const FLinearColor Ember(1.0f, 0.30f, 0.05f);

	/** 위아래의 검은 띠 (화면 높이에 대한 비율) */
	constexpr float BandHeight = 0.105f;
	constexpr int32 FlakeCount = 90;
	constexpr int32 MistCount = 5;
	constexpr float MarkFadeSeconds = 0.7f;
	/** 붓 자국 사이의 거리와 굵기 */
	constexpr double DabSpacing = 4.0;
	constexpr double DabSize = 17.0;
	constexpr float TextFadePerSecond = 2.2f;
}

void UPrologueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}
	using namespace PrologueStyle;

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
	RootCanvas->SetClipping(EWidgetClipping::ClipToBounds);
	WidgetTree->RootWidget = RootCanvas;

	auto AddCover = [this, RootCanvas](const FAnchors& Anchors)
	{
		UBorder* Cover = WidgetTree->ConstructWidget<UBorder>();
		Cover->SetBrushColor(FLinearColor::Black);
		if (UCanvasPanelSlot* CoverSlot = RootCanvas->AddChildToCanvas(Cover))
		{
			CoverSlot->SetAnchors(Anchors);
			CoverSlot->SetOffsets(FMargin(0.0f));
		}
	};
	AddCover(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));

	UScaleBox* StageScaler = WidgetTree->ConstructWidget<UScaleBox>();
	StageScaler->SetStretch(EStretch::ScaleToFill);
	if (UCanvasPanelSlot* ScalerSlot = RootCanvas->AddChildToCanvas(StageScaler))
	{
		ScalerSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		ScalerSlot->SetOffsets(FMargin(0.0f));
	}
	USizeBox* StageBox = WidgetTree->ConstructWidget<USizeBox>();
	StageBox->SetWidthOverride(static_cast<float>(StageSize.X));
	StageBox->SetHeightOverride(static_cast<float>(StageSize.Y));
	StageScaler->SetContent(StageBox);
	UCanvasPanel* Stage = WidgetTree->ConstructWidget<UCanvasPanel>();
	StageBox->SetContent(Stage);

	ShotLayer = WidgetTree->ConstructWidget<UCanvasPanel>();
	if (UCanvasPanelSlot* LayerSlot = Stage->AddChildToCanvas(ShotLayer))
	{
		LayerSlot->SetSize(StageSize);
	}
	AddWeather(Stage);

	AddCover(FAnchors(0.0f, 0.0f, 1.0f, BandHeight));
	AddCover(FAnchors(0.0f, 1.0f - BandHeight, 1.0f, 1.0f));

	SubtitleBlock = MakeText(StoryFonts::Book, 30.0f, Paper);
	SubtitleBlock->SetJustification(ETextJustify::Center);
	SubtitleBlock->SetRenderOpacity(0.0f);
	if (UCanvasPanelSlot* SubtitleSlot = RootCanvas->AddChildToCanvas(SubtitleBlock))
	{
		SubtitleSlot->SetAnchors(FAnchors(0.5f, 1.0f - BandHeight * 0.52f));
		SubtitleSlot->SetAlignment(FVector2D(0.5, 0.5));
		SubtitleSlot->SetAutoSize(true);
	}

	YearBlock = MakeText(StoryFonts::Book, 26.0f, Paper);
	YearBlock->SetRenderOpacity(0.0f);
	if (UCanvasPanelSlot* YearSlot = RootCanvas->AddChildToCanvas(YearBlock))
	{
		YearSlot->SetAnchors(FAnchors(0.035f, BandHeight * 0.5f));
		YearSlot->SetAlignment(FVector2D(0.0, 0.5));
		YearSlot->SetAutoSize(true);
	}

	AddTitle(RootCanvas);

	SkipBox = WidgetTree->ConstructWidget<UVerticalBox>();
	if (UCanvasPanelSlot* SkipSlot = RootCanvas->AddChildToCanvas(SkipBox))
	{
		SkipSlot->SetAnchors(FAnchors(0.965f, BandHeight * 0.5f));
		SkipSlot->SetAlignment(FVector2D(1.0, 0.5));
		SkipSlot->SetAutoSize(true);
	}
	UTextBlock* SkipText = MakeText(StoryFonts::Book, 15.0f, Muted);
	SkipText->SetText(LOCTEXT("Skip", "[E] 꾹 눌러 넘기기"));
	SkipBox->AddChildToVerticalBox(SkipText);
	SkipBar = WidgetTree->ConstructWidget<UProgressBar>();
	SkipBar->SetFillColorAndOpacity(Paper);
	SkipBar->SetRenderOpacity(0.0f);
	if (UVerticalBoxSlot* BarSlot = SkipBox->AddChildToVerticalBox(SkipBar))
	{
		BarSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));
		BarSlot->SetHorizontalAlignment(HAlign_Fill);
	}
}

UTextBlock* UPrologueWidget::MakeText(const TCHAR* FontFile, float FontSize, const FLinearColor& TextColor) const
{
	UTextBlock* NewBlock = WidgetTree->ConstructWidget<UTextBlock>();
	NewBlock->SetFont(StoryFonts::Make(FontFile, FontSize));
	NewBlock->SetColorAndOpacity(FSlateColor(TextColor));
	return NewBlock;
}

void UPrologueWidget::AddTitle(UCanvasPanel* RootCanvas)
{
	TitleBox = WidgetTree->ConstructWidget<UVerticalBox>();
	TitleBox->SetRenderOpacity(0.0f);
	if (UCanvasPanelSlot* TitleSlot = RootCanvas->AddChildToCanvas(TitleBox))
	{
		TitleSlot->SetAnchors(FAnchors(0.5f, 0.48f));
		TitleSlot->SetAlignment(FVector2D(0.5, 0.5));
		TitleSlot->SetAutoSize(true);
	}

	auto AddRow = [this](const TCHAR* FontFile, float FontSize, const FLinearColor& TextColor, const FText& RowText, float GapBefore)
	{
		UTextBlock* RowBlock = MakeText(FontFile, FontSize, TextColor);
		RowBlock->SetText(RowText);
		if (UVerticalBoxSlot* RowSlot = TitleBox->AddChildToVerticalBox(RowBlock))
		{
			RowSlot->SetHorizontalAlignment(HAlign_Center);
			RowSlot->SetPadding(FMargin(0.0f, GapBefore, 0.0f, 0.0f));
		}
	};
	AddRow(StoryFonts::Book, 21.0f, PrologueStyle::Muted, LOCTEXT("Episode", "에피소드 1-1"), 0.0f);
	AddRow(StoryFonts::Brush, 92.0f, PrologueStyle::Paper, LOCTEXT("Title", "임금이 떠난 골목"), 10.0f);
	AddRow(StoryFonts::Book, 17.0f, PrologueStyle::Muted, LOCTEXT("Fiction", "전쟁의 큰 줄기는 사료를 따랐고, 골목의 사람들과 이야기는 지어냈습니다."), 54.0f);
	AddRow(StoryFonts::Book, 17.0f, PrologueStyle::Muted, LOCTEXT("Voice", "해설은 AI로 만든 목소리입니다."), 8.0f);
}

UTexture2D* UPrologueWidget::LoadShotPicture(const FString& FileName)
{
	if (const TObjectPtr<UTexture2D>* FoundPicture = Pictures.Find(FileName))
	{
		return *FoundPicture;
	}
	const FString FilePath = FPaths::ProjectDir() / TEXT("SceneData/Prologue") / FileName;
	if (!FPaths::FileExists(FilePath))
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

UImage* UPrologueWidget::AddPicture(UCanvasPanel* Parent, UTexture2D* Picture, const FVector2D& Center, const FVector2D& Size) const
{
	UImage* Image = WidgetTree->ConstructWidget<UImage>();
	if (Picture)
	{
		Image->SetBrushFromTexture(Picture);
	}
	if (UCanvasPanelSlot* ImageSlot = Parent->AddChildToCanvas(Image))
	{
		ImageSlot->SetAlignment(FVector2D(0.5, 0.5));
		ImageSlot->SetPosition(Center);
		ImageSlot->SetSize(Size);
	}
	return Image;
}

void UPrologueWidget::SetShots(const TArray<FPrologueShot>& NewShots)
{
	using namespace PrologueStyle;

	Shots = NewShots;
	ShotLayer->ClearChildren();
	ShotViews.Reset();
	for (const FPrologueShot& Shot : Shots)
	{
		FShotView& View = ShotViews.AddDefaulted_GetRef();
		View.Area = WidgetTree->ConstructWidget<UCanvasPanel>();
		View.Area->SetVisibility(ESlateVisibility::Collapsed);
		if (UCanvasPanelSlot* AreaSlot = ShotLayer->AddChildToCanvas(View.Area))
		{
			AreaSlot->SetSize(StageSize);
		}
		View.BackGroup = WidgetTree->ConstructWidget<UCanvasPanel>();
		if (UCanvasPanelSlot* GroupSlot = View.Area->AddChildToCanvas(View.BackGroup))
		{
			GroupSlot->SetSize(StageSize);
		}

		if (UTexture2D* BackPicture = LoadShotPicture(Shot.PictureName + TEXT("_back.jpg")))
		{
			View.BackImage = AddPicture(View.BackGroup, BackPicture, StageSize * 0.5, StageSize);
		}
		AddMapMarks(Shot, View);
		if (UTexture2D* FrontPicture = LoadShotPicture(Shot.PictureName + TEXT("_front.png")))
		{
			View.FrontImage = AddPicture(View.Area, FrontPicture, StageSize * 0.5, StageSize);
		}
	}
}

void UPrologueWidget::AddMapMarks(const FPrologueShot& Shot, FShotView& View)
{
	using namespace PrologueStyle;

	FRandomStream Random(1010);
	UTexture2D* DabPicture = Shot.Routes.IsEmpty() && Shot.Sites.IsEmpty() ? nullptr : LoadShotPicture(TEXT("InkDab.png"));

	for (const FPrologueRoute& Route : Shot.Routes)
	{
		// 붓 자국을 촘촘히 놓고 앞에서부터 하나씩 드러낸다.
		TArray<FVector2D> DabSpots;
		double NextDab = 0.0;
		for (int32 Index = 1; Index < Route.Points.Num(); ++Index)
		{
			const FVector2D Start = Route.Points[Index - 1] * StageSize;
			const FVector2D End = Route.Points[Index] * StageSize;
			const double Length = FVector2D::Distance(Start, End);
			for (; NextDab < Length; NextDab += DabSpacing)
			{
				DabSpots.Add(FMath::Lerp(Start, End, NextDab / Length));
			}
			NextDab -= Length;
		}
		for (int32 Index = 0; Index < DabSpots.Num(); ++Index)
		{
			const double Size = DabSize * Random.FRandRange(0.86f, 1.08f);
			const FVector2D Shake(Random.FRandRange(-0.6f, 0.6f), Random.FRandRange(-0.6f, 0.6f));
			UImage* Dab = AddPicture(View.BackGroup, DabPicture, DabSpots[Index] + Shake, FVector2D(Size, Size));
			Dab->SetColorAndOpacity(RouteInk);
			Dab->SetRenderTransformAngle(Random.FRand() * 360.0f);
			Dab->SetRenderOpacity(0.0f);
			View.TimedMarks.Emplace(Route.StartSeconds + Route.DrawSeconds * Index / FMath::Max(DabSpots.Num(), 1), Dab);
		}
	}

	for (const FPrologueSite& Site : Shot.Sites)
	{
		const FVector2D Spot = Site.Location * StageSize;
		if (Site.bTown)
		{
			UImage* Dot = AddPicture(View.BackGroup, DabPicture, Spot, FVector2D(26.0, 26.0));
			Dot->SetColorAndOpacity(MapInk);
			Dot->SetRenderOpacity(0.0f);
			View.TimedMarks.Emplace(Site.AppearSeconds, Dot);
		}

		UTextBlock* NameBlock = MakeText(StoryFonts::Brush, Site.bLargeName ? 52.0f : 36.0f, MapInk);
		NameBlock->SetText(Site.Name);
		NameBlock->SetRenderOpacity(0.0f);
		if (UCanvasPanelSlot* NameSlot = View.BackGroup->AddChildToCanvas(NameBlock))
		{
			NameSlot->SetAlignment(FVector2D(Site.bTown ? 0.0 : 0.5, 0.5));
			NameSlot->SetPosition(Spot + (Site.bTown ? FVector2D(24.0, -4.0) : FVector2D::ZeroVector));
			NameSlot->SetAutoSize(true);
		}
		View.TimedMarks.Emplace(Site.AppearSeconds, NameBlock);
	}
}

void UPrologueWidget::ShowShot(int32 ShotIndex, float ElapsedSeconds, float ShotSeconds, float Opacity)
{
	if (!ShotViews.IsValidIndex(ShotIndex))
	{
		return;
	}
	const FPrologueShot& Shot = Shots[ShotIndex];
	const FShotView& View = ShotViews[ShotIndex];
	View.Area->SetVisibility(Opacity > 0.0f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	View.Area->SetRenderOpacity(Opacity);
	if (Opacity <= 0.0f)
	{
		return;
	}

	const double Progress = FMath::Clamp(static_cast<double>(ElapsedSeconds / FMath::Max(ShotSeconds, 0.1f)), 0.0, 1.0);
	auto MovePicture = [Progress](UWidget* Picture, const FPrologueMove& Move)
	{
		if (Picture)
		{
			const double Scale = FMath::Lerp(Move.FromScale, Move.ToScale, Progress);
			Picture->SetRenderScale(FVector2D(Scale, Scale));
			Picture->SetRenderTranslation(FMath::Lerp(Move.From, Move.To, Progress));
		}
	};
	MovePicture(View.BackGroup, Shot.Back);
	MovePicture(View.FrontImage, Shot.Front);

	if (Shot.Weather == EPrologueWeather::Embers)
	{
		const float Light = 0.91f + 0.09f * FMath::PerlinNoise1D(ElapsedSeconds * 4.3f + ShotIndex * 7.0f);
		const FLinearColor LightColor(Light, Light * 0.99f, Light * 0.97f);
		for (UImage* Picture : { View.BackImage, View.FrontImage })
		{
			if (Picture)
			{
				Picture->SetColorAndOpacity(LightColor);
			}
		}
	}

	for (const TPair<float, UWidget*>& Mark : View.TimedMarks)
	{
		Mark.Value->SetRenderOpacity(FMath::Clamp((ElapsedSeconds - Mark.Key) / PrologueStyle::MarkFadeSeconds, 0.0f, 1.0f));
	}
}

void UPrologueWidget::AddWeather(UCanvasPanel* Stage)
{
	using namespace PrologueStyle;

	FRandomStream Random(1228);
	for (int32 Index = 0; Index < MistCount; ++Index)
	{
		FFlake& Puff = MistPuffs.AddDefaulted_GetRef();
		UTexture2D* PuffPicture = LoadShotPicture(FString::Printf(TEXT("../Textures/SmokePuff_%d.png"), Index % 3 + 1));
		Puff.Image = AddPicture(Stage, PuffPicture, FVector2D::ZeroVector, FVector2D(1300.0, 760.0));
		Puff.Image->SetColorAndOpacity(Mist);
		Puff.Image->SetRenderOpacity(0.0f);
		Puff.Start = FVector2D(StageSize.X * Index / MistCount, StageSize.Y * Random.FRandRange(0.70f, 0.95f));
		Puff.Depth = Random.FRand();
	}

	UTexture2D* FlakePicture = LoadShotPicture(TEXT("Flake.png"));
	for (int32 Index = 0; Index < FlakeCount; ++Index)
	{
		FFlake& Flake = Flakes.AddDefaulted_GetRef();
		// 가까운 눈송이는 드물다.
		Flake.Depth = FMath::Pow(Random.FRand(), 2.4f);
		const double Size = 6.0 + 24.0 * Flake.Depth;
		Flake.Image = AddPicture(Stage, FlakePicture, FVector2D::ZeroVector, FVector2D(Size, Size));
		Flake.Image->SetRenderOpacity(0.0f);
		Flake.Start = FVector2D(Random.FRand(), Random.FRand()) * StageSize;
		Flake.Phase = Random.FRand() * UE_TWO_PI;
	}
}

void UPrologueWidget::UpdateWeather(float DeltaTime)
{
	using namespace PrologueStyle;

	WeatherSeconds += DeltaTime;
	const bool bChanging = ShownWeather != Weather;
	WeatherAmount = FMath::FInterpConstantTo(WeatherAmount, bChanging || Weather == EPrologueWeather::Clear ? 0.0f : 1.0f, DeltaTime, 1.4f);
	if (bChanging && WeatherAmount <= 0.0f)
	{
		ShownWeather = Weather;
	}

	const bool bBlizzard = ShownWeather == EPrologueWeather::Blizzard;
	const bool bEmbers = ShownWeather == EPrologueWeather::Embers;
	const FVector2D Speed = bBlizzard ? FVector2D(-620.0, 210.0) : bEmbers ? FVector2D(46.0, -150.0) : FVector2D(-34.0, 96.0);
	constexpr double Margin = 60.0;
	auto Wrap = [](double Value, double Length)
	{
		const double Rest = FMath::Fmod(Value, Length);
		return Rest < 0.0 ? Rest + Length : Rest;
	};
	for (int32 Index = 0; Index < Flakes.Num(); ++Index)
	{
		const FFlake& Flake = Flakes[Index];
		// 불티는 눈보다 드물고 작다.
		const bool bUsed = !bEmbers || Index % 3 == 0;
		if (!bUsed || WeatherAmount <= 0.0f)
		{
			Flake.Image->SetRenderOpacity(0.0f);
			continue;
		}
		const double Nearness = 0.45 + 1.1 * Flake.Depth;
		const double Sway = 16.0 * FMath::Sin(WeatherSeconds * 0.9 + Flake.Phase);
		const FVector2D Moved = Flake.Start + Speed * (Nearness * WeatherSeconds) + FVector2D(Sway, 0.0);
		Flake.Image->SetRenderTranslation(FVector2D(Wrap(Moved.X, StageSize.X + 2.0 * Margin) - Margin, Wrap(Moved.Y, StageSize.Y + 2.0 * Margin) - Margin));
		Flake.Image->SetRenderScale(bEmbers ? FVector2D(0.42, 0.42) : FVector2D(1.0, 1.0));
		Flake.Image->SetColorAndOpacity(bEmbers ? Ember : FLinearColor(0.80f, 0.85f, 0.92f));
		const float Twinkle = bEmbers ? 0.55f + 0.45f * FMath::Sin(WeatherSeconds * 5.0f + Flake.Phase * 3.0f) : 1.0f;
		Flake.Image->SetRenderOpacity(WeatherAmount * Twinkle * (bBlizzard ? 0.70f : 0.55f) * (1.0f - 0.45f * Flake.Depth));
	}
	for (int32 Index = 0; Index < MistPuffs.Num(); ++Index)
	{
		const FFlake& Puff = MistPuffs[Index];
		const double Width = StageSize.X + 1500.0;
		const double Left = Wrap(Puff.Start.X * Width / StageSize.X - (90.0 + 120.0 * Puff.Depth) * WeatherSeconds, Width);
		Puff.Image->SetRenderTranslation(FVector2D(Left - 750.0, Puff.Start.Y));
		Puff.Image->SetRenderOpacity(bBlizzard ? 0.34f * WeatherAmount : 0.0f);
	}
}

void UPrologueWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const float StepSeconds = FMath::Min(InDeltaTime, 0.05f);
	UpdateWeather(StepSeconds);

	// 글이 바뀔 때에는 앞의 글이 먼저 흐려진다.
	auto UpdateText = [StepSeconds](UTextBlock& Block, const FText& WantedText, float& TextOpacity)
	{
		const bool bSameText = Block.GetText().EqualTo(WantedText);
		TextOpacity = FMath::FInterpConstantTo(TextOpacity, bSameText && !WantedText.IsEmpty() ? 1.0f : 0.0f, StepSeconds, PrologueStyle::TextFadePerSecond);
		if (!bSameText && TextOpacity <= 0.0f)
		{
			Block.SetText(WantedText);
		}
		Block.SetRenderOpacity(TextOpacity);
	};
	UpdateText(*SubtitleBlock, Subtitle, SubtitleOpacity);
	UpdateText(*YearBlock, Year, YearOpacity);
}

void UPrologueWidget::SetSubtitle(const FText& NewSubtitle)
{
	Subtitle = NewSubtitle;
}

void UPrologueWidget::SetYear(const FText& NewYear)
{
	Year = NewYear;
}

void UPrologueWidget::SetTitleAmount(float NewAmount)
{
	TitleBox->SetRenderOpacity(NewAmount);
}

void UPrologueWidget::SetScreenAmount(float NewAmount)
{
	SetRenderOpacity(NewAmount);
}

void UPrologueWidget::SetSkipHint(bool bNewVisible, float HeldAmount)
{
	SkipBox->SetVisibility(bNewVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	SkipBar->SetPercent(HeldAmount);
	SkipBar->SetRenderOpacity(HeldAmount > 0.0f ? 1.0f : 0.0f);
}

#undef LOCTEXT_NAMESPACE
