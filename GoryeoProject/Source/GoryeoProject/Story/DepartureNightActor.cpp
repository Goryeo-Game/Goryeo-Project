#include "Story/DepartureNightActor.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Rescue/RescueWidget.h"
#include "Story/ProcessionActor.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "World/StoryPlaceActor.h"

#define LOCTEXT_NAMESPACE "DepartureNight"

namespace DepartureNightSettings
{
	/** 책에 남길 두 사람을 고르려면 적어도 두 사람의 이야기는 들어야 한다. */
	constexpr int32 FewestWitnesses = 2;
	constexpr double GateReach = 360.0;
	constexpr float HoldToLeaveSeconds = 1.1f;

	/** 행렬을 한동안 바라본 뒤에 화면이 어두워진다. */
	constexpr float ShortestWatchSeconds = 6.0f;
	constexpr float LongestWatchSeconds = 20.0f;
	/** 임금이 문 앞을 지난 뒤에도 이만큼은 더 바라본다. */
	constexpr float WatchAfterKingSeconds = 4.5f;
	constexpr float CoverSeconds = 3.3f;

	/** 이야기를 다 듣고 문에서 이만큼 가까워지면 임금의 행렬이 지나가기 시작한다. */
	constexpr double ProcessionCallDistance = 1300.0;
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
	if (NightListener)
	{
		SnowLesson.Begin(NightPlace, NightPlayer, NightListener->GetKnowledge());
		NightListener->OnAskPicked.BindUObject(this, &ADepartureNightActor::OnAskPicked);
	}

	FTransform Gate;
	if (!NightPlace->FindMark(TEXT("Exit"), Gate))
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No gate to end the night at"));
		NightListener = nullptr;
		return;
	}
	GateLocation = Gate.GetLocation();

	Procession = GetWorld()->SpawnActor<AProcessionActor>();
	if (Procession)
	{
		Procession->Begin(*NightPlace);
	}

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
	SnowLesson.End();
	if (NightListener)
	{
		NightListener->OnAskPicked.Unbind();
	}
	if (IsValid(Procession))
	{
		Procession->Destroy();
	}
	Procession = nullptr;
	if (GuideWidget)
	{
		GuideWidget->RemoveFromParent();
		GuideWidget = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void ADepartureNightActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(NightPlayer) || !NightListener || !GetPlayerController())
	{
		return;
	}
	if (SnowLesson.Update(DeltaTime))
	{
		NightListener->ContinueAnswer();
	}
	if (bWatching)
	{
		WatchProcession(DeltaTime);
	}
	else
	{
		UpdateGuide(DeltaTime);
	}
}

void ADepartureNightActor::UpdateGuide(float DeltaTime)
{
	if (!GuideWidget)
	{
		return;
	}

	// 이야기를 듣거나 책을 펼친 동안에는 안내를 감춘다.
	if (NightListener->IsListening() || NightListener->IsSuspended())
	{
		GuideWidget->SetPrompt(SnowLesson.IsTeaching() ? LOCTEXT("LessonSkip", "[E] 마저 쓴다") : FText::GetEmpty(), 0.0f);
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
	if (bHeardAll && Procession && FVector::Dist2D(PlayerLocation, GateLocation) < DepartureNightSettings::ProcessionCallDistance)
	{
		Procession->CallRoyalParty();
	}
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

bool ADepartureNightActor::OnAskPicked(FName AskId)
{
	if (!SnowLesson.Start(AskId))
	{
		return false;
	}

	if (GuideWidget)
	{
		const FText Title = AskId == FName(TEXT("ChildLearningLetters.Stone")) ? LOCTEXT("Lesson_Stone", "石 · 돌")
			: AskId == FName(TEXT("ChildLearningLetters.Home")) ? LOCTEXT("Lesson_Home", "家 · 집")
			: AskId == FName(TEXT("ChildLearningLetters.Live")) ? LOCTEXT("Lesson_Live", "生 · 살다")
			: LOCTEXT("Lesson_Go", "去 · 가다");
		GuideWidget->ShowNote(Title, LOCTEXT("LessonBody", "눈 위에 한 획씩 쓴다. 돌이가 옆에 따라 쓴다."), 5.0f);
	}
	return true;
}

void ADepartureNightActor::StartWatching()
{
	bWatching = true;
	GuideWidget->RemoveFromParent();
	GuideWidget = nullptr;

	FPassingDaysScene DaysScene;
	DaysScene.Days = MakeDays();
	DaysScene.CoverDelay = DepartureNightSettings::ShortestWatchSeconds;
	if (Procession)
	{
		// 아직 듣지 못한 이야기가 있는 채로 밤을 마쳐도, 임금이 지나가는 것은 보고 떠난다.
		Procession->CallRoyalParty();
		DaysScene.CoverDelay = FMath::Clamp(Procession->GetSecondsUntilKing() + DepartureNightSettings::WatchAfterKingSeconds, DepartureNightSettings::ShortestWatchSeconds, DepartureNightSettings::LongestWatchSeconds);
	}
	DaysScene.CoverSeconds = DepartureNightSettings::CoverSeconds;
	OnNightOver.ExecuteIfBound(DaysScene);
}

void ADepartureNightActor::WatchProcession(float DeltaTime) const
{
	APlayerController* Controller = GetPlayerController();
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FRotator WantedRotation = ((Procession ? Procession->GetWatchPoint() : GateLocation + FVector(1000.0, 0.0, 150.0)) - ViewLocation).Rotation();
	Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), WantedRotation, DeltaTime, 1.6f));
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

APlayerController* ADepartureNightActor::GetPlayerController() const
{
	return IsValid(NightPlayer) ? Cast<APlayerController>(NightPlayer->GetController()) : nullptr;
}

#undef LOCTEXT_NAMESPACE
