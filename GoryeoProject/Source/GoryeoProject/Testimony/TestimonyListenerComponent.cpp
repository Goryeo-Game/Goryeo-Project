#include "Testimony/TestimonyListenerComponent.h"
#include "Blueprint/UserWidget.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/TestimonyWidget.h"
#include "Testimony/WitnessActor.h"

#define LOCTEXT_NAMESPACE "TestimonyListener"

UTestimonyListenerComponent::UTestimonyListenerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void UTestimonyListenerComponent::SetupListenerInput(UEnhancedInputComponent* InputComponent)
{
	if (!InputComponent)
	{
		return;
	}

	// 편집기에서 따로 만들 파일이 없도록 입력 설정을 코드로 만든다.
	if (!InteractAction)
	{
		InteractAction = NewObject<UInputAction>(this, TEXT("IA_ListenTestimony"));
		InteractAction->ValueType = EInputActionValueType::Boolean;

		InteractContext = NewObject<UInputMappingContext>(this, TEXT("IMC_ListenTestimony"));
		InteractContext->MapKey(InteractAction, EKeys::E);
		InteractContext->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left);
	}

	if (const APlayerController* Controller = GetLocalController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(InteractContext, 1);
		}
	}

	InputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &UTestimonyListenerComponent::OnInteract);
}

void UTestimonyListenerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!EnsureWidget())
	{
		return;
	}

	RefreshHeardCount();
	RefreshUnheardMarks();

	if (!IsListening())
	{
		// 듣는 도중에 증언자가 사라졌다면 막아 둔 이동을 풀어 준다.
		if (MoveLockedController.IsValid())
		{
			StopListening(false);
		}

		FocusedWitness = bSuspended ? nullptr : FindWitnessInView();
		RefreshPrompt();
	}
}

void UTestimonyListenerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopListening(false);

	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void UTestimonyListenerComponent::OnInteract()
{
	if (bSuspended || !EnsureWidget())
	{
		return;
	}

	if (!IsListening())
	{
		StartListening(FindWitnessInView());
		return;
	}

	++LineIndex;
	if (CurrentWitness->GetTestimony().Lines.IsValidIndex(LineIndex))
	{
		ShowCurrentLine();
	}
	else
	{
		StopListening(true);
		OnWitnessHeard.ExecuteIfBound();
	}
}

void UTestimonyListenerComponent::SetSuspended(bool bNewSuspended)
{
	bSuspended = bNewSuspended;
	if (bSuspended && Widget)
	{
		FocusedWitness = nullptr;
		Widget->HidePrompt();
	}
}

void UTestimonyListenerComponent::StartListening(AWitnessActor* Witness)
{
	if (!Witness || Witness->GetTestimony().Lines.IsEmpty())
	{
		return;
	}

	CurrentWitness = Witness;
	FocusedWitness = nullptr;
	LineIndex = 0;

	if (APlayerController* Controller = GetLocalController())
	{
		Controller->SetIgnoreMoveInput(true);
		MoveLockedController = Controller;
	}

	Widget->HidePrompt();
	ShowCurrentLine();
}

void UTestimonyListenerComponent::ShowCurrentLine()
{
	const FWitnessTestimony& Testimony = CurrentWitness->GetTestimony();

	UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>();
	const bool bHasVoice = Sounds && Sounds->PlayVoiceLine(Testimony.WitnessId, LineIndex, CurrentWitness->GetMouthLocation());

	FText SourceNote = Testimony.bHistoricalFigure
		? LOCTEXT("HistoricalFigure", "실존 인물 · 대사는 지어낸 것입니다")
		: LOCTEXT("FictionalFigure", "지어낸 인물입니다");
	if (bHasVoice)
	{
		// 음성 모델의 사용 조건에 따라 기계로 만든 목소리임을 밝힌다.
		SourceNote = FText::Format(LOCTEXT("MachineVoice", "{0} · AI로 만든 목소리입니다"), SourceNote);
	}

	const bool bLastLine = LineIndex == Testimony.Lines.Num() - 1;
	const FText HintText = bLastLine
		? LOCTEXT("HintFinish", "[E] 이야기 마치기")
		: LOCTEXT("HintNext", "[E] 계속 듣기");

	Widget->ShowLine(Testimony.DisplayName, SourceNote, Testimony.Lines[LineIndex], HintText);
}

void UTestimonyListenerComponent::StopListening(bool bHeardToEnd)
{
	if (bHeardToEnd && CurrentWitness)
	{
		HeardWitnessIds.Add(CurrentWitness->GetTestimony().WitnessId);
	}

	CurrentWitness = nullptr;
	LineIndex = 0;

	const UWorld* World = GetWorld();
	if (UStorySoundSubsystem* Sounds = World ? World->GetSubsystem<UStorySoundSubsystem>() : nullptr)
	{
		Sounds->StopVoice();
	}

	if (APlayerController* Controller = MoveLockedController.Get())
	{
		Controller->SetIgnoreMoveInput(false);
	}
	MoveLockedController.Reset();

	if (Widget)
	{
		Widget->HideLine();
	}
}

AWitnessActor* UTestimonyListenerComponent::FindWitnessInView() const
{
	const APlayerController* Controller = GetLocalController();
	const UWorld* World = GetWorld();
	if (!Controller || !World)
	{
		return nullptr;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector TraceEnd = ViewLocation + ViewRotation.Vector() * ListenDistance;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(TestimonyListener), false, GetOwner());
	FHitResult Hit;
	if (!World->SweepSingleByChannel(Hit, ViewLocation, TraceEnd, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(12.0f), QueryParams))
	{
		return nullptr;
	}

	return Cast<AWitnessActor>(Hit.GetActor());
}

void UTestimonyListenerComponent::RefreshPrompt()
{
	if (!FocusedWitness)
	{
		Widget->HidePrompt();
		return;
	}

	const FWitnessTestimony& Testimony = FocusedWitness->GetTestimony();
	const FText PromptFormat = HeardWitnessIds.Contains(Testimony.WitnessId)
		? LOCTEXT("PromptAgain", "[E] {0} · 다시 듣기")
		: LOCTEXT("PromptListen", "[E] {0} · 이야기 듣기");
	Widget->ShowPrompt(FText::Format(PromptFormat, Testimony.DisplayName));
}

void UTestimonyListenerComponent::RefreshHeardCount()
{
	int32 TotalCount = 0;
	for (TActorIterator<AWitnessActor> It(GetWorld()); It; ++It)
	{
		++TotalCount;
	}
	Widget->SetHeardCount(HeardWitnessIds.Num(), TotalCount);
}

void UTestimonyListenerComponent::RefreshUnheardMarks()
{
	TArray<FUnheardMark> Marks;

	// 이야기를 듣거나 기록책을 보는 동안에는 모두 감춘다.
	const APlayerController* Controller = GetLocalController();
	if (Controller && !bSuspended && !IsListening())
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);

		for (TActorIterator<AWitnessActor> It(GetWorld()); It; ++It)
		{
			const FWitnessTestimony& Testimony = It->GetTestimony();
			if (Testimony.Lines.IsEmpty() || HeardWitnessIds.Contains(Testimony.WitnessId))
			{
				continue;
			}

			// 담이나 건물에 가려진 사람의 물음표는 비쳐 보이지 않는다.
			const FVector MarkLocation = It->GetMarkLocation();
			FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(UnheardMark), false, GetOwner());
			QueryParams.AddIgnoredActor(*It);
			if (!GetWorld()->LineTraceTestByChannel(ViewLocation, MarkLocation, ECC_Visibility, QueryParams))
			{
				Marks.Add({ Testimony.WitnessId, MarkLocation });
			}
		}
	}

	Widget->SetUnheardMarks(Marks);
}

bool UTestimonyListenerComponent::EnsureWidget()
{
	if (Widget)
	{
		return true;
	}

	APlayerController* Controller = GetLocalController();
	if (!Controller)
	{
		return false;
	}

	Widget = CreateWidget<UTestimonyWidget>(Controller, UTestimonyWidget::StaticClass());
	if (!Widget)
	{
		return false;
	}

	Widget->AddToViewport();
	return true;
}

APlayerController* UTestimonyListenerComponent::GetLocalController() const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	APlayerController* Controller = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}

#undef LOCTEXT_NAMESPACE
