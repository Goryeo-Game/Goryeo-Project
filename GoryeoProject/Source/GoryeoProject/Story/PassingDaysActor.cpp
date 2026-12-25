#include "Story/PassingDaysActor.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/TestimonyListenerComponent.h"

#define LOCTEXT_NAMESPACE "PassingDays"

namespace PassingDaysSettings
{
	constexpr float RestSeconds = 1.5f;
	constexpr float SentencePauseSeconds = 0.75f;
	constexpr float ReadSeconds = 2.9f;
	/** 마지막 글은 다음 장소를 세우는 몇 초 동안에도 화면에 남아 있다. */
	constexpr float LastReadSeconds = 1.6f;
	constexpr float TextFadeSeconds = 1.6f;
	constexpr float CoverOpenSeconds = 3.0f;
	constexpr int32 CoverLayer = 50;
	/** 넘기는 키를 누르고 있을 때 시간이 흐르는 빠르기 */
	constexpr float HurryScale = 7.0f;
	/** 돌아간다는 말이 화면에 나타날 시간 */
	constexpr float ReturnSeconds = 0.25f;
}

APassingDaysActor::APassingDaysActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void APassingDaysActor::Begin(AGoryeoProjectCharacter* NewCharacter, const FPassingDaysScene& NewScene)
{
	StoryPlayer = NewCharacter;
	DaysScene = NewScene;
	APlayerController* Controller = GetPlayerController();
	if (!Controller)
	{
		return;
	}
	StoryListener = StoryPlayer->FindComponentByClass<UTestimonyListenerComponent>();

	DaysWidget = CreateWidget<UPassingDaysWidget>(Controller, UPassingDaysWidget::StaticClass());
	if (DaysWidget)
	{
		DaysWidget->SetDays(DaysScene.Days);
		DaysWidget->AddToViewport(PassingDaysSettings::CoverLayer);
	}
	LockPlayer(true);
}

void APassingDaysActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LockPlayer(false);
	if (DaysWidget)
	{
		DaysWidget->RemoveFromParent();
		DaysWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void APassingDaysActor::EnterStage(EStage NewStage)
{
	Stage = NewStage;
	StageSeconds = 0.0f;
}

void APassingDaysActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!DaysWidget || !GetPlayerController())
	{
		return;
	}

	const bool bCanHurry = Stage == EStage::Covering || Stage == EStage::Resting || Stage == EStage::Writing;
	const float StoryDelta = bCanHurry ? DeltaTime * GetHurry() : DeltaTime;
	StageSeconds += StoryDelta;
	switch (Stage)
	{
	case EStage::Covering:
		UpdateCovering();
		break;
	case EStage::Resting:
		if (WasSkipPressed() || StageSeconds >= PassingDaysSettings::RestSeconds)
		{
			StartDay(0);
		}
		break;
	case EStage::Writing:
		UpdateWriting(StoryDelta);
		break;
	case EStage::Reading:
		UpdateReading();
		break;
	case EStage::Opening:
		UpdateOpening(DeltaTime);
		break;
	case EStage::Returning:
		// 장소를 다시 세우는 몇 초 동안 화면이 멈추므로, 안내가 나타난 뒤에 돌아간다.
		if (StageSeconds >= PassingDaysSettings::ReturnSeconds)
		{
			EnterStage(EStage::Finished);
			OnDaysPassed.ExecuteIfBound();
		}
		break;
	case EStage::Finished:
		break;
	}
}

void APassingDaysActor::UpdateCovering()
{
	const float CoverEnd = DaysScene.CoverDelay + DaysScene.CoverSeconds;
	DaysWidget->SetCover(FMath::SmoothStep(DaysScene.CoverDelay, CoverEnd, StageSeconds));
	if (StageSeconds < CoverEnd)
	{
		return;
	}

	DaysWidget->SetCover(1.0f);
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		// 앞 장소의 소리를 거두고, 글이 이어지는 동안 음악 한 곡을 튼다.
		FPlaceSounds DaysSounds;
		DaysSounds.MusicFile = TEXT("Places/PassingDays_Music.wav");
		DaysSounds.MusicFadeSeconds = 0.8f;
		Sounds->StartPlace(DaysSounds);
	}
	EnterStage(EStage::Resting);
}

void APassingDaysActor::StartDay(int32 NewDayIndex)
{
	DayIndex = NewDayIndex;
	WrittenLetters = 0.0f;
	// 날의 이름이 먼저 떠오르고 글이 뒤따른다.
	PauseLeft = 1.1f;
	DaysWidget->SetCurrentDay(DayIndex);
	DaysWidget->SetHint(LOCTEXT("SkipHint", "[E] 넘기기"));
	EnterStage(EStage::Writing);
}

void APassingDaysActor::UpdateWriting(float DeltaTime)
{
	const int32 LetterCount = DaysWidget->GetLetterCount(DayIndex);
	if (WasSkipPressed())
	{
		WrittenLetters = static_cast<float>(LetterCount);
	}
	else if (PauseLeft > 0.0f)
	{
		PauseLeft -= DeltaTime;
	}
	else
	{
		const int32 LettersBefore = FMath::FloorToInt32(WrittenLetters);
		WrittenLetters += DeltaTime / FMath::Max(DaysScene.SecondsPerLetter, 0.01f);
		const int32 LettersAfter = FMath::Min(FMath::FloorToInt32(WrittenLetters), LetterCount);
		for (int32 LetterIndex = LettersBefore; LetterIndex < LettersAfter; ++LetterIndex)
		{
			if (DaysWidget->IsSentenceEnd(DayIndex, LetterIndex))
			{
				PauseLeft = PassingDaysSettings::SentencePauseSeconds;
			}
		}
	}

	// 번지는 글자까지 다 보이도록 조금 넉넉하게 센다.
	constexpr float ExtraLetters = 3.0f;
	const bool bWritten = WrittenLetters >= LetterCount;
	DaysWidget->ShowLetters(DayIndex, bWritten ? LetterCount + ExtraLetters : WrittenLetters);
	if (bWritten)
	{
		EnterStage(EStage::Reading);
	}
}

void APassingDaysActor::UpdateReading()
{
	const bool bLastDay = DayIndex >= DaysScene.Days.Num() - 1;
	if (!bLastDay)
	{
		if (WasSkipPressed() || StageSeconds >= PassingDaysSettings::ReadSeconds)
		{
			StartDay(DayIndex + 1);
		}
		return;
	}

	if (DaysScene.bEnding)
	{
		DaysWidget->SetHint(DaysScene.EndingHint.IsEmpty() ? LOCTEXT("RestartHint", "[E] 시작 화면으로 돌아간다") : DaysScene.EndingHint);
		// 앞의 글도 다시 또렷하게 보여 준다.
		DaysWidget->SetAllDaysClear(true);
		if (WasSkipPressed())
		{
			DaysWidget->SetHint(DaysScene.ReturningHint.IsEmpty() ? LOCTEXT("ReturningHint", "시작 화면으로 돌아가는 중") : DaysScene.ReturningHint);
			EnterStage(EStage::Returning);
		}
		return;
	}

	// 마지막 글은 화면에 다 나타난 뒤에 넘어가야 한다.
	if (StageSeconds >= PassingDaysSettings::LastReadSeconds)
	{
		DaysWidget->SetHint(FText::GetEmpty());
		EnterStage(EStage::Opening);
		OnDaysPassed.ExecuteIfBound();
	}
}

void APassingDaysActor::UpdateOpening(float DeltaTime)
{
	using namespace PassingDaysSettings;

	// 장소를 세우느라 멈췄던 시간이 한꺼번에 흘러 화면이 갑자기 열리지 않게 한다.
	constexpr float LongestStep = 0.05f;
	StageSeconds -= FMath::Max(DeltaTime - LongestStep, 0.0f);

	DaysWidget->SetTextAmount(1.0f - FMath::SmoothStep(0.3f, TextFadeSeconds, StageSeconds));
	DaysWidget->SetCover(1.0f - FMath::SmoothStep(TextFadeSeconds, TextFadeSeconds + CoverOpenSeconds, StageSeconds));
	if (StageSeconds > TextFadeSeconds)
	{
		LockPlayer(false);
	}
	if (StageSeconds > TextFadeSeconds + CoverOpenSeconds)
	{
		Destroy();
	}
}

bool APassingDaysActor::WasSkipPressed() const
{
	const APlayerController* Controller = GetPlayerController();
	return Controller->WasInputKeyJustPressed(EKeys::E) || Controller->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)
		|| Controller->WasInputKeyJustPressed(EKeys::LeftMouseButton) || Controller->WasInputKeyJustPressed(EKeys::Enter);
}

float APassingDaysActor::GetHurry()
{
	const APlayerController* Controller = GetPlayerController();
	const bool bKeyDown = Controller->IsInputKeyDown(EKeys::E) || Controller->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	if (!bKeyDown)
	{
		bMayHurry = true;
	}
	return bKeyDown && bMayHurry ? PassingDaysSettings::HurryScale : 1.0f;
}

void APassingDaysActor::LockPlayer(bool bLock)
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

APlayerController* APassingDaysActor::GetPlayerController() const
{
	return IsValid(StoryPlayer) ? Cast<APlayerController>(StoryPlayer->GetController()) : nullptr;
}

UStorySoundSubsystem* APassingDaysActor::GetSounds() const
{
	return GetWorld()->GetSubsystem<UStorySoundSubsystem>();
}

#undef LOCTEXT_NAMESPACE
