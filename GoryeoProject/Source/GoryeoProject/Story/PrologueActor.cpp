#include "Story/PrologueActor.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Sound/StorySoundSubsystem.h"
#include "Sound/StorySoundWave.h"
#include "Story/PrologueWidget.h"
#include "Testimony/TestimonyListenerComponent.h"

namespace PrologueSettings
{
	constexpr int32 ScreenLayer = 60;
	/** 장면이 바뀐 뒤 말이 시작되기까지, 말과 말 사이, 마지막 말이 끝난 뒤 */
	constexpr float LeadSeconds = 1.5f;
	constexpr float LineGapSeconds = 0.55f;
	constexpr float TailSeconds = 1.5f;
	/** 목소리가 없을 때 글자 하나를 읽는 시간 */
	constexpr float SecondsPerLetter = 0.14f;
	/** 다음 장면이 앞 장면 위로 떠오르는 시간 */
	constexpr float DissolveSeconds = 1.3f;
	constexpr float HoldToSkipSeconds = 1.0f;

	constexpr float TitleRiseSeconds = 1.8f;
	constexpr float TitleRestSeconds = 2.6f;
	constexpr float TitleFadeSeconds = 1.4f;
	constexpr float OpenSeconds = 3.0f;
}

APrologueActor::APrologueActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void APrologueActor::Begin(AGoryeoProjectCharacter* NewCharacter, const TArray<FPrologueShot>& NewShots)
{
	StoryPlayer = NewCharacter;
	Shots = NewShots;
	APlayerController* Controller = GetPlayerController();
	if (!Controller)
	{
		return;
	}
	StoryListener = StoryPlayer->FindComponentByClass<UTestimonyListenerComponent>();

	PrologueWidget = CreateWidget<UPrologueWidget>(Controller, UPrologueWidget::StaticClass());
	if (PrologueWidget)
	{
		PrologueWidget->SetShots(Shots);
		PrologueWidget->SetSkipHint(true, 0.0f);
		PrologueWidget->AddToViewport(PrologueSettings::ScreenLayer);
	}
	MeasureShots();
	LockPlayer(true);

	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		FPlaceSounds PrologueSounds;
		PrologueSounds.MusicFile = TEXT("Places/Prologue_Music.wav");
		PrologueSounds.MusicFadeSeconds = 0.5f;
		Sounds->StartPlace(PrologueSounds);
	}
}

void APrologueActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LockPlayer(false);
	if (PrologueWidget)
	{
		PrologueWidget->RemoveFromParent();
		PrologueWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void APrologueActor::MeasureShots()
{
	using namespace PrologueSettings;

	for (const FPrologueShot& Shot : Shots)
	{
		FShotTiming& Timing = Timings.AddDefaulted_GetRef();
		float Clock = LeadSeconds;
		for (const FPrologueLine& Line : Shot.Lines)
		{
			const UStorySoundWave* Voice = UStorySoundWave::Load(this, FString::Printf(TEXT("Voices/%s.wav"), *Line.VoiceName), false);
			const float LineSeconds = Voice ? Voice->GetFileSeconds() : Line.Text.ToString().Len() * SecondsPerLetter;
			Timing.Lines.Emplace(Clock, Clock + LineSeconds);
			Clock += LineSeconds + LineGapSeconds;
		}
		Timing.Seconds = Clock - LineGapSeconds + TailSeconds;
	}
}

void APrologueActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!PrologueWidget || !GetPlayerController())
	{
		return;
	}
	using namespace PrologueSettings;

	// 그림을 읽거나 장소를 세우느라 멈췄던 시간은 세지 않는다.
	const float StepSeconds = FMath::Min(DeltaTime, 0.05f);
	StageSeconds += StepSeconds;
	switch (Stage)
	{
	case EStage::Playing:
		UpdatePlaying(StepSeconds);
		UpdateSkip(StepSeconds);
		break;
	case EStage::TitleRising:
	{
		const float Darkness = FMath::SmoothStep(0.0f, TitleRiseSeconds * 0.6f, StageSeconds);
		ShotSeconds += StepSeconds;
		PrologueWidget->ShowShot(ShotIndex, ShotSeconds, Timings.IsValidIndex(ShotIndex) ? Timings[ShotIndex].Seconds : 1.0f, 1.0f - Darkness);
		PrologueWidget->SetTitleAmount(FMath::SmoothStep(TitleRiseSeconds * 0.5f, TitleRiseSeconds, StageSeconds));
		if (StageSeconds > TitleRiseSeconds + 0.1f)
		{
			Stage = EStage::TitleResting;
			StageSeconds = 0.0f;
			OnReadyForPlace.ExecuteIfBound();
		}
		break;
	}
	case EStage::TitleResting:
		if (StageSeconds > TitleRestSeconds)
		{
			Stage = EStage::Opening;
			StageSeconds = 0.0f;
		}
		break;
	case EStage::Opening:
		PrologueWidget->SetTitleAmount(1.0f - FMath::SmoothStep(0.0f, TitleFadeSeconds, StageSeconds));
		PrologueWidget->SetScreenAmount(1.0f - FMath::SmoothStep(TitleFadeSeconds, TitleFadeSeconds + OpenSeconds, StageSeconds));
		if (StageSeconds > TitleFadeSeconds)
		{
			LockPlayer(false);
		}
		if (StageSeconds > TitleFadeSeconds + OpenSeconds)
		{
			Destroy();
		}
		break;
	}
}

void APrologueActor::UpdatePlaying(float DeltaTime)
{
	using namespace PrologueSettings;

	if (!Shots.IsValidIndex(ShotIndex))
	{
		StartTitle(3.0f);
		return;
	}

	ShotSeconds += DeltaTime;
	const FPrologueShot& Shot = Shots[ShotIndex];
	const float WholeSeconds = Timings[ShotIndex].Seconds;
	// 앞 장면은 다음 장면이 다 떠오를 때까지 뒤에서 계속 움직인다.
	if (ShotIndex > 0)
	{
		const float PreviousSeconds = Timings[ShotIndex - 1].Seconds;
		const bool bCovered = ShotSeconds >= DissolveSeconds;
		PrologueWidget->ShowShot(ShotIndex - 1, PreviousSeconds + ShotSeconds, PreviousSeconds + DissolveSeconds, bCovered ? 0.0f : 1.0f);
	}
	PrologueWidget->ShowShot(ShotIndex, ShotSeconds, WholeSeconds + DissolveSeconds, FMath::SmoothStep(0.0f, DissolveSeconds, ShotSeconds));
	PrologueWidget->SetWeather(Shot.Weather);
	PrologueWidget->SetYear(Shot.YearLabel);
	UpdateLines(Shot);

	if (ShotSeconds < WholeSeconds)
	{
		return;
	}
	if (ShotIndex == Shots.Num() - 1)
	{
		StartTitle(5.0f);
		return;
	}
	++ShotIndex;
	ShotSeconds = 0.0f;
	NextLine = 0;
}

void APrologueActor::UpdateLines(const FPrologueShot& Shot)
{
	const TArray<FVector2f>& LineTimes = Timings[ShotIndex].Lines;
	UStorySoundSubsystem* Sounds = GetSounds();
	if (LineTimes.IsValidIndex(NextLine) && ShotSeconds >= LineTimes[NextLine].X)
	{
		const FPrologueLine& Line = Shot.Lines[NextLine];
		PrologueWidget->SetSubtitle(Line.Text);
		if (Sounds)
		{
			FVector ViewLocation;
			FRotator ViewRotation;
			GetPlayerController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
			Sounds->PlayVoiceLine(Line.VoiceName, ViewLocation);
		}
		++NextLine;
	}

	// 장면의 마지막 말이 끝나면 글을 거두고 음악을 다시 키운다.
	constexpr float SubtitleStaySeconds = 0.6f;
	if (NextLine == LineTimes.Num() && !LineTimes.IsEmpty() && ShotSeconds >= LineTimes.Last().Y + SubtitleStaySeconds)
	{
		PrologueWidget->SetSubtitle(FText::GetEmpty());
		if (Sounds)
		{
			Sounds->StopVoice();
		}
	}
}

void APrologueActor::UpdateSkip(float DeltaTime)
{
	if (Stage != EStage::Playing)
	{
		return;
	}
	const APlayerController* Controller = GetPlayerController();
	const bool bKeyDown = Controller->IsInputKeyDown(EKeys::E) || Controller->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	if (!bKeyDown)
	{
		bMaySkip = true;
	}
	HeldSeconds = bKeyDown && bMaySkip ? HeldSeconds + DeltaTime : 0.0f;
	PrologueWidget->SetSkipHint(true, FMath::Min(HeldSeconds / PrologueSettings::HoldToSkipSeconds, 1.0f));
	if (HeldSeconds >= PrologueSettings::HoldToSkipSeconds)
	{
		// 떠오르던 장면이 갑자기 또렷해지지 않게, 앞 장면은 바로 감춘다.
		PrologueWidget->ShowShot(ShotIndex - 1, 0.0f, 1.0f, 0.0f);
		StartTitle(1.8f);
	}
}

void APrologueActor::StartTitle(float MusicFadeSeconds)
{
	ShotIndex = FMath::Min(ShotIndex, Shots.Num() - 1);
	Stage = EStage::TitleRising;
	StageSeconds = 0.0f;
	PrologueWidget->SetWeather(EPrologueWeather::Clear);
	PrologueWidget->SetYear(FText::GetEmpty());
	PrologueWidget->SetSubtitle(FText::GetEmpty());
	PrologueWidget->SetSkipHint(false, 0.0f);
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		Sounds->StopPlace(MusicFadeSeconds);
	}
}

void APrologueActor::LockPlayer(bool bLock)
{
	if (bPlayerLocked == bLock || !IsValid(StoryPlayer))
	{
		return;
	}

	bPlayerLocked = bLock;
	if (StoryListener)
	{
		StoryListener->SetSuspended(bLock);
	}
	if (APlayerController* Controller = GetPlayerController())
	{
		Controller->SetIgnoreMoveInput(bLock);
		Controller->SetIgnoreLookInput(bLock);
		StoryPlayer->GetCharacterMovement()->StopMovementImmediately();
	}
}

APlayerController* APrologueActor::GetPlayerController() const
{
	return IsValid(StoryPlayer) ? Cast<APlayerController>(StoryPlayer->GetController()) : nullptr;
}

UStorySoundSubsystem* APrologueActor::GetSounds() const
{
	return GetWorld()->GetSubsystem<UStorySoundSubsystem>();
}
