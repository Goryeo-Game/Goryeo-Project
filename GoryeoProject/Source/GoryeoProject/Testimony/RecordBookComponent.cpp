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
	else if (Listener && !Listener->IsListening())
	{
		OpenBook();
	}
}

void URecordBookComponent::OnWitnessHeard()
{
	if (bOpen || bSealed || bOpenedAutomatically)
	{
		return;
	}

	// 마지막 사람의 이야기를 들으면 화면이 바뀌며 고르는 장면으로 넘어간다.
	CollectEntries();
	for (const FWitnessTestimony& Testimony : Entries)
	{
		if (!HasHeard(Testimony))
		{
			return;
		}
	}
	bOpenedAutomatically = true;
	OpenBook();
}

void URecordBookComponent::OnPersonPicked(int32 EntryIndex)
{
	if (!bOpen || bSealed || !Entries.IsValidIndex(EntryIndex) || !HasHeard(Entries[EntryIndex]))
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
	if (!bOpen || bSealed || GetPaperLeft() > 0)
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
	if (!Controller || !Listener)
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
	Entries.Reset();
	for (TActorIterator<AWitnessActor> It(GetWorld()); It; ++It)
	{
		// 물어본 말에 따라 책에 남을 글이 달라진다.
		FWitnessTestimony& Entry = Entries.Add_GetRef(It->GetTestimony());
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
	Widget->ShowPeople(PeopleViews, GetPaperLeft());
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
