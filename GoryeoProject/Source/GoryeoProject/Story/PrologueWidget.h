#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Story/PrologueShots.h"
#include "PrologueWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UProgressBar;
class UTextBlock;
class UTexture2D;
class UVerticalBox;

/** 시작 장면의 화면. 뒤와 앞의 그림을 서로 다른 빠르기로 움직여 깊이를 만들고, 눈과 불티를 날린다. */
UCLASS()
class UPrologueWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	void SetShots(const TArray<FPrologueShot>& NewShots);

	/** 장면이 시작된 뒤 ElapsedSeconds가 지난 모습을 그린다. ShotSeconds는 장면의 전체 길이다. */
	void ShowShot(int32 ShotIndex, float ElapsedSeconds, float ShotSeconds, float Opacity);

	/** 이 장면의 날씨로 바꾼다. */
	void SetWeather(EPrologueWeather NewWeather) { Weather = NewWeather; }

	void SetSubtitle(const FText& NewSubtitle);
	void SetYear(const FText& NewYear);

	/** 검은 화면에 떠오르는 에피소드의 이름 (0~1) */
	void SetTitleAmount(float NewAmount);

	/** 화면 전체의 짙기. 0이 되면 뒤의 골목이 보인다. */
	void SetScreenAmount(float NewAmount);

	/** 넘기는 안내. HeldAmount는 키를 누르고 있은 만큼 (0~1) 찬다. */
	void SetSkipHint(bool bNewVisible, float HeldAmount);

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	struct FShotView
	{
		UCanvasPanel* Area = nullptr;
		/** 뒤 그림과, 지도 위에 얹은 이름과 붓 자국 */
		UCanvasPanel* BackGroup = nullptr;
		UImage* BackImage = nullptr;
		UImage* FrontImage = nullptr;
		/** 나타나는 때와 함께 적어 둔다. */
		TArray<TPair<float, UWidget*>> TimedMarks;
	};

	struct FFlake
	{
		UImage* Image = nullptr;
		FVector2D Start;
		/** 가까울수록 크고 빠르다 (0~1) */
		float Depth = 0.0f;
		float Phase = 0.0f;
	};

	UImage* AddPicture(UCanvasPanel* Parent, UTexture2D* Picture, const FVector2D& Center, const FVector2D& Size) const;
	UTextBlock* MakeText(const TCHAR* FontFile, float FontSize, const FLinearColor& TextColor) const;
	void AddMapMarks(const FPrologueShot& Shot, FShotView& View);
	void AddWeather(UCanvasPanel* Stage);
	void AddTitle(UCanvasPanel* RootCanvas);
	void UpdateWeather(float DeltaTime);
	/** SceneData/Prologue 폴더의 그림. 한 번 읽은 그림은 화면이 닫힐 때까지 다시 쓴다. */
	UTexture2D* LoadShotPicture(const FString& FileName);

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UTexture2D>> Pictures;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> ShotLayer;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SubtitleBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> YearBlock;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> TitleBox;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> SkipBox;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> SkipBar;

	TArray<FPrologueShot> Shots;
	/** 위젯은 WidgetTree가 붙들고 있다. */
	TArray<FShotView> ShotViews;
	TArray<FFlake> Flakes;
	TArray<FFlake> MistPuffs;

	EPrologueWeather Weather = EPrologueWeather::Clear;
	/** 지금 날리고 있는 것. 바꿀 때에는 먼저 흐려진다. */
	EPrologueWeather ShownWeather = EPrologueWeather::Clear;
	float WeatherAmount = 0.0f;
	float WeatherSeconds = 0.0f;
	float SubtitleOpacity = 0.0f;
	float YearOpacity = 0.0f;
	FText Subtitle;
	FText Year;
};
