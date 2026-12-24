#include "Testimony/RecordBookComponent.h"
#include "Blueprint/UserWidget.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Testimony/RecordBookWidget.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "Testimony/WitnessActor.h"

void URecordBookComponent::SetupBookInput(UEnhancedInputComponent* InputComponent, UTestimonyListenerComponent* InListener)
{
	if (Listener != InListener)
	{
		Listener = InListener;
		if (Listener)
		{
			Listener->OnWitnessHeard.BindUObject(this, &URecordBookComponent::OnWitnessHeard);
		}
	}
	if (!InputComponent)
	{
		return;
	}

	if (!BookContext)
	{
		ToggleAction = NewObject<UInputAction>(this, TEXT("IA_ToggleRecordBook"));
		BookContext = NewObject<UInputMappingContext>(this, TEXT("IMC_RecordBook"));
		BookContext->MapKey(ToggleAction, EKeys::R);
	}

	if (const APlayerController* Controller = GetLocalController())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(BookContext, 1);
		}
	}

	InputComponent->BindAction(ToggleAction, ETriggerEvent::Started, this, &URecordBookComponent::OnToggleBook);
}

void URecordBookComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CloseBook(true);
	if (Widget)
	{
		Widget->RemoveNow();
		Widget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

ERecordChoice URecordBookComponent::GetChoice(FName WitnessId) const
{
	const ERecordChoice* FoundChoice = Choices.Find(WitnessId);
	return FoundChoice ? *FoundChoice : ERecordChoice::None;
}

void URecordBookComponent::OnToggleBook()
{
	if (bOpen)
	{
		CloseBook(false);
	}
	else if (Listener && !Listener->IsListening() && !Listener->IsSuspended())
	{
		OpenBook();
	}
}

void URecordBookComponent::OnWitnessHeard()
{
	RememberWitnesses();
}

void URecordBookComponent::RememberWitnesses()
{
	TArray<FWitnessTestimony> WitnessesHere;
	for (TActorIterator<AWitnessActor> It(GetWorld()); It; ++It)
	{
		if (It->GetTestimony().bForRecord)
		{
			WitnessesHere.Add(It->GetTestimony());
		}
	}
	// 불타는 골목처럼 증언자가 없는 곳에서는 전에 만난 사람들을 그대로 둔다.
	if (!bSealed && !WitnessesHere.IsEmpty())
	{
		MetWitnesses = MoveTemp(WitnessesHere);
	}
}

void URecordBookComponent::OnPersonPicked(int32 EntryIndex)
{
	if (!bOpen || bSealed || !bMayWrite || !Entries.IsValidIndex(EntryIndex) || !HasHeard(Entries[EntryIndex]))
	{
		return;
	}

	const FName WitnessId = Entries[EntryIndex].WitnessId;
	if (GetChoice(WitnessId) != ERecordChoice::None)
	{
		Choices.Add(WitnessId, ERecordChoice::None);
	}
	else if (GetPaperLeft() > 0)
	{
		Choices.Add(WitnessId, ERecordChoice::Plain);
	}
	ShowChoosingPage();
}

void URecordBookComponent::OnMethodPicked(int32 EntryIndex, ERecordChoice Method)
{
	if (!bOpen || bSealed || !Entries.IsValidIndex(EntryIndex) || !Entries[EntryIndex].bDangerousTruth)
	{
		return;
	}

	// 이미 고른 사람의 적는 방법만 바꾼다.
	const FName WitnessId = Entries[EntryIndex].WitnessId;
	if (GetChoice(WitnessId) != ERecordChoice::None && Method != ERecordChoice::None)
	{
		Choices.Add(WitnessId, Method);
	}
	ShowChoosingPage();
}

void URecordBookComponent::OnConfirm()
{
	if (!bOpen || bSealed || !bMayWrite || GetPaperLeft() > 0)
	{
		return;
	}

	bSealed = true;
	for (const FWitnessTestimony& Testimony : Entries)
	{
		UE_LOG(LogGoryeoProject, Log, TEXT("Record sealed: %s = %s"), *Testimony.WitnessId.ToString(), *UEnum::GetValueAsString(GetChoice(Testimony.WitnessId)));
	}
	ShowSealedPage();
}

void URecordBookComponent::OpenBook()
{
	APlayerController* Controller = GetLocalController();
	if (bOpen || !Controller || !Listener)
	{
		return;
	}

	if (!Widget)
	{
		Widget = CreateWidget<URecordBookWidget>(Controller, URecordBookWidget::StaticClass());
		if (!Widget)
		{
			return;
		}
		Widget->OnPersonPicked.BindUObject(this, &URecordBookComponent::OnPersonPicked);
		Widget->OnMethodPicked.BindUObject(this, &URecordBookComponent::OnMethodPicked);
		Widget->OnConfirmPicked.BindUObject(this, &URecordBookComponent::OnConfirm);
		Widget->OnBackPicked.BindUObject(this, &URecordBookComponent::CloseBook, false);
	}

	bOpen = true;
	Listener->SetSuspended(true);

	Controller->SetIgnoreMoveInput(true);
	Controller->SetIgnoreLookInput(true);
	Controller->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
	Controller->SetShowMouseCursor(true);
	InputLockedController = Controller;

	if (bSealed)
	{
		ShowSealedPage();
	}
	else
	{
		CollectEntries();
		ShowChoosingPage();
	}
	Widget->FadeIn();
}

void URecordBookComponent::CloseBook(bool bImmediately)
{
	if (!bOpen)
	{
		return;
	}

	bOpen = false;
	if (Listener)
	{
		Listener->SetSuspended(false);
	}
	if (APlayerController* Controller = InputLockedController.Get())
	{
		Controller->SetIgnoreMoveInput(false);
		Controller->SetIgnoreLookInput(false);
		Controller->SetShowMouseCursor(false);
		Controller->SetInputMode(FInputModeGameOnly());
	}
	InputLockedController.Reset();

	if (Widget)
	{
		if (bImmediately)
		{
			Widget->RemoveNow();
		}
		else
		{
			Widget->FadeOut();
		}
	}
}

void URecordBookComponent::CollectEntries()
{
	RememberWitnesses();
	Entries.Reset();
	for (const FWitnessTestimony& Testimony : MetWitnesses)
	{
		// 물어본 말과 겪은 일에 따라 책에 남을 글이 달라진다.
		FWitnessTestimony& Entry = Entries.Add_GetRef(Testimony);
		if (Listener)
		{
			const FText PlainText = Entry.MakeRecordText(ERecordChoice::Plain, Listener->GetKnowledge());
			const FText MaskedText = Entry.MakeRecordText(ERecordChoice::Masked, Listener->GetKnowledge());
			Entry.PlainRecord = PlainText;
			Entry.MaskedRecord = MaskedText;
		}
	}
}

void URecordBookComponent::ShowChoosingPage()
{
	TArray<FRecordPersonView> PeopleViews;
	for (const FWitnessTestimony& Testimony : Entries)
	{
		FRecordPersonView& PersonView = PeopleViews.AddDefaulted_GetRef();
		PersonView.Testimony = Testimony;
		PersonView.bHeard = HasHeard(Testimony);
		PersonView.Choice = GetChoice(Testimony.WitnessId);
	}
	Widget->ShowPeople(PeopleViews, GetPaperLeft(), bMayWrite);
}

void URecordBookComponent::ShowSealedPage()
{
	TArray<FText> WrittenRecords;
	int32 BlankCount = 0;
	for (const FWitnessTestimony& Testimony : Entries)
	{
		const ERecordChoice Choice = GetChoice(Testimony.WitnessId);
		if (Choice == ERecordChoice::None)
		{
			++BlankCount;
			continue;
		}

		const FText& RecordText = Choice == ERecordChoice::Masked ? Testimony.MaskedRecord : Testimony.PlainRecord;
		WrittenRecords.Add(RecordText.IsEmpty() ? Testimony.DisplayName : RecordText);
	}
	Widget->ShowSealedPage(WrittenRecords, BlankCount);
}

int32 URecordBookComponent::GetPaperLeft() const
{
	int32 UsedPaper = 0;
	for (const TPair<FName, ERecordChoice>& Choice : Choices)
	{
		if (Choice.Value != ERecordChoice::None)
		{
			++UsedPaper;
		}
	}
	return FMath::Max(PaperCount - UsedPaper, 0);
}

bool URecordBookComponent::HasHeard(const FWitnessTestimony& Testimony) const
{
	return Listener && Listener->GetHeardWitnessIds().Contains(Testimony.WitnessId);
}

APlayerController* URecordBookComponent::GetLocalController() const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	APlayerController* Controller = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	return Controller && Controller->IsLocalController() ? Controller : nullptr;
}
