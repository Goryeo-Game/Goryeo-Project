#include "Story/StorySceneActor.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Rescue/RescueWidget.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/RecordBookComponent.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "World/StoryPlaceActor.h"

#define LOCTEXT_NAMESPACE "StoryScene"

namespace StorySceneSettings
{
	/** 목소리가 없을 때 한 글자를 읽는 시간 */
	constexpr float SecondsPerLetter = 0.13f;
	constexpr float ShortestSpeech = 1.8f;
	constexpr float PauseSeconds = 0.45f;
	/** 몸을 낮추었을 때 걸음이 느려지는 정도. LowStance와 같다. */
	constexpr float LowSpeedScale = 0.55f;
}

AStorySceneActor::AStorySceneActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AStorySceneActor::Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter)
{
	ScenePlace = NewPlace;
	ScenePlayer = NewCharacter;
	APlayerController* Controller = GetPlayerController();
	if (!ScenePlace || !Controller)
	{
		return;
	}
	SceneListener = ScenePlayer->FindComponentByClass<UTestimonyListenerComponent>();
	RecordBook = ScenePlayer->FindComponentByClass<URecordBookComponent>();
	if (!SceneListener)
	{
		return;
	}

	if (RecordBook)
	{
		RecordBook->SetLocked(true);
	}
	WalkSpeed = ScenePlayer->GetCharacterMovement()->MaxWalkSpeed;
	LowStance.Begin(ScenePlayer);
	JumpCountBefore = ScenePlayer->JumpMaxCount;
	ScenePlayer->JumpMaxCount = 0;

	GuideWidget = CreateWidget<URescueWidget>(Controller, URescueWidget::StaticClass());
	if (GuideWidget)
	{
		GuideWidget->SetTitle(GetSceneTitle());
		GuideWidget->AddToViewport();
	}
	bStarted = true;
	SetUpScene();
}

void AStorySceneActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (bStarted)
	{
		LowStance.End();
		if (IsValid(ScenePlayer))
		{
			ScenePlayer->JumpMaxCount = JumpCountBefore;
		}
		if (IsValid(RecordBook))
		{
			RecordBook->SetLocked(false);
		}
	}
	bStarted = false;
	if (GuideWidget)
	{
		GuideWidget->RemoveFromParent();
		GuideWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AStorySceneActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const APlayerController* Controller = GetPlayerController();
	if (!bStarted || !Controller || !IsValid(ScenePlace) || !SceneListener)
	{
		return;
	}
	// 화면이 어두운 동안에는 아무 일도 일어나지 않는다. 다 끝난 뒤에는 어두워질 때까지 움직임을 이어 간다.
	if (SceneListener->IsSuspended() && !bSceneOver)
	{
		return;
	}

	// 장소를 세우느라 멈췄던 시간이 한꺼번에 흐르지 않게 한다.
	const float StepDelta = FMath::Min(DeltaTime, 0.1f);
	if (!bSceneOver)
	{
		ForcedLowSeconds = FMath::Max(ForcedLowSeconds - StepDelta, 0.0f);
		LowStance.Update(StepDelta, ForcedLowSeconds > 0.0f);
		ScenePlayer->GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * FMath::Lerp(1.0f, StorySceneSettings::LowSpeedScale, LowStance.GetAmount());
		UpdateSpeech(StepDelta);
		if (GuideWidget && Controller->WasInputKeyJustPressed(EKeys::R))
		{
			GuideWidget->ShowNote(LOCTEXT("BookTitle", "품속의 책"), LOCTEXT("BookBody", "아직 꺼낼 때가 아니다. 들은 이름은 외워 두는 수밖에 없다."), 5.0f);
		}
	}
	UpdateScene(StepDelta);
}

void AStorySceneActor::UpdateSpeech(float DeltaTime)
{
	if (SpeechTimeLeft > 0.0f)
	{
		SpeechTimeLeft -= DeltaTime;
		if (SpeechTimeLeft > 0.0f)
		{
			return;
		}
		SpeechTimeLeft = 0.0f;
		PauseTimeLeft = StorySceneSettings::PauseSeconds;
		if (UStorySoundSubsystem* Sounds = GetSounds())
		{
			Sounds->StopVoice();
		}
	}
	PauseTimeLeft -= DeltaTime;
	if (PauseTimeLeft <= 0.0f && !WaitingLines.IsEmpty())
	{
		const FSceneLine NextLine = WaitingLines[0];
		WaitingLines.RemoveAt(0);
		Say(NextLine);
	}
}

void AStorySceneActor::SayNow(const FSceneLine& Line)
{
	Say(Line);
}

void AStorySceneActor::Say(const FSceneLine& Line)
{
	if (!GuideWidget)
	{
		return;
	}

	UStorySoundSubsystem* Sounds = GetSounds();
	const bool bHasVoice = Sounds && Sounds->PlayVoiceLine(Line.VoiceName, FindMouth(Line.SpeakerId));
	const float ReadingSeconds = FMath::Max(StorySceneSettings::ShortestSpeech, Line.Text.ToString().Len() * StorySceneSettings::SecondsPerLetter);
	SpeechTimeLeft = bHasVoice ? FMath::Max(Sounds->GetVoiceSeconds() + 0.4f, ReadingSeconds) : ReadingSeconds;

	FText SpeakerName = GetSpeakerName(Line.SpeakerId);
	if (bHasVoice)
	{
		// 음성 모델의 사용 조건에 따라 기계로 만든 목소리임을 밝힌다.
		SpeakerName = FText::Format(LOCTEXT("MachineVoice", "{0} · AI로 만든 목소리입니다"), SpeakerName);
	}
	GuideWidget->ShowSpeech(SpeakerName, Line.Text, SpeechTimeLeft);
}

bool AStorySceneActor::HoldKey(const FText& PromptText, float Seconds, float DeltaTime)
{
	const APlayerController* Controller = GetPlayerController();
	const bool bKeyDown = Controller->IsInputKeyDown(EKeys::E) || Controller->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	bWaitingForRelease &= bKeyDown;
	HeldSeconds = bKeyDown && !bWaitingForRelease ? HeldSeconds + DeltaTime : 0.0f;
	const bool bFilled = HeldSeconds >= Seconds;
	if (GuideWidget)
	{
		GuideWidget->SetPrompt(PromptText, bFilled ? 0.0f : FMath::Min(HeldSeconds / FMath::Max(Seconds, 0.01f), 1.0f));
	}
	if (bFilled)
	{
		HeldSeconds = 0.0f;
		bWaitingForRelease = true;
	}
	return bFilled;
}

void AStorySceneActor::ShowPrompt(const FText& PromptText)
{
	HeldSeconds = 0.0f;
	if (GuideWidget)
	{
		GuideWidget->SetPrompt(PromptText, 0.0f);
	}
}

void AStorySceneActor::SetObjectives(const TArray<FRescueObjective>& Objectives)
{
	if (GuideWidget)
	{
		GuideWidget->SetObjectives(Objectives);
	}
}

bool AStorySceneActor::Knows(const TCHAR* Knowledge) const
{
	return SceneListener && SceneListener->GetKnowledge().Contains(FName(Knowledge));
}

void AStorySceneActor::Learn(const TCHAR* Knowledge)
{
	if (SceneListener)
	{
		SceneListener->AddKnowledge(FName(Knowledge));
	}
}

void AStorySceneActor::DarkenView(float Amount, float Seconds) const
{
	const APlayerController* Controller = GetPlayerController();
	if (Controller && Controller->PlayerCameraManager)
	{
		Controller->PlayerCameraManager->StartCameraFade(Amount, 0.0f, Seconds, FLinearColor::Black);
	}
}

FVector AStorySceneActor::FindMarkLocation(const FString& MarkName) const
{
	FTransform Mark;
	return ScenePlace && ScenePlace->FindMark(MarkName, Mark) ? Mark.GetLocation() : FVector::ZeroVector;
}

FVector AStorySceneActor::FindMouth(const FString& SpeakerId) const
{
	return GetPlayerFeet() + FVector(0.0, 0.0, 150.0);
}

FVector AStorySceneActor::GetPlayerFeet() const
{
	return ScenePlayer->GetActorLocation() - FVector(0.0, 0.0, ScenePlayer->GetSimpleCollisionHalfHeight());
}

bool AStorySceneActor::IsLookingAt(const FVector& Target, double MaxDistance, double SmallestDot) const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	GetPlayerController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ToTarget = Target - ViewLocation;
	return ToTarget.Size() < MaxDistance && FVector::DotProduct(ToTarget.GetSafeNormal(), ViewRotation.Vector()) > SmallestDot;
}

void AStorySceneActor::PlacePlayer(const FVector& Feet, const FRotator& Facing) const
{
	const FVector StandingLocation = Feet + FVector(0.0, 0.0, ScenePlayer->GetSimpleCollisionHalfHeight() + 3.0);
	ScenePlayer->SetActorLocationAndRotation(StandingLocation, Facing, false, nullptr, ETeleportType::TeleportPhysics);
	GetPlayerController()->SetControlRotation(Facing);
}

void AStorySceneActor::FinishScene()
{
	if (bSceneOver)
	{
		return;
	}
	bSceneOver = true;
	if (GuideWidget)
	{
		GuideWidget->RemoveFromParent();
		GuideWidget = nullptr;
	}
	OnSceneOver.ExecuteIfBound();
}

APlayerController* AStorySceneActor::GetPlayerController() const
{
	return IsValid(ScenePlayer) ? Cast<APlayerController>(ScenePlayer->GetController()) : nullptr;
}

UStorySoundSubsystem* AStorySceneActor::GetSounds() const
{
	return GetWorld()->GetSubsystem<UStorySoundSubsystem>();
}

void AStorySceneActor::PlaySoundAt(const TCHAR* EffectName, const FVector& Location, float Volume) const
{
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		Sounds->PlayEffect(EffectName, Volume, &Location);
	}
}

#undef LOCTEXT_NAMESPACE
