#include "Story/DepartureNightActor.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Rescue/RescueWidget.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "World/StoryPlaceActor.h"

#define LOCTEXT_NAMESPACE "DepartureNight"

namespace DepartureNightSettings
{
	/** 책에 남길 두 사람을 고르려면 적어도 두 사람의 이야기는 들어야 한다. */
	constexpr int32 FewestWitnesses = 2;
	constexpr double GateReach = 360.0;
	constexpr float HoldToLeaveSeconds = 1.1f;

	/** 행렬을 바라보는 시간. 뒤쪽 절반 동안 화면이 어두워진다. */
	constexpr float WatchSeconds = 6.5f;
	constexpr float CoverStartSeconds = 2.8f;

	constexpr float RestSeconds = 1.5f;
	constexpr float SecondsPerLetter = 0.115f;
	constexpr float SentencePauseSeconds = 0.75f;
	constexpr float ReadSeconds = 2.9f;
	/** 마지막 날의 글은 다음 장소를 세우는 몇 초 동안에도 화면에 남아 있다. */
	constexpr float LastReadSeconds = 1.6f;

	constexpr float TextFadeSeconds = 1.6f;
	constexpr float CoverOpenSeconds = 3.0f;
	constexpr int32 CoverLayer = 50;

	/** 문밖의 행렬이 있는 쪽 (문을 기준으로 한 cm) */
	const FVector ProcessionOffset(2300.0, 0.0, 150.0);
}

ADepartureNightActor::ADepartureNightActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ADepartureNightActor::Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, int32 NewWitnessCount)
{
	NightPlace = NewPlace;
	NightPlayer = NewCharacter;
	WitnessCount = NewWitnessCount;
	if (!NightPlace || !NightPlayer)
	{
		return;
	}
	NightListener = NightPlayer->FindComponentByClass<UTestimonyListenerComponent>();

	FTransform Gate;
	if (!NightPlace->FindMark(TEXT("Exit"), Gate))
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No gate to end the night at"));
		NightListener = nullptr;
		return;
	}
	GateLocation = Gate.GetLocation();

	if (APlayerController* Controller = GetPlayerController())
	{
		GuideWidget = CreateWidget<URescueWidget>(Controller, URescueWidget::StaticClass());
		if (GuideWidget)
		{
			GuideWidget->SetTitle(FText::GetEmpty());
			GuideWidget->AddToViewport();
		}
	}
}

void ADepartureNightActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LockPlayer(false);
	if (GuideWidget)
	{
		GuideWidget->RemoveFromParent();
		GuideWidget = nullptr;
	}
	if (DaysWidget)
	{
		DaysWidget->RemoveFromParent();
		DaysWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ADepartureNightActor::EnterStage(EStage NewStage)
{
	Stage = NewStage;
	StageSeconds = 0.0f;
}

void ADepartureNightActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(NightPlayer) || !NightListener || !GetPlayerController())
	{
		return;
	}

	StageSeconds += DeltaTime;
	switch (Stage)
	{
	case EStage::Alley:
		UpdateAlley(DeltaTime);
		break;

	case EStage::Watching:
		UpdateWatching(DeltaTime);
		break;

	case EStage::Resting:
		if (StageSeconds >= DepartureNightSettings::RestSeconds)
		{
			StartDay(DayIndex);
		}
		break;

	case EStage::Writing:
		UpdateWriting(DeltaTime);
		break;

	case EStage::Reading:
	{
		const bool bLastDay = DayIndex >= Days.Num() - 1;
		const float WantedSeconds = bLastDay ? DepartureNightSettings::LastReadSeconds : DepartureNightSettings::ReadSeconds;
		// 마지막 글은 화면에 다 나타난 뒤에 넘어가야 한다.
		if (StageSeconds < WantedSeconds && (bLastDay || !WasSkipPressed()))
		{
			break;
		}
		if (!bLastDay)
		{
			StartDay(DayIndex + 1);
			break;
		}
		DaysWidget->SetHintVisible(false);
		EnterStage(EStage::Opening);
		OnDaysPassed.ExecuteIfBound();
		break;
	}

	case EStage::Opening:
		UpdateOpening(DeltaTime);
		break;
	}
}

void ADepartureNightActor::UpdateAlley(float DeltaTime)
{
	if (!GuideWidget)
	{
		return;
	}

	// 이야기를 듣거나 책을 펼친 동안에는 안내를 감춘다.
	if (NightListener->IsListening() || NightListener->IsSuspended())
	{
		GuideWidget->SetPrompt(FText::GetEmpty(), 0.0f);
		GuideWidget->SetMarks({});
		HeldSeconds = 0.0f;
		return;
	}

	const int32 HeardCount = NightListener->GetHeardWitnessIds().Num();
	const bool bHeardAll = HeardCount >= WitnessCount;
	if (bHeardAll && !bGuideShown)
	{
		bGuideShown = true;
		GuideWidget->SetTitle(LOCTEXT("Title", "임금이 떠나는 밤"));
		TArray<FRescueObjective> Objectives;
		Objectives.Add({ LOCTEXT("GoalGate", "골목 끝의 문으로 간다"), false });
		GuideWidget->SetObjectives(Objectives);
		GuideWidget->ShowNote(LOCTEXT("GuideTitle", "밤이 깊었다"), LOCTEXT("GuideBody", "문밖에서 행렬이 움직이기 시작했다. 골목 끝의 문으로 가면 보일 것이다."), 8.0f);
	}

	TArray<FRescueMark> Marks;
	if (bHeardAll)
	{
		Marks.Add({ TEXT("Gate"), LOCTEXT("GateMark", "문"), GateLocation + FVector(100.0, 0.0, 215.0) });
	}
	GuideWidget->SetMarks(Marks);

	const FVector PlayerLocation = NightPlayer->GetActorLocation();
	const bool bAtGate = FVector::Dist2D(PlayerLocation, GateLocation) < DepartureNightSettings::GateReach || PlayerLocation.X > GateLocation.X;
	if (!bAtGate)
	{
		HeldSeconds = 0.0f;
		GuideWidget->SetPrompt(FText::GetEmpty(), 0.0f);
		return;
	}
	if (HeardCount < FMath::Min(DepartureNightSettings::FewestWitnesses, WitnessCount))
	{
		HeldSeconds = 0.0f;
		GuideWidget->SetPrompt(LOCTEXT("TooFew", "아직 밤을 마칠 수 없다. 골목 사람들의 이야기를 더 들어야 한다"), 0.0f);
		return;
	}

	const APlayerController* Controller = GetPlayerController();
	const bool bKeyDown = Controller->IsInputKeyDown(EKeys::E) || Controller->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	HeldSeconds = bKeyDown ? HeldSeconds + DeltaTime : 0.0f;
	GuideWidget->SetPrompt(bHeardAll
		? LOCTEXT("Leave", "[E] 꾹 눌러 떠나는 행렬을 바라본다")
		: LOCTEXT("LeaveEarly", "[E] 꾹 눌러 밤을 마친다 · 아직 듣지 못한 이야기가 있다"),
		FMath::Min(HeldSeconds / DepartureNightSettings::HoldToLeaveSeconds, 1.0f));
	if (HeldSeconds >= DepartureNightSettings::HoldToLeaveSeconds)
	{
		StartWatching();
	}
}

void ADepartureNightActor::StartWatching()
{
	APlayerController* Controller = GetPlayerController();
	DaysWidget = CreateWidget<UPassingDaysWidget>(Controller, UPassingDaysWidget::StaticClass());
	if (!DaysWidget)
	{
		return;
	}

	Days = MakeDays();
	DayIndex = 0;
	DaysWidget->SetDays(Days);
	DaysWidget->AddToViewport(DepartureNightSettings::CoverLayer);

	GuideWidget->RemoveFromParent();
	GuideWidget = nullptr;
	LockPlayer(true);
	bSkipKeyWasDown = true;
	EnterStage(EStage::Watching);
}

void ADepartureNightActor::UpdateWatching(float DeltaTime)
{
	using namespace DepartureNightSettings;

	// 천천히 행렬 쪽으로 고개를 돌린다.
	APlayerController* Controller = GetPlayerController();
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FRotator WantedRotation = (GateLocation + ProcessionOffset - ViewLocation).Rotation();
	Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), WantedRotation, DeltaTime, 1.6f));

	DaysWidget->SetCover(FMath::SmoothStep(CoverStartSeconds, WatchSeconds - 0.4f, StageSeconds));
	if (StageSeconds < WatchSeconds)
	{
		return;
	}
	DaysWidget->SetCover(1.0f);
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		// 밤의 소리를 거두고, 사흘 내내 이어지는 음악 한 곡을 튼다.
		FPlaceSounds DaysSounds;
		DaysSounds.MusicFile = TEXT("Places/PassingDays_Music.wav");
		DaysSounds.MusicFadeSeconds = 0.8f;
		Sounds->StartPlace(DaysSounds);
	}
	EnterStage(EStage::Resting);
}

void ADepartureNightActor::StartDay(int32 NewDayIndex)
{
	DayIndex = NewDayIndex;
	WrittenLetters = 0.0f;
	// 날의 이름이 먼저 떠오르고 글이 뒤따른다.
	PauseLeft = 1.1f;
	DaysWidget->SetCurrentDay(DayIndex);
	DaysWidget->SetHintVisible(true);
	EnterStage(EStage::Writing);
}

void ADepartureNightActor::UpdateWriting(float DeltaTime)
{
	const int32 LetterCount = DaysWidget->GetLetterCount(DayIndex);
	if (WasSkipPressed())
	{
		WrittenLetters = LetterCount;
	}
	else if (PauseLeft > 0.0f)
	{
		PauseLeft -= DeltaTime;
	}
	else
	{
		const int32 LettersBefore = FMath::FloorToInt32(WrittenLetters);
		WrittenLetters += DeltaTime / DepartureNightSettings::SecondsPerLetter;
		const int32 LettersAfter = FMath::Min(FMath::FloorToInt32(WrittenLetters), LetterCount);
		for (int32 LetterIndex = LettersBefore; LetterIndex < LettersAfter; ++LetterIndex)
		{
			if (DaysWidget->IsSentenceEnd(DayIndex, LetterIndex))
			{
				PauseLeft = DepartureNightSettings::SentencePauseSeconds;
			}
		}
	}

	// 번지는 글자까지 다 보이도록 조금 넉넉하게 센다.
	constexpr float ExtraLetters = 3.0f;
	DaysWidget->ShowLetters(DayIndex, WrittenLetters >= LetterCount ? LetterCount + ExtraLetters : WrittenLetters);
	if (WrittenLetters >= LetterCount)
	{
		EnterStage(EStage::Reading);
	}
}

void ADepartureNightActor::UpdateOpening(float DeltaTime)
{
	using namespace DepartureNightSettings;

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

TArray<FStoryDay> ADepartureNightActor::MakeDays() const
{
	FStoryDay First;
	First.DayName = LOCTEXT("Day_1_Name", "첫째 날");
	First.Rows = { LOCTEXT("Day_1_Row_1", "날이 밝자 모두 알게 되었다. 대궐이 비어 있었다.") };
	if (NightListener->GetKnowledge().Contains(TEXT("GranaryKeeper.Tell")))
	{
		First.Rows.Add(LOCTEXT("Day_1_Row_2", "벌써 비어 있는 집이 셋이었다."));
	}

	FStoryDay Second;
	Second.DayName = LOCTEXT("Day_2_Name", "둘째 날");
	Second.Rows = { LOCTEXT("Day_2_Row_1", "짐을 진 사람들이 남쪽으로 갔다. 할머니의 대문은 열려 있었다.") };

	FStoryDay Third;
	Third.DayName = LOCTEXT("Day_3_Name", "셋째 날");
	Third.Rows = { LOCTEXT("Day_3_Row_1", "북쪽 하늘에 연기가 올랐다.") };
	return { First, Second, Third };
}

bool ADepartureNightActor::WasSkipPressed()
{
	const APlayerController* Controller = GetPlayerController();
	const bool bKeyDown = Controller->IsInputKeyDown(EKeys::E) || Controller->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left)
		|| Controller->IsInputKeyDown(EKeys::LeftMouseButton) || Controller->IsInputKeyDown(EKeys::Enter);
	const bool bPressed = bKeyDown && !bSkipKeyWasDown;
	bSkipKeyWasDown = bKeyDown;
	return bPressed;
}

void ADepartureNightActor::LockPlayer(bool bLock)
{
	if (bPlayerLocked == bLock || !IsValid(NightPlayer))
	{
		return;
	}

	bPlayerLocked = bLock;
	if (NightListener)
	{
		NightListener->SetSuspended(bLock);
	}
	if (APlayerController* Controller = GetPlayerController())
	{
		Controller->SetIgnoreMoveInput(bLock);
		Controller->SetIgnoreLookInput(bLock);
		NightPlayer->GetCharacterMovement()->StopMovementImmediately();
	}
}

APlayerController* ADepartureNightActor::GetPlayerController() const
{
	return IsValid(NightPlayer) ? Cast<APlayerController>(NightPlayer->GetController()) : nullptr;
}

UStorySoundSubsystem* ADepartureNightActor::GetSounds() const
{
	return GetWorld()->GetSubsystem<UStorySoundSubsystem>();
}

#undef LOCTEXT_NAMESPACE
