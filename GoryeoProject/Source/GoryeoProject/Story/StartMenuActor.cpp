#include "Story/StartMenuActor.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/StorySoundSubsystem.h"
#include "Story/StartMenuWidget.h"
#include "Testimony/TestimonyListenerComponent.h"

namespace StartMenuSettings
{
	/** 시작 영상보다 위에 놓아, 영상이 뒤에서 시작된 뒤 걷힌다. */
	constexpr int32 ScreenLayer = 70;
	constexpr float CoverSeconds = 0.7f;
	/** 다 어두워진 화면이 한 번 그려진 뒤에 장소를 세운다. */
	constexpr float DarkSeconds = 0.15f;
	constexpr float RestSeconds = 0.6f;
	constexpr float OpenSeconds = 2.2f;
}

AStartMenuActor::AStartMenuActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AStartMenuActor::Begin(AGoryeoProjectCharacter* NewCharacter)
{
	MenuPlayer = NewCharacter;
	APlayerController* Controller = GetPlayerController();
	if (!Controller)
	{
		return;
	}
	MenuListener = MenuPlayer->FindComponentByClass<UTestimonyListenerComponent>();
	MenuWidget = CreateWidget<UStartMenuWidget>(Controller, UStartMenuWidget::StaticClass());
	if (MenuWidget)
	{
		MenuWidget->OnActionPicked.BindUObject(this, &AStartMenuActor::PickAction);
		MenuWidget->OnScenePicked.BindUObject(this, &AStartMenuActor::PickScene);
		MenuWidget->AddToViewport(StartMenuSettings::ScreenLayer);
	}
	LockPlayer(true);
	ShowCursor(true);

	if (UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>())
	{
		FPlaceSounds MenuSounds;
		MenuSounds.MusicFile = TEXT("Places/PassingDays_Music.wav");
		MenuSounds.MusicFadeSeconds = 2.5f;
		MenuSounds.WindFile = TEXT("Places/Night_Wind.wav");
		Sounds->StartPlace(MenuSounds);
	}
}

void AStartMenuActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ShowCursor(false);
	LockPlayer(false);
	if (MenuWidget)
	{
		MenuWidget->RemoveFromParent();
		MenuWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AStartMenuActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!MenuWidget || !GetPlayerController())
	{
		return;
	}
	using namespace StartMenuSettings;

	// 장소를 세우느라 멈췄던 시간은 세지 않는다.
	StageSeconds += FMath::Min(DeltaTime, 0.05f);
	switch (Stage)
	{
	case EStage::Choosing:
		UpdateKeys();
		break;
	case EStage::Covering:
		MenuWidget->SetCoverAmount(FMath::Clamp(StageSeconds / CoverSeconds, 0.0f, 1.0f));
		if (StageSeconds > CoverSeconds + DarkSeconds)
		{
			LeaveCovering();
		}
		break;
	case EStage::Opening:
		MenuWidget->SetScreenAmount(1.0f - FMath::SmoothStep(RestSeconds, RestSeconds + OpenSeconds, StageSeconds));
		if (StageSeconds > RestSeconds)
		{
			LockPlayer(false);
		}
		if (StageSeconds > RestSeconds + OpenSeconds)
		{
			Destroy();
		}
		break;
	}
}

void AStartMenuActor::UpdateKeys()
{
	const APlayerController* Controller = GetPlayerController();
	auto WasAnyPressed = [Controller](std::initializer_list<FKey> Keys)
	{
		for (const FKey& Key : Keys)
		{
			if (Controller->WasInputKeyJustPressed(Key))
			{
				return true;
			}
		}
		return false;
	};

	if (WasAnyPressed({ EKeys::Up, EKeys::W, EKeys::Gamepad_DPad_Up }))
	{
		MenuWidget->MoveHighlight(-1);
	}
	if (WasAnyPressed({ EKeys::Down, EKeys::S, EKeys::Gamepad_DPad_Down }))
	{
		MenuWidget->MoveHighlight(1);
	}
	if (WasAnyPressed({ EKeys::Left, EKeys::A, EKeys::Right, EKeys::D, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right }))
	{
		MenuWidget->ToggleEarlierStory();
	}
	if (WasAnyPressed({ EKeys::BackSpace, EKeys::Gamepad_FaceButton_Right }))
	{
		MenuWidget->GoBack();
	}
	else if (WasAnyPressed({ EKeys::Enter, EKeys::SpaceBar, EKeys::E, EKeys::Gamepad_FaceButton_Bottom }))
	{
		MenuWidget->PickHighlighted();
	}
}

void AStartMenuActor::PickAction(EStartMenuAction Action)
{
	if (Stage != EStage::Choosing)
	{
		return;
	}
	if (Action == EStartMenuAction::Quit)
	{
		UKismetSystemLibrary::QuitGame(this, GetPlayerController(), EQuitPreference::Quit, false);
		return;
	}
	if (Action == EStartMenuAction::NewGame)
	{
		bNewGamePicked = true;
		MenuWidget->CloseChoices(FText::GetEmpty());
		EnterStage(EStage::Covering);
	}
}

void AStartMenuActor::PickScene(EStoryScene Scene, bool bAskedMuch)
{
	if (Stage == EStage::Choosing)
	{
		PickedScene = Scene;
		bPickedAskedMuch = bAskedMuch;
		EnterStage(EStage::Covering);
	}
}

void AStartMenuActor::EnterStage(EStage NewStage)
{
	Stage = NewStage;
	StageSeconds = 0.0f;
	if (Stage == EStage::Covering)
	{
		ShowCursor(false);
	}
}

void AStartMenuActor::LeaveCovering()
{
	EnterStage(EStage::Opening);
	if (bNewGamePicked)
	{
		// 시작 영상이 플레이어를 다시 잠그므로, 여기서 잠근 것을 먼저 풀어야 서로 어긋나지 않는다.
		LockPlayer(false);
		OnNewGame.ExecuteIfBound();
		Destroy();
		return;
	}
	OnSceneChosen.ExecuteIfBound(PickedScene, bPickedAskedMuch);
}

void AStartMenuActor::LockPlayer(bool bLock)
{
	if (bPlayerLocked == bLock || !IsValid(MenuPlayer))
	{
		return;
	}

	bPlayerLocked = bLock;
	if (MenuListener)
	{
		MenuListener->SetSuspended(bLock);
	}
	if (APlayerController* Controller = GetPlayerController())
	{
		Controller->SetIgnoreMoveInput(bLock);
		Controller->SetIgnoreLookInput(bLock);
		MenuPlayer->GetCharacterMovement()->StopMovementImmediately();
	}
}

void AStartMenuActor::ShowCursor(bool bShow)
{
	APlayerController* Controller = GetPlayerController();
	if (bCursorShown == bShow || !Controller)
	{
		return;
	}

	bCursorShown = bShow;
	if (bShow)
	{
		Controller->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
	}
	else
	{
		Controller->SetInputMode(FInputModeGameOnly());
	}
	Controller->SetShowMouseCursor(bShow);
}

APlayerController* AStartMenuActor::GetPlayerController() const
{
	return IsValid(MenuPlayer) ? Cast<APlayerController>(MenuPlayer->GetController()) : nullptr;
}
