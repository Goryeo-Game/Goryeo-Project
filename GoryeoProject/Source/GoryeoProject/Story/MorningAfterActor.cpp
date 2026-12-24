#include "Story/MorningAfterActor.h"
#include "Blueprint/UserWidget.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Rescue/RescueWidget.h"
#include "Testimony/RecordBookComponent.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "World/StoryPersonActor.h"
#include "World/StoryPlaceActor.h"

#define LOCTEXT_NAMESPACE "MorningAfter"

namespace MorningAfterSettings
{
	const TCHAR* const KeeperId = TEXT("GranaryKeeperAfter");
	constexpr double GateHintDistance = 210.0;
	constexpr double LettersDistance = 230.0;
	/** 몸을 낮추지 않아도 이만큼 다가가 내려다보면 읽은 것으로 친다. */
	constexpr double StandingLettersDistance = 175.0;
	constexpr float SecondsToRead = 1.2f;
	constexpr double ExitReach = 360.0;
	constexpr float HoldToLeaveSeconds = 1.1f;
}

AMorningAfterActor::AMorningAfterActor()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMorningAfterActor::Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter)
{
	MorningPlace = NewPlace;
	MorningPlayer = NewCharacter;
	if (!MorningPlace || !MorningPlayer)
	{
		return;
	}
	MorningListener = MorningPlayer->FindComponentByClass<UTestimonyListenerComponent>();
	RecordBook = MorningPlayer->FindComponentByClass<URecordBookComponent>();
	LowStance.Begin(MorningPlayer);

	FTransform Mark;
	if (MorningPlace->FindMark(TEXT("Exit"), Mark))
	{
		GateLocation = Mark.GetLocation();
	}
	if (MorningPlace->FindMark(TEXT("Gate_Letters"), Mark))
	{
		LettersLocation = Mark.GetLocation();
	}
	PrepareGate();
	HideMissingPeople();

	if (APlayerController* Controller = GetPlayerController())
	{
		GuideWidget = CreateWidget<URescueWidget>(Controller, URescueWidget::StaticClass());
		if (GuideWidget)
		{
			GuideWidget->SetTitle(LOCTEXT("Title", "불이 꺼진 뒤"));
			GuideWidget->AddToViewport();
		}
	}
	RefreshObjectives();
}

void AMorningAfterActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LowStance.End();
	if (GuideWidget)
	{
		GuideWidget->RemoveFromParent();
		GuideWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AMorningAfterActor::PrepareGate()
{
	auto ShowProps = [this](const FString& Prefix, bool bShown)
	{
		int32 LetterIndex = 0;
		while (UStaticMeshComponent* Letter = MorningPlace->FindProp(FString::Printf(TEXT("%s_%d"), *Prefix, LetterIndex)))
		{
			Letter->SetVisibility(bShown);
			++LetterIndex;
		}
	};
	const bool bKnowsSon = Knows(TEXT("OpenGateGrandmother.Son"));
	ShowProps(TEXT("gate_son"), bKnowsSon);
	ShowProps(TEXT("gate_child"), !bKnowsSon);
	ShowProps(TEXT("gate_lamp"), Knows(TEXT("OpenGateGrandmother.Stay")));

	// 돌이는 배운 글자만 쓸 수 있다. 이름 글자를 배우지 못했다면 아무것도 남기지 못했다.
	bHasLetters = Knows(TEXT("ChildLearningLetters.Stone"));
	struct FChildLetter
	{
		const TCHAR* PropName;
		bool bTaught;
	};
	const FChildLetter ChildLetters[] =
	{
		{ TEXT("letter_stone"), bHasLetters },
		{ TEXT("letter_home"), bHasLetters && Knows(TEXT("ChildLearningLetters.Home")) },
		{ TEXT("letter_live"), bHasLetters && Knows(TEXT("ChildLearningLetters.Live")) },
		{ TEXT("letter_go"), bHasLetters && Knows(TEXT("ChildLearningLetters.Go")) },
	};
	for (const FChildLetter& ChildLetter : ChildLetters)
	{
		if (UStaticMeshComponent* Letter = MorningPlace->FindProp(ChildLetter.PropName))
		{
			Letter->SetVisibility(ChildLetter.bTaught);
		}
	}
}

void AMorningAfterActor::HideMissingPeople()
{
	for (const TCHAR* NeighborId : { TEXT("NeighborWoman"), TEXT("NeighborYouth"), TEXT("NeighborElder") })
	{
		AStoryPersonActor* Person = MorningPlace->FindPerson(FString(NeighborId) + TEXT("After"));
		if (Person && !Knows(FString(TEXT("Fire.Saved.")) + NeighborId))
		{
			Person->SetActorHiddenInGame(true);
		}
	}
}

void AMorningAfterActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(MorningPlace) || !IsValid(MorningPlayer) || !MorningListener || !RecordBook || !GuideWidget || !GetPlayerController() || bLeaving)
	{
		return;
	}

	LowStance.Update(DeltaTime);
	if (MorningListener->IsListening() || MorningListener->IsSuspended())
	{
		// 이야기를 듣거나 책을 펼친 동안에는 안내를 감춘다.
		GuideWidget->SetPrompt(FText::GetEmpty(), 0.0f);
		GuideWidget->SetMarks({});
		HeldSeconds = 0.0f;
		return;
	}

	UpdateLetters(DeltaTime);
	UpdateGuide(DeltaTime);
}

void AMorningAfterActor::UpdateLetters(float DeltaTime)
{
	if (!bHasLetters || bLettersFound)
	{
		return;
	}

	// 발견했다고 알리지 않는다. 책의 글에 한 문장이 더해질 뿐이다.
	const double ReadingDistance = LowStance.GetAmount() > 0.6f ? MorningAfterSettings::LettersDistance : MorningAfterSettings::StandingLettersDistance;
	const bool bReading = IsLookingAt(LettersLocation, ReadingDistance, 0.86);
	LookedSeconds = bReading ? LookedSeconds + DeltaTime : 0.0f;
	if (LookedSeconds >= MorningAfterSettings::SecondsToRead)
	{
		bLettersFound = true;
		MorningListener->AddKnowledge(TEXT("After.StoneName"));
		UE_LOG(LogGoryeoProject, Log, TEXT("The child's letters have been found"));
	}
}

void AMorningAfterActor::UpdateGuide(float DeltaTime)
{
	if (!bKeeperMet && MorningListener->GetHeardWitnessIds().Contains(MorningAfterSettings::KeeperId))
	{
		bKeeperMet = true;
		RecordBook->AllowWriting();
		GuideWidget->ShowNote(LOCTEXT("WriteTitle", "종이 두 장"), LOCTEXT("WriteBody", "이제 적을 수 있다. 골목을 더 둘러본 뒤, 책을 펼쳐 두 사람의 이야기를 남긴다."), 8.0f);
		RefreshObjectives();
	}
	if (!bSealedNoted && RecordBook->IsSealed())
	{
		bSealedNoted = true;
		RefreshObjectives();
	}

	const FVector PlayerLocation = MorningPlayer->GetActorLocation();
	TArray<FRescueMark> Marks;
	if (bSealedNoted)
	{
		Marks.Add({ TEXT("Exit"), LOCTEXT("ExitMark", "문"), GateLocation + FVector(100.0, 0.0, 215.0) });
	}
	GuideWidget->SetMarks(Marks);

	const bool bAtExit = FVector::Dist2D(PlayerLocation, GateLocation) < MorningAfterSettings::ExitReach || PlayerLocation.X > GateLocation.X;
	if (!bAtExit)
	{
		HeldSeconds = 0.0f;
		// 무엇이 있는지는 말하지 않고, 몸을 낮출 수 있다는 것만 떠올리게 한다.
		const bool bAtOldGate = !bLettersFound && LowStance.GetAmount() < 0.1f && IsLookingAt(LettersLocation, MorningAfterSettings::GateHintDistance, 0.55);
		GuideWidget->SetPrompt(bAtOldGate ? LOCTEXT("LowHint", "[C] 몸을 낮춘다") : FText::GetEmpty(), 0.0f);
		return;
	}
	if (!bSealedNoted)
	{
		HeldSeconds = 0.0f;
		GuideWidget->SetPrompt(bKeeperMet
			? LOCTEXT("NotWritten", "아직 떠날 수 없다. [R] 책을 펼쳐 두 사람의 이야기를 남긴다")
			: LOCTEXT("NotMet", "아직 떠날 수 없다. 창고 앞에 창고지기가 있다"), 0.0f);
		return;
	}

	const APlayerController* Controller = GetPlayerController();
	const bool bKeyDown = Controller->IsInputKeyDown(EKeys::E) || Controller->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	HeldSeconds = bKeyDown ? HeldSeconds + DeltaTime : 0.0f;
	GuideWidget->SetPrompt(LOCTEXT("Leave", "[E] 꾹 눌러 골목을 떠난다"), FMath::Min(HeldSeconds / MorningAfterSettings::HoldToLeaveSeconds, 1.0f));
	if (HeldSeconds >= MorningAfterSettings::HoldToLeaveSeconds)
	{
		bLeaving = true;
		GuideWidget->RemoveFromParent();
		GuideWidget = nullptr;
		OnEpisodeOver.ExecuteIfBound();
	}
}

void AMorningAfterActor::RefreshObjectives()
{
	if (!GuideWidget)
	{
		return;
	}

	TArray<FRescueObjective> Objectives;
	Objectives.Add({ LOCTEXT("GoalKeeper", "창고가 있던 자리로 간다"), bKeeperMet });
	if (bKeeperMet)
	{
		Objectives.Add({ LOCTEXT("GoalWrite", "[R] 책을 펼쳐 두 사람의 이야기를 남긴다"), bSealedNoted });
	}
	if (bSealedNoted)
	{
		Objectives.Add({ LOCTEXT("GoalLeave", "골목 끝의 문으로 나간다"), false });
	}
	GuideWidget->SetObjectives(Objectives);
}

bool AMorningAfterActor::Knows(const FString& Knowledge) const
{
	return MorningListener && MorningListener->GetKnowledge().Contains(FName(*Knowledge));
}

bool AMorningAfterActor::IsLookingAt(const FVector& Target, double MaxDistance, double SmallestDot) const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	GetPlayerController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ToTarget = Target - ViewLocation;
	return ToTarget.Size() < MaxDistance && FVector::DotProduct(ToTarget.GetSafeNormal(), ViewRotation.Vector()) > SmallestDot;
}

APlayerController* AMorningAfterActor::GetPlayerController() const
{
	return IsValid(MorningPlayer) ? Cast<APlayerController>(MorningPlayer->GetController()) : nullptr;
}

#undef LOCTEXT_NAMESPACE
