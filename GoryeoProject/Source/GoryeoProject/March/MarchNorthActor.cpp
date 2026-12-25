#include "March/MarchNorthActor.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "March/MarchColumnActor.h"
#include "Rescue/RescueWidget.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/RecordBookComponent.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "Testimony/WitnessActor.h"
#include "World/StoryPersonActor.h"
#include "World/StoryPlaceActor.h"

#define LOCTEXT_NAMESPACE "MarchNorth"

namespace MarchNorthSettings
{
	/** 한 때에 걷는 길. 길 위의 시작과 길이 (cm) */
	struct FLeg
	{
		float Start;
		float Length;
	};
	const FLeg FirstLeg = { 0.0f, 6500.0f };
	const FLeg SecondLeg = { 6500.0f, 6500.0f };
	const FLeg ThirdLeg = { 13000.0f, 5000.0f };
	const FLeg LastLeg = { 18200.0f, 750.0f };

	constexpr float ColumnSpeed = 85.0f;
	/** 묶인 자리에서 벗어날 수 있는 거리 (cm) */
	constexpr double FarthestBack = -80.0;
	constexpr double FarthestFront = 68.0;
	constexpr double FarthestLeft = -52.0;
	constexpr double FarthestRight = 74.0;
	constexpr float TightAhead = -74.0f;
	constexpr float SecondsUntilRopeLine = 1.6f;

	/** 첫째 날, 말 탄 군사가 다가오기 시작하는 자리 */
	constexpr float RiderStart = 3350.0f;
	constexpr float RiderNoticeAhead = 210.0f;
	/** 이보다 아래를 보고 있으면 고개를 숙인 것이다. (도) */
	constexpr double BowedPitch = -17.0;
	constexpr float SecondsUntilNoticed = 1.5f;
	constexpr float RiderStopSeconds = 5.0f;

	/** 이튿날, 솔이가 처지기 시작하는 자리 */
	constexpr float SoliStart = 3950.0f;
	constexpr float SoliShift = -80.0f;
	constexpr float SlowedAhead = -34.0f;
	constexpr float SecondsToHelp = 1.4f;
	constexpr float SecondsUntilFall = 12.0f;
	constexpr float FallenSeconds = 4.5f;

	constexpr double HintLookDistance = 900.0;
	/** 이만큼 앞에 이르면 바라보지 않아도 눈에 들어온다. */
	constexpr double HintPassAhead = 60.0;
	/** 발소리 파일의 길이보다 조금 짧게 이어 틀어 끊기지 않게 한다. */
	constexpr float StepSoundSeconds = 7.0f;

	constexpr double SeatReach = 26.0;
	constexpr double WitnessReach = 300.0;
	constexpr float HoldToSleepSeconds = 1.2f;

	FLeg GetLeg(EMarchStage Stage)
	{
		switch (Stage)
		{
		case EMarchStage::SecondDay:
			return SecondLeg;
		case EMarchStage::ThirdDay:
			return ThirdLeg;
		case EMarchStage::LastMorning:
			return LastLeg;
		default:
			return FirstLeg;
		}
	}
}

AMarchNorthActor::AMarchNorthActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMarchNorthActor::Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, EMarchStage NewStage)
{
	Leave();
	MarchPlace = NewPlace;
	MarchPlayer = NewCharacter;
	Stage = NewStage;
	APlayerController* Controller = GetPlayerController();
	if (!MarchPlace || !Controller)
	{
		return;
	}
	MarchListener = MarchPlayer->FindComponentByClass<UTestimonyListenerComponent>();
	RecordBook = MarchPlayer->FindComponentByClass<URecordBookComponent>();
	if (!MarchColumn)
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = this;
		MarchColumn = GetWorld()->SpawnActor<AMarchColumnActor>(MarchPlace->GetActorLocation(), FRotator::ZeroRotator, SpawnParameters);
	}
	if (!MarchListener || !MarchColumn)
	{
		return;
	}

	if (RecordBook)
	{
		RecordBook->SetLocked(true);
	}
	LowStance.Begin(MarchPlayer);
	JumpCountBefore = MarchPlayer->JumpMaxCount;
	MarchPlayer->JumpMaxCount = 0;

	GuideWidget = CreateWidget<URescueWidget>(Controller, URescueWidget::StaticClass());
	if (GuideWidget)
	{
		GuideWidget->SetTitle(NorthMarch::GetTitle(Stage));
		GuideWidget->AddToViewport();
	}

	LinesLeft = NorthMarch::GetLines(Stage);
	HintsLeft = NorthMarch::GetHints(Stage);
	SpeechTimeLeft = 0.0f;
	bStageOver = false;
	ShownHeardCount = INDEX_NONE;
	if (NorthMarch::IsNight(Stage))
	{
		BeginNight();
	}
	else
	{
		BeginWalk();
	}
	SpawnWitnesses();
	RefreshObjectives();
	bRunning = true;
}

void AMarchNorthActor::Leave()
{
	if (!bRunning)
	{
		return;
	}
	bRunning = false;

	for (AWitnessActor* Witness : Witnesses)
	{
		if (IsValid(Witness))
		{
			Witness->Destroy();
		}
	}
	Witnesses.Reset();
	if (IsValid(MarchColumn))
	{
		MarchColumn->Clear();
	}
	LowStance.End();
	if (IsValid(MarchPlayer))
	{
		MarchPlayer->JumpMaxCount = JumpCountBefore;
	}
	if (IsValid(RecordBook))
	{
		RecordBook->SetLocked(false);
	}
	if (GuideWidget)
	{
		GuideWidget->RemoveFromParent();
		GuideWidget = nullptr;
	}
}

void AMarchNorthActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Leave();
	if (IsValid(MarchColumn))
	{
		MarchColumn->Destroy();
	}
	MarchColumn = nullptr;
	Super::EndPlay(EndPlayReason);
}

void AMarchNorthActor::BeginWalk()
{
	const MarchNorthSettings::FLeg Leg = MarchNorthSettings::GetLeg(Stage);
	LegLength = Leg.Length;
	WalkedDistance = 0.0f;
	SpeedScale = 0.0f;
	StepSoundTimeLeft = 0.0f;
	TightSeconds = 0.0f;
	bRopeLineSaid = false;
	RiderEvent = Stage == EMarchStage::FirstDay ? ERiderEvent::None : ERiderEvent::Over;
	RiderSeconds = 0.0f;
	ExposedSeconds = 0.0f;
	SoliEvent = Stage == EMarchStage::SecondDay ? ESoliEvent::None : ESoliEvent::Over;
	SoliSeconds = 0.0f;
	SlowSeconds = 0.0f;

	const bool bMakdongMissing = Stage == EMarchStage::LastMorning;
	MarchColumn->LineUp(*MarchPlace, Leg.Start, bMakdongMissing);

	FVector SlotLocation;
	FVector SlotDirection;
	MarchColumn->FindPlayerSlot(SlotLocation, SlotDirection);
	FRotator StartRotation = SlotDirection.Rotation();
	if (const AStoryPersonActor* Gopdan = bMakdongMissing ? MarchColumn->FindPerson(TEXT("Gopdan")) : nullptr)
	{
		// 뒤에서 부르는 소리에 돌아본 채로 시작한다.
		StartRotation = (Gopdan->GetActorLocation() - SlotLocation).GetSafeNormal2D().Rotation();
	}
	const FVector StandingLocation = SlotLocation + FVector(0.0, 0.0, MarchPlayer->GetSimpleCollisionHalfHeight() + 3.0);
	MarchPlayer->SetActorLocationAndRotation(StandingLocation, StartRotation, false, nullptr, ETeleportType::TeleportPhysics);
	GetPlayerController()->SetControlRotation(StartRotation);
	MarchColumn->UpdateRopes(SlotLocation);
}

void AMarchNorthActor::BeginNight()
{
	MarchColumn->SitDown(*MarchPlace, Stage);
	SeatLocation = MarchPlayer->GetActorLocation();
	HeldSeconds = 0.0f;
	CoughTimeLeft = 5.0f;
}

void AMarchNorthActor::SpawnWitnesses()
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FWitnessTestimony& Testimony : NorthMarch::GetWitnesses(Stage, MarchListener->GetKnowledge()))
	{
		// 이름 뒤에는 며칠째인지를 나타내는 번호가 붙어 있다.
		const FString PersonName = Testimony.WitnessId.ToString().LeftChop(1);
		const AStoryPersonActor* Person = MarchColumn->FindPerson(PersonName);
		if (!Person)
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("No person for witness %s"), *Testimony.WitnessId.ToString());
			continue;
		}
		const FRotator Facing = (MarchPlayer->GetActorLocation() - Person->GetActorLocation()).GetSafeNormal2D().Rotation();
		if (AWitnessActor* Witness = GetWorld()->SpawnActor<AWitnessActor>(Person->GetActorLocation(), Facing, SpawnParameters))
		{
			Witness->SetTestimony(Testimony);
			Witness->SetPlaceholderVisible(false);
			Witnesses.Add(Witness);
		}
	}
}

void AMarchNorthActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bRunning || !IsValid(MarchPlayer) || !IsValid(MarchColumn) || !GetPlayerController())
	{
		return;
	}

	// 장소를 세우느라 멈췄던 시간이 한꺼번에 흐르지 않게 한다.
	const float StepDelta = FMath::Min(DeltaTime, 0.1f);
	if (SpeechTimeLeft > 0.0f)
	{
		SpeechTimeLeft -= StepDelta;
		if (UStorySoundSubsystem* Sounds = SpeechTimeLeft <= 0.0f && !MarchListener->IsListening() ? GetSounds() : nullptr)
		{
			Sounds->StopVoice();
		}
	}

	if (NorthMarch::IsNight(Stage))
	{
		UpdateNight(StepDelta);
	}
	else
	{
		UpdateWalk(StepDelta);
	}
}

bool AMarchNorthActor::IsWaitingForTalk() const
{
	return !Witnesses.IsEmpty() && CountHeard() < Witnesses.Num();
}

void AMarchNorthActor::UpdateWalk(float DeltaTime)
{
	using namespace MarchNorthSettings;

	// 화면이 아직 어둡거나 이야기를 듣는 동안에는 줄도 기다린다. 다 걸은 뒤에는 어두워질 때까지 계속 걷는다.
	const bool bHeld = !bStageOver && (MarchListener->IsSuspended() || MarchListener->IsListening());
	const bool bWaiting = IsWaitingForTalk();
	const bool bFallen = SoliEvent == ESoliEvent::Fallen;
	const float PlayerAhead = KeepInLine(ColumnSpeed * SpeedScale);

	float WantedScale = bHeld || bWaiting || bFallen ? 0.0f : 1.0f;
	if (!bStageOver && PlayerAhead < SlowedAhead)
	{
		// 한 사람이 처지면 줄 전체가 느려진다.
		WantedScale *= FMath::GetMappedRangeValueClamped(FVector2f(static_cast<float>(FarthestBack), SlowedAhead), FVector2f(0.55f, 1.0f), PlayerAhead);
	}
	SpeedScale = FMath::FInterpConstantTo(SpeedScale, WantedScale, DeltaTime, 0.9f);

	const float StepDistance = ColumnSpeed * SpeedScale * DeltaTime;
	WalkedDistance += StepDistance;
	MarchColumn->Advance(StepDistance, DeltaTime);
	MarchColumn->UpdateRopes(MarchPlayer->GetActorLocation() - FVector(0.0, 0.0, MarchPlayer->GetSimpleCollisionHalfHeight()));
	UpdateSteps(DeltaTime, StepDistance);

	if (bStageOver || bHeld || !GuideWidget)
	{
		if (GuideWidget)
		{
			GuideWidget->SetPrompt(FText::GetEmpty(), 0.0f);
		}
		return;
	}
	UpdateBookNote();
	if (CountHeard() != ShownHeardCount)
	{
		RefreshObjectives();
	}
	if (bWaiting)
	{
		if (AStoryPersonActor* Gopdan = MarchColumn->FindPerson(TEXT("Gopdan")))
		{
			Gopdan->TurnToward(MarchPlayer->GetActorLocation(), DeltaTime);
		}
		return;
	}
	if (!Witnesses.IsEmpty())
	{
		// 걷기 시작하면 말을 거는 자리도 거둔다.
		for (AWitnessActor* Witness : Witnesses)
		{
			Witness->Destroy();
		}
		Witnesses.Reset();
	}

	GuideWidget->SetPrompt(FText::GetEmpty(), 0.0f);
	UpdateRider(DeltaTime);
	UpdateSoli(DeltaTime, PlayerAhead);
	UpdateLines(DeltaTime);
	UpdateHints();

	const bool bTight = PlayerAhead < TightAhead && SoliEvent != ESoliEvent::FallingBehind;
	TightSeconds = bTight ? TightSeconds + DeltaTime : 0.0f;
	if (!bRopeLineSaid && TightSeconds > SecondsUntilRopeLine && !IsSpeaking())
	{
		bRopeLineSaid = true;
		SayEvent(TEXT("RopeTight"));
	}

	if (WalkedDistance >= LegLength)
	{
		FinishStage();
	}
}

float AMarchNorthActor::KeepInLine(float ColumnSpeedNow)
{
	using namespace MarchNorthSettings;

	FVector SlotLocation;
	FVector Forward;
	MarchColumn->FindPlayerSlot(SlotLocation, Forward);
	const FVector RightSide(-Forward.Y, Forward.X, 0.0);
	const FVector PlayerLocation = MarchPlayer->GetActorLocation();
	const FVector Offset = PlayerLocation - SlotLocation;
	const double Ahead = FVector::DotProduct(Offset, Forward);
	const double Side = FVector::DotProduct(Offset, RightSide);
	const double AllowedAhead = FMath::Clamp(Ahead, FarthestBack, FarthestFront);
	const double AllowedSide = FMath::Clamp(Side, FarthestLeft, FarthestRight);
	if (AllowedAhead != Ahead || AllowedSide != Side)
	{
		FVector NewLocation = SlotLocation + Forward * AllowedAhead + RightSide * AllowedSide;
		NewLocation.Z = PlayerLocation.Z;
		MarchPlayer->SetActorLocation(NewLocation);
	}

	// 앞으로 나갈수록 느리게, 처질수록 빠르게 걸어 저절로 줄의 걸음에 맞게 한다.
	const float WalkScale = FMath::Clamp(1.0f - static_cast<float>(AllowedAhead) / 95.0f, 0.4f, 1.8f);
	MarchPlayer->GetCharacterMovement()->MaxWalkSpeed = FMath::Max(ColumnSpeedNow * WalkScale, 38.0f);
	return static_cast<float>(AllowedAhead);
}

void AMarchNorthActor::UpdateLines(float DeltaTime)
{
	const bool bEventRunning = RiderEvent == ERiderEvent::Passing || RiderEvent == ERiderEvent::Stopped || SoliEvent == ESoliEvent::FallingBehind;
	if (LinesLeft.IsEmpty() || IsSpeaking() || bEventRunning || WalkedDistance < LinesLeft[0].WalkedDistance)
	{
		return;
	}
	const FMarchLine NextLine = LinesLeft[0];
	LinesLeft.RemoveAt(0);
	Say(NextLine);
}

void AMarchNorthActor::UpdateRider(float DeltaTime)
{
	using namespace MarchNorthSettings;

	RiderSeconds += DeltaTime;
	switch (RiderEvent)
	{
	case ERiderEvent::None:
		if (WalkedDistance >= RiderStart && !IsSpeaking())
		{
			RiderEvent = ERiderEvent::Passing;
			MarchColumn->SendRider();
			SayEvent(TEXT("RiderComes"));
		}
		break;
	case ERiderEvent::Passing:
	{
		const float RiderAhead = MarchColumn->GetRiderAhead();
		GuideWidget->SetPrompt(LOCTEXT("BowHint", "고개를 숙인다 · 땅을 내려다본다"), 0.0f);
		const bool bBowed = FRotator::NormalizeAxis(GetPlayerController()->GetControlRotation().Pitch) < BowedPitch;
		if (FMath::Abs(RiderAhead) < RiderNoticeAhead && !bBowed)
		{
			ExposedSeconds += DeltaTime;
		}
		if (ExposedSeconds >= SecondsUntilNoticed)
		{
			// 눈이 마주쳤다. 막동이 일부러 비틀거려 눈길을 돌린다.
			RiderEvent = ERiderEvent::Stopped;
			RiderSeconds = 0.0f;
			MarchColumn->SetRiderStopped(true);
			MarchColumn->SetShift(TEXT("Makdong"), -42.0f);
			SayEvent(TEXT("RiderStops"));
		}
		else if (RiderAhead >= RiderNoticeAhead)
		{
			RiderEvent = ERiderEvent::Leaving;
			MarchListener->AddKnowledge(TEXT("March.Bowed"));
			SayEvent(TEXT("RiderGone"));
		}
		break;
	}
	case ERiderEvent::Stopped:
		if (RiderSeconds >= RiderStopSeconds)
		{
			RiderEvent = ERiderEvent::Leaving;
			MarchColumn->SetRiderStopped(false);
			MarchColumn->SetShift(TEXT("Makdong"), 0.0f);
		}
		break;
	default:
		break;
	}
}

void AMarchNorthActor::UpdateSoli(float DeltaTime, float PlayerAhead)
{
	using namespace MarchNorthSettings;

	SoliSeconds += DeltaTime;
	switch (SoliEvent)
	{
	case ESoliEvent::None:
		if (WalkedDistance >= SoliStart && !IsSpeaking())
		{
			SoliEvent = ESoliEvent::FallingBehind;
			SoliSeconds = 0.0f;
			MarchColumn->SetShift(TEXT("Soli"), SoliShift);
			SayEvent(TEXT("SoliTired"));
		}
		break;
	case ESoliEvent::FallingBehind:
		GuideWidget->SetPrompt(LOCTEXT("SlowHint", "걸음을 늦춘다 · 뒤의 아이가 처지고 있다"), FMath::Min(SlowSeconds / SecondsToHelp, 1.0f));
		SlowSeconds = PlayerAhead < SlowedAhead ? SlowSeconds + DeltaTime : 0.0f;
		if (SlowSeconds >= SecondsToHelp && !IsSpeaking())
		{
			SoliEvent = ESoliEvent::Over;
			MarchColumn->SetShift(TEXT("Soli"), 0.0f);
			MarchListener->AddKnowledge(TEXT("March.SoliHelped"));
			SayEvent(TEXT("SoliHelped"));
		}
		else if (SoliSeconds >= SecondsUntilFall)
		{
			SoliEvent = ESoliEvent::Fallen;
			SoliSeconds = 0.0f;
			SayEvent(TEXT("SoliFell"));
		}
		break;
	case ESoliEvent::Fallen:
		MarchColumn->SetShift(TEXT("Soli"), 0.0f);
		if (SoliSeconds >= FallenSeconds)
		{
			SoliEvent = ESoliEvent::Over;
		}
		break;
	default:
		break;
	}
}

void AMarchNorthActor::UpdateHints()
{
	using namespace MarchNorthSettings;

	FVector SlotLocation;
	FVector Forward;
	MarchColumn->FindPlayerSlot(SlotLocation, Forward);
	for (int32 HintIndex = 0; HintIndex < HintsLeft.Num(); ++HintIndex)
	{
		FTransform Mark;
		if (!MarchPlace->FindMark(HintsLeft[HintIndex].MarkName, Mark))
		{
			continue;
		}
		const bool bPassing = FVector::DotProduct(Mark.GetLocation() - MarchPlayer->GetActorLocation(), Forward) < HintPassAhead;
		if (bPassing || IsLookingAt(Mark.GetLocation(), HintLookDistance, 0.94))
		{
			GuideWidget->ShowNote(HintsLeft[HintIndex].Title, HintsLeft[HintIndex].Body, 7.0f);
			HintsLeft.RemoveAt(HintIndex);
			return;
		}
	}
}

void AMarchNorthActor::UpdateSteps(float DeltaTime, float StepDistance)
{
	StepSoundTimeLeft -= DeltaTime;
	if (StepDistance > 0.0f && StepSoundTimeLeft <= 0.0f && !bStageOver)
	{
		StepSoundTimeLeft = MarchNorthSettings::StepSoundSeconds;
		if (UStorySoundSubsystem* Sounds = GetSounds())
		{
			Sounds->PlayEffect(TEXT("March_Steps"), 0.8f);
		}
	}
}

void AMarchNorthActor::UpdateBookNote()
{
	if (GetPlayerController()->WasInputKeyJustPressed(EKeys::R))
	{
		GuideWidget->ShowNote(LOCTEXT("BookTitle", "품속의 책"), LOCTEXT("BookBody", "지금 꺼내면 빼앗긴다. 들은 이름은 외워 두는 수밖에 없다."), 5.0f);
	}
}

void AMarchNorthActor::UpdateNight(float DeltaTime)
{
	using namespace MarchNorthSettings;

	if (bStageOver || !GuideWidget)
	{
		return;
	}

	// 묶인 채 앉아 있어 몸을 조금 돌릴 수만 있다.
	LowStance.Update(DeltaTime, true);
	MarchPlayer->GetCharacterMovement()->MaxWalkSpeed = 40.0f;
	const FVector FromSeat = MarchPlayer->GetActorLocation() - SeatLocation;
	if (FromSeat.SizeSquared2D() > FMath::Square(SeatReach))
	{
		FVector NewLocation = SeatLocation + FromSeat.GetSafeNormal2D() * SeatReach;
		NewLocation.Z = MarchPlayer->GetActorLocation().Z;
		MarchPlayer->SetActorLocation(NewLocation);
	}

	if (MarchListener->IsListening() || MarchListener->IsSuspended())
	{
		GuideWidget->SetPrompt(FText::GetEmpty(), 0.0f);
		HeldSeconds = 0.0f;
		return;
	}
	UpdateBookNote();
	if (CountHeard() != ShownHeardCount)
	{
		RefreshObjectives();
	}

	// 마지막 밤에는 막동의 기침이 그치지 않는다.
	CoughTimeLeft -= DeltaTime;
	if (Stage == EMarchStage::ThirdNight && CoughTimeLeft <= 0.0f)
	{
		CoughTimeLeft = FMath::FRandRange(9.0f, 16.0f);
		const AStoryPersonActor* Makdong = MarchColumn->FindPerson(TEXT("Makdong"));
		UStorySoundSubsystem* Sounds = GetSounds();
		if (Makdong && Sounds)
		{
			const FVector MouthLocation = Makdong->GetMouthLocation();
			Sounds->PlayEffect(FString::Printf(TEXT("Cough_%d"), FMath::RandRange(1, 3)), 0.55f, &MouthLocation);
		}
	}

	// 사람을 보고 있을 때의 E는 말을 거는 키다.
	bool bLookingAtWitness = false;
	for (const AWitnessActor* Witness : Witnesses)
	{
		bLookingAtWitness |= IsValid(Witness) && IsLookingAt(Witness->GetMouthLocation() - FVector(0.0, 0.0, 25.0), WitnessReach, 0.94);
	}
	if (IsWaitingForTalk() || bLookingAtWitness)
	{
		GuideWidget->SetPrompt(FText::GetEmpty(), 0.0f);
		HeldSeconds = 0.0f;
		return;
	}
	const APlayerController* Controller = GetPlayerController();
	const bool bKeyDown = Controller->IsInputKeyDown(EKeys::E) || Controller->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	HeldSeconds = bKeyDown ? HeldSeconds + DeltaTime : 0.0f;
	GuideWidget->SetPrompt(LOCTEXT("Sleep", "[E] 꾹 눌러 눈을 붙인다"), FMath::Min(HeldSeconds / HoldToSleepSeconds, 1.0f));
	if (HeldSeconds >= HoldToSleepSeconds)
	{
		FinishStage();
	}
}

void AMarchNorthActor::Say(const FMarchLine& Line)
{
	const AStoryPersonActor* Speaker = MarchColumn->FindPerson(Line.SpeakerId);
	if (!Speaker || !GuideWidget)
	{
		return;
	}

	UStorySoundSubsystem* Sounds = GetSounds();
	const bool bHasVoice = Sounds && Sounds->PlayVoiceLine(Line.VoiceName, Speaker->GetMouthLocation());
	const float ReadingSeconds = FMath::Max(2.6f, Line.Text.ToString().Len() * 0.13f);
	SpeechTimeLeft = bHasVoice ? FMath::Max(Sounds->GetVoiceSeconds() + 0.8f, ReadingSeconds) : ReadingSeconds;

	FText SpeakerName = NorthMarch::GetSpeakerName(Line.SpeakerId, MarchListener->GetKnowledge());
	if (bHasVoice)
	{
		// 음성 모델의 사용 조건에 따라 기계로 만든 목소리임을 밝힌다.
		SpeakerName = FText::Format(LOCTEXT("MachineVoice", "{0} · AI로 만든 목소리입니다"), SpeakerName);
	}
	GuideWidget->ShowSpeech(SpeakerName, Line.Text, SpeechTimeLeft);
	SpeechTimeLeft += 0.6f;
}

void AMarchNorthActor::SayEvent(FName EventName)
{
	Say(NorthMarch::GetEventLine(EventName));
}

int32 AMarchNorthActor::CountHeard() const
{
	int32 HeardCount = 0;
	for (const AWitnessActor* Witness : Witnesses)
	{
		HeardCount += IsValid(Witness) && MarchListener->GetHeardWitnessIds().Contains(Witness->GetTestimony().WitnessId) ? 1 : 0;
	}
	return HeardCount;
}

void AMarchNorthActor::RefreshObjectives()
{
	if (!GuideWidget)
	{
		return;
	}

	ShownHeardCount = CountHeard();
	const bool bAllHeard = ShownHeardCount >= Witnesses.Num();
	TArray<FRescueObjective> Objectives;
	if (NorthMarch::IsNight(Stage))
	{
		Objectives.Add({ FText::Format(LOCTEXT("GoalListen", "곁에 앉은 사람들의 이야기를 듣는다 ({0}/{1})"), ShownHeardCount, Witnesses.Num()), bAllHeard });
		if (bAllHeard)
		{
			Objectives.Add({ LOCTEXT("GoalSleep", "눈을 붙인다"), false });
		}
	}
	else
	{
		if (!Witnesses.IsEmpty())
		{
			Objectives.Add({ LOCTEXT("GoalGopdan", "곱단의 말을 듣는다"), bAllHeard });
		}
		if (bAllHeard)
		{
			Objectives.Add({ LOCTEXT("GoalWalk", "앞사람을 따라 걷는다"), false });
		}
	}
	GuideWidget->SetObjectives(Objectives);
}

void AMarchNorthActor::FinishStage()
{
	bStageOver = true;
	GuideWidget->RemoveFromParent();
	GuideWidget = nullptr;
	OnStageOver.ExecuteIfBound();
}

bool AMarchNorthActor::IsLookingAt(const FVector& Target, double MaxDistance, double SmallestDot) const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	GetPlayerController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ToTarget = Target - ViewLocation;
	return ToTarget.Size() < MaxDistance && FVector::DotProduct(ToTarget.GetSafeNormal(), ViewRotation.Vector()) > SmallestDot;
}

APlayerController* AMarchNorthActor::GetPlayerController() const
{
	return IsValid(MarchPlayer) ? Cast<APlayerController>(MarchPlayer->GetController()) : nullptr;
}

UStorySoundSubsystem* AMarchNorthActor::GetSounds() const
{
	return GetWorld()->GetSubsystem<UStorySoundSubsystem>();
}

#undef LOCTEXT_NAMESPACE
