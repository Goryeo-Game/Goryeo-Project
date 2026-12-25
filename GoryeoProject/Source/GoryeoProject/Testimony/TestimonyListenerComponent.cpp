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

		AdvanceAction = NewObject<UInputAction>(this, TEXT("IA_AdvanceTestimony"));
		InteractContext->MapKey(AdvanceAction, EKeys::LeftMouseButton);
		InteractContext->MapKey(AdvanceAction, EKeys::Enter);
		// 이 키들은 원래 하던 일(걷기 등)도 그대로 해야 한다.
		AdvanceAction->bConsumeInput = false;

		HighlightUpAction = NewObject<UInputAction>(this, TEXT("IA_HighlightUp"));
		HighlightUpAction->bConsumeInput = false;
		InteractContext->MapKey(HighlightUpAction, EKeys::Up);
		InteractContext->MapKey(HighlightUpAction, EKeys::W);
		HighlightDownAction = NewObject<UInputAction>(this, TEXT("IA_HighlightDown"));
		HighlightDownAction->bConsumeInput = false;
		InteractContext->MapKey(HighlightDownAction, EKeys::Down);
		InteractContext->MapKey(HighlightDownAction, EKeys::S);

		const FKey NumberKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six };
		for (const FKey& NumberKey : NumberKeys)
		{
			UInputAction* NumberAction = NewObject<UInputAction>(this);
			NumberAction->bConsumeInput = false;
			InteractContext->MapKey(NumberAction, NumberKey);
			NumberActions.Add(NumberAction);
		}
	}

	if (const APlayerController* Controller = GetLocalController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(InteractContext, 1);
		}
	}

	InputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &UTestimonyListenerComponent::OnInteract);
	InputComponent->BindAction(AdvanceAction, ETriggerEvent::Started, this, &UTestimonyListenerComponent::OnAdvance);
	InputComponent->BindAction(HighlightUpAction, ETriggerEvent::Started, this, &UTestimonyListenerComponent::OnHighlightMoved, -1);
	InputComponent->BindAction(HighlightDownAction, ETriggerEvent::Started, this, &UTestimonyListenerComponent::OnHighlightMoved, 1);
	for (int32 NumberIndex = 0; NumberIndex < NumberActions.Num(); ++NumberIndex)
	{
		InputComponent->BindAction(NumberActions[NumberIndex], ETriggerEvent::Started, this, &UTestimonyListenerComponent::OnNumberPressed, NumberIndex);
	}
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
	if (bAnswerWaiting)
	{
		return;
	}

	if (bChoosing)
	{
		// 강조된 줄이 없으면 아무것도 고르지 않는다. E를 연달아 누르다 잘못 고르지 않게 한다.
		if (Widget->GetHighlightedChoice() != INDEX_NONE)
		{
			OnChoicePicked(Widget->GetHighlightedChoice());
		}
		return;
	}
	SkipToNextLine();
}

void UTestimonyListenerComponent::OnAdvance()
{
	if (IsListening() && !bSuspended && EnsureWidget())
	{
		OnInteract();
	}
}

void UTestimonyListenerComponent::OnNumberPressed(int32 ChoiceIndex)
{
	// 마지막 번호는 '이야기를 마친다'이다.
	if (bChoosing && ChoiceIndex <= OfferedAsks.Num())
	{
		OnChoicePicked(ChoiceIndex);
	}
}

void UTestimonyListenerComponent::OnHighlightMoved(int32 Step)
{
	if (bChoosing && Widget)
	{
		Widget->MoveHighlight(Step);
	}
}

void UTestimonyListenerComponent::SkipToNextLine()
{
	constexpr double ShortestLineSeconds = 0.25;
	if (GetWorld()->GetRealTimeSeconds() - LineShownSeconds < ShortestLineSeconds)
	{
		return;
	}

	++LineIndex;
	if (CurrentLines.IsValidIndex(LineIndex))
	{
		ShowCurrentLine();
	}
	else
	{
		OnLinesFinished();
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

	if (APlayerController* Controller = GetLocalController())
	{
		Controller->SetIgnoreMoveInput(true);
		MoveLockedController = Controller;
	}
	Widget->HidePrompt();

	// 이미 들은 사람에게는 남은 말만 묻는다.
	const FWitnessTestimony& Testimony = Witness->GetTestimony();
	if (HeardWitnessIds.Contains(Testimony.WitnessId) && !Testimony.Asks.IsEmpty())
	{
		OfferChoices();
	}
	else
	{
		PlayLines(Testimony.Lines, TEXT("Open"), false);
	}
}

void UTestimonyListenerComponent::PlayLines(const TArray<FText>& NewLines, const FString& VoiceGroup, bool bNewFarewell)
{
	CurrentLines = NewLines;
	CurrentVoiceGroup = VoiceGroup;
	bSayingFarewell = bNewFarewell;
	LineIndex = 0;

	if (CurrentLines.IsEmpty())
	{
		OnLinesFinished();
	}
	else
	{
		ShowCurrentLine();
	}
}

void UTestimonyListenerComponent::OnLinesFinished()
{
	if (bSayingFarewell)
	{
		StopListening(true);
		OnWitnessHeard.ExecuteIfBound();
	}
	else
	{
		OfferChoices();
	}
}

void UTestimonyListenerComponent::OfferChoices()
{
	const FWitnessTestimony& Testimony = CurrentWitness->GetTestimony();
	OfferedAsks = FindAvailableAsks(Testimony);
	if (OfferedAsks.IsEmpty())
	{
		SayFarewell();
		return;
	}

	TArray<FTestimonyChoice> Choices;
	for (const int32 AskIndex : OfferedAsks)
	{
		const FWitnessAsk& Ask = Testimony.Asks[AskIndex];
		FTestimonyChoice& Choice = Choices.AddDefaulted_GetRef();
		Choice.Text = Ask.Prompt;
		if (Ask.bFree && Testimony.AskLimit > 0)
		{
			Choice.Note = LOCTEXT("ChoiceFree", "횟수에 들지 않음");
		}
	}
	FTestimonyChoice& LeaveChoice = Choices.AddDefaulted_GetRef();
	LeaveChoice.Text = LOCTEXT("ChoiceLeave", "이야기를 마친다");
	LeaveChoice.bLeave = true;

	const int32 AsksLeft = CountAsksLeft(Testimony);
	const FText LeftNote = AsksLeft > 0 ? FText::Format(LOCTEXT("AsksLeft", "{0}가지 더 물을 수 있습니다"), AsksLeft) : FText::GetEmpty();
	const FText LastLine = CurrentLines.IsEmpty() ? FText::GetEmpty() : CurrentLines.Last();

	if (UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>())
	{
		Sounds->StopVoice();
	}
	Widget->ShowChoices(Testimony.DisplayName, LeftNote, LastLine, Choices);
	SetChoosing(true);
}

void UTestimonyListenerComponent::OnChoicePicked(int32 ChoiceIndex)
{
	if (!bChoosing || !CurrentWitness)
	{
		return;
	}

	Widget->HideChoices();
	SetChoosing(false);

	const FWitnessTestimony& Testimony = CurrentWitness->GetTestimony();
	if (!OfferedAsks.IsValidIndex(ChoiceIndex) || !Testimony.Asks.IsValidIndex(OfferedAsks[ChoiceIndex]))
	{
		SayFarewell();
		return;
	}

	const FWitnessAsk& Ask = Testimony.Asks[OfferedAsks[ChoiceIndex]];
	Knowledge.Add(Ask.AskId);

	// 목소리 묶음의 이름은 '인물.묶음'에서 점 뒤쪽이다.
	FString WitnessPart;
	FString VoiceGroup;
	if (!Ask.AskId.ToString().Split(TEXT("."), &WitnessPart, &VoiceGroup))
	{
		VoiceGroup = Ask.AskId.ToString();
	}

	CurrentLines = Ask.Answer;
	CurrentVoiceGroup = VoiceGroup;
	if (OnAskPicked.IsBound() && OnAskPicked.Execute(Ask.AskId))
	{
		bAnswerWaiting = true;
		Widget->HideLine();
		return;
	}
	PlayLines(Ask.Answer, VoiceGroup, false);
}

void UTestimonyListenerComponent::ContinueAnswer()
{
	if (!bAnswerWaiting)
	{
		return;
	}

	bAnswerWaiting = false;
	if (CurrentWitness)
	{
		const TArray<FText> AnswerLines = CurrentLines;
		const FString AnswerGroup = CurrentVoiceGroup;
		PlayLines(AnswerLines, AnswerGroup, false);
	}
}

void UTestimonyListenerComponent::SayFarewell()
{
	PlayLines(CurrentWitness->GetTestimony().Farewell, TEXT("Bye"), true);
}

void UTestimonyListenerComponent::SetChoosing(bool bNewChoosing)
{
	bChoosing = bNewChoosing;

	if (bChoosing)
	{
		if (APlayerController* Controller = GetLocalController(); Controller && !CursorController.IsValid())
		{
			Controller->SetIgnoreLookInput(true);
			Controller->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
			Controller->SetShowMouseCursor(true);
			CursorController = Controller;
		}
	}
	else if (APlayerController* Controller = CursorController.Get())
	{
		Controller->SetIgnoreLookInput(false);
		Controller->SetShowMouseCursor(false);
		Controller->SetInputMode(FInputModeGameOnly());
		CursorController.Reset();
	}
}

int32 UTestimonyListenerComponent::CountAsksLeft(const FWitnessTestimony& Testimony) const
{
	int32 AskedCount = 0;
	for (const FWitnessAsk& Ask : Testimony.Asks)
	{
		AskedCount += !Ask.bFree && Knowledge.Contains(Ask.AskId) ? 1 : 0;
	}
	return FMath::Max(Testimony.AskLimit - AskedCount, 0);
}

TArray<int32> UTestimonyListenerComponent::FindAvailableAsks(const FWitnessTestimony& Testimony) const
{
	const int32 AsksLeft = CountAsksLeft(Testimony);
	TArray<int32> AvailableAsks;
	for (int32 AskIndex = 0; AskIndex < Testimony.Asks.Num(); ++AskIndex)
	{
		const FWitnessAsk& Ask = Testimony.Asks[AskIndex];
		const bool bUnlocked = Ask.RequiredKnowledge.IsNone() || Knowledge.Contains(Ask.RequiredKnowledge);
		if (bUnlocked && !Knowledge.Contains(Ask.AskId) && (Ask.bFree || AsksLeft > 0))
		{
			AvailableAsks.Add(AskIndex);
		}
	}
	return AvailableAsks;
}

void UTestimonyListenerComponent::ShowCurrentLine()
{
	const FWitnessTestimony& Testimony = CurrentWitness->GetTestimony();

	UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>();
	const bool bHasVoice = Sounds && Sounds->PlayVoiceLine(FString::Printf(TEXT("%s_%s_%d"), *Testimony.WitnessId.ToString(), *CurrentVoiceGroup, LineIndex + 1), CurrentWitness->GetMouthLocation());

	FText SourceNote = Testimony.bHistoricalFigure
		? LOCTEXT("HistoricalFigure", "실존 인물 · 대사는 지어낸 것입니다")
		: LOCTEXT("FictionalFigure", "지어낸 인물입니다");
	if (bHasVoice)
	{
		// 음성 모델의 사용 조건에 따라 기계로 만든 목소리임을 밝힌다.
		SourceNote = FText::Format(LOCTEXT("MachineVoice", "{0} · AI로 만든 목소리입니다"), SourceNote);
	}

	const bool bLastLine = LineIndex == CurrentLines.Num() - 1 && bSayingFarewell;
	const FText HintText = bLastLine
		? LOCTEXT("HintFinish", "[E] 또는 클릭 · 이야기 마치기")
		: LOCTEXT("HintNext", "[E] 또는 클릭 · 계속 듣기");

	LineShownSeconds = GetWorld()->GetRealTimeSeconds();
	Widget->ShowLine(Testimony.DisplayName, SourceNote, CurrentLines[LineIndex], HintText);
}

void UTestimonyListenerComponent::StopListening(bool bHeardToEnd)
{
	if (bHeardToEnd && CurrentWitness)
	{
		HeardWitnessIds.Add(CurrentWitness->GetTestimony().WitnessId);
		Knowledge.Add(CurrentWitness->GetTestimony().WitnessId);
	}

	SetChoosing(false);
	CurrentWitness = nullptr;
	CurrentLines.Reset();
	OfferedAsks.Reset();
	LineIndex = 0;
	bSayingFarewell = false;
	bAnswerWaiting = false;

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
		Widget->HideChoices();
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
	FText PromptFormat = LOCTEXT("PromptListen", "[E] {0} · 이야기 듣기");
	if (HeardWitnessIds.Contains(Testimony.WitnessId))
	{
		PromptFormat = FindAvailableAsks(Testimony).IsEmpty()
			? LOCTEXT("PromptAgain", "[E] {0} · 다시 말 걸기")
			: LOCTEXT("PromptMore", "[E] {0} · 더 이야기하기");
	}
	Widget->ShowPrompt(FText::Format(PromptFormat, Testimony.DisplayName));
}

void UTestimonyListenerComponent::RefreshHeardCount()
{
	// 이 장소에 있는 사람만 센다.
	int32 TotalCount = 0;
	int32 HeardCount = 0;
	for (TActorIterator<AWitnessActor> It(GetWorld()); It; ++It)
	{
		++TotalCount;
		HeardCount += HeardWitnessIds.Contains(It->GetTestimony().WitnessId) ? 1 : 0;
	}
	Widget->SetHeardCount(HeardCount, TotalCount);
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

	Widget->OnChoicePicked.BindUObject(this, &UTestimonyListenerComponent::OnChoicePicked);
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
