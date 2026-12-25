// Copyright Epic Games, Inc. All Rights Reserved.

#include "GoryeoProjectGameMode.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "March/MarchNorthActor.h"
#include "Rescue/RescueMissionActor.h"
#include "Sound/StorySoundSubsystem.h"
#include "Story/DepartureNightActor.h"
#include "Story/MorningAfterActor.h"
#include "Story/PassingDaysActor.h"
#include "Story/PrologueActor.h"
#include "Testimony/GaegyeongWitnesses.h"
#include "Testimony/RecordBookComponent.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "Testimony/WitnessActor.h"
#include "TimerManager.h"
#include "World/StoryPlaceActor.h"

#define LOCTEXT_NAMESPACE "GoryeoGameMode"

AGoryeoProjectGameMode::AGoryeoProjectGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AGoryeoProjectGameMode::StartPlay()
{
	Super::StartPlay();

	// keep the screen dark while the alley is being built
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (bBuildStoryPlace && PlayerController && PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
	}

	// repeat until the player pawn exists
	GetWorldTimerManager().SetTimer(PrepareStoryTimer, this, &AGoryeoProjectGameMode::PrepareStory, 0.2f, true);
}

void AGoryeoProjectGameMode::PrepareStory()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PrepareStoryTimer);

	AGoryeoProjectCharacter* PlayerCharacter = Cast<AGoryeoProjectCharacter>(PlayerPawn);
	Prologue = bBuildStoryPlace && bPlayPrologue && PlayerCharacter ? GetWorld()->SpawnActor<APrologueActor>() : nullptr;
	if (Prologue)
	{
		Prologue->OnReadyForPlace.BindUObject(this, &AGoryeoProjectGameMode::OpenFirstPlace);
		Prologue->Begin(PlayerCharacter, PrologueShots::GetKhitanWar());
		return;
	}
	OpenFirstPlace();
}

void AGoryeoProjectGameMode::OpenFirstPlace()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn)
	{
		return;
	}

	const bool bPlaceBuilt = bBuildStoryPlace && BuildStoryPlace(StoryPlaceFile, PlayerController, PlayerPawn);
	if (!bPlaceBuilt && bSpawnPrototypeWitnesses)
	{
		SpawnPrototypeWitnesses(PlayerPawn);
	}

	if (bBuildStoryPlace && PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, bPlaceBuilt && !IsValid(Prologue) ? 4.0f : 0.5f, FLinearColor::Black);
	}
}

void AGoryeoProjectGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!bAllowPlaceSwitchKey || !CurrentPlace || !PlayerController || !PlayerController->GetPawn())
	{
		return;
	}
	if (PlayerController->WasInputKeyJustPressed(EKeys::P))
	{
		TravelToNextPlace();
	}
}

void AGoryeoProjectGameMode::TravelToNextPlace()
{
	if (CurrentPlaceFile == StoryPlaceFile)
	{
		TravelToPlace(BurningPlaceFile);
	}
	else if (CurrentPlaceFile == BurningPlaceFile)
	{
		TravelToPlace(MorningPlaceFile);
	}
	else if (CurrentPlaceFile == MorningPlaceFile)
	{
		TravelToPlace(MarchDayFile, EMarchStage::FirstDay);
	}
	else if (MarchStage != EMarchStage::LastMorning)
	{
		const EMarchStage NextStage = static_cast<EMarchStage>(static_cast<uint8>(MarchStage) + 1);
		TravelToPlace(GetMarchFile(NextStage), NextStage);
	}
	else
	{
		TravelToPlace(StoryPlaceFile);
	}
}

void AGoryeoProjectGameMode::TravelToPlace(const FString& PlaceFile, EMarchStage NewMarchStage)
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	UTestimonyListenerComponent* Listener = PlayerPawn ? PlayerPawn->FindComponentByClass<UTestimonyListenerComponent>() : nullptr;
	const URecordBookComponent* RecordBook = PlayerPawn ? PlayerPawn->FindComponentByClass<URecordBookComponent>() : nullptr;
	if (!Listener || Listener->IsListening() || IsValid(PassingDays) || IsValid(Prologue) || (RecordBook && RecordBook->IsOpen()) || GetWorldTimerManager().IsTimerActive(TravelTimer))
	{
		return;
	}

	// nobody may start talking while the place is being taken down
	Listener->SetSuspended(true);
	NextPlaceFile = PlaceFile;
	MarchStage = NewMarchStage;

	const float FadeSeconds = 1.0f;
	if (PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, FadeSeconds, FLinearColor::Black, false, true);
	}
	if (UStorySoundSubsystem* Sounds = GetWorld()->GetSubsystem<UStorySoundSubsystem>())
	{
		Sounds->StopPlace(FadeSeconds);
	}
	GetWorldTimerManager().SetTimer(TravelTimer, this, &AGoryeoProjectGameMode::FinishTravel, FadeSeconds + 0.2f, false);
}

void AGoryeoProjectGameMode::FinishTravel()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn)
	{
		return;
	}

	const FString PreviousPlaceFile = CurrentPlaceFile;
	if (!BuildStoryPlace(NextPlaceFile, PlayerController, PlayerPawn))
	{
		// go back rather than leave the player in the dark
		BuildStoryPlace(PreviousPlaceFile, PlayerController, PlayerPawn);
	}

	if (UTestimonyListenerComponent* Listener = PlayerPawn->FindComponentByClass<UTestimonyListenerComponent>())
	{
		Listener->SetSuspended(false);
	}
	if (PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 3.0f, FLinearColor::Black);
	}
}

void AGoryeoProjectGameMode::PassDays(const FPassingDaysScene& DaysScene, const FString& PlaceFile)
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	AGoryeoProjectCharacter* PlayerCharacter = PlayerController ? Cast<AGoryeoProjectCharacter>(PlayerController->GetPawn()) : nullptr;
	if (!PlayerCharacter || IsValid(PassingDays))
	{
		return;
	}

	NextPlaceFile = PlaceFile;
	PassingDays = GetWorld()->SpawnActor<APassingDaysActor>();
	if (PassingDays)
	{
		PassingDays->OnDaysPassed.BindUObject(this, &AGoryeoProjectGameMode::OnDaysPassed);
		PassingDays->Begin(PlayerCharacter, DaysScene);
	}
}

void AGoryeoProjectGameMode::OnDaysPassed()
{
	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn)
	{
		return;
	}
	if (NextPlaceFile.IsEmpty() && bNextEpisodeWaiting)
	{
		BeginNextEpisode();
		return;
	}
	if (NextPlaceFile.IsEmpty())
	{
		// the episode is over, start again from the first night
		PlayerController->RestartLevel();
		return;
	}
	if (!BuildStoryPlace(NextPlaceFile, PlayerController, PlayerPawn))
	{
		UE_LOG(LogGoryeoProject, Error, TEXT("Could not build %s"), *NextPlaceFile);
		BuildStoryPlace(StoryPlaceFile, PlayerController, PlayerPawn);
	}
}

void AGoryeoProjectGameMode::OnNightOver(const FPassingDaysScene& DaysScene)
{
	PassDays(DaysScene, BurningPlaceFile);
}

void AGoryeoProjectGameMode::OnFireOver()
{
	FStoryDay FourthDay;
	FourthDay.DayName = LOCTEXT("Day_4_Name", "넷째 날");
	FourthDay.Rows = { LOCTEXT("Day_4_Row_1", "밤새 타던 불이 저절로 꺼졌다. 골목으로 돌아갔다.") };
	FPassingDaysScene DaysScene;
	DaysScene.Days = { FourthDay };
	PassDays(DaysScene, MorningPlaceFile);
}

void AGoryeoProjectGameMode::OnEpisodeOver()
{
	// what the chronicles say and what this game made up, side by side
	FStoryDay Recorded;
	Recorded.DayName = LOCTEXT("Ending_Recorded", "사료에 남은 일");
	Recorded.Rows = {
		LOCTEXT("Ending_Recorded_1", "1010년 음력 12월 28일 밤, 현종이 개경을 떠났다. 지채문이 곁을 지켰다."),
		LOCTEXT("Ending_Recorded_2", "1011년 음력 1월 1일, 거란군이 개경에 들어와 궁궐과 민가를 불태웠다.") };
	FStoryDay Imagined;
	Imagined.DayName = LOCTEXT("Ending_Imagined", "지어낸 이야기");
	Imagined.Rows = {
		LOCTEXT("Ending_Imagined_1", "할머니와 돌이, 창고지기와 이웃들은 지어낸 사람이다. 지채문의 말도 지어냈다."),
		LOCTEXT("Ending_Imagined_2", "그 골목에 정말로 살았던 사람들의 이름은, 전하지 않는다.") };
	FStoryDay Closing;
	Closing.DayName = LOCTEXT("Ending_Closing", "에피소드 1-1");
	Closing.Rows = { LOCTEXT("Ending_Closing_1", "임금이 떠난 골목. 끝.") };

	FPassingDaysScene DaysScene;
	DaysScene.Days = { Recorded, Imagined, Closing };
	DaysScene.CoverDelay = 0.6f;
	DaysScene.CoverSeconds = 3.0f;
	DaysScene.SecondsPerLetter = 0.075f;
	DaysScene.bEnding = true;
	DaysScene.EndingHint = LOCTEXT("NextEpisodeHint", "[E] 다음 이야기로");
	DaysScene.ReturningHint = LOCTEXT("NextEpisodeWait", "북쪽으로 가는 중");
	bNextEpisodeWaiting = true;
	PassDays(DaysScene, FString());
}

const FString& AGoryeoProjectGameMode::GetMarchFile(EMarchStage Stage) const
{
	return NorthMarch::IsNight(Stage) ? MarchNightFile : MarchDayFile;
}

void AGoryeoProjectGameMode::StartMarchStage(EMarchStage Stage)
{
	MarchStage = Stage;
	PassDays(NorthMarch::GetPassage(Stage), GetMarchFile(Stage));
}

void AGoryeoProjectGameMode::BeginNextEpisode()
{
	bNextEpisodeWaiting = false;

	// the old dark screen makes way for a new one, so hide the alley behind the camera fade
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (PlayerController && PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->SetManualCameraFade(1.0f, FLinearColor::Black, false);
	}
	if (IsValid(PassingDays))
	{
		PassingDays->Destroy();
	}
	PassingDays = nullptr;
	StartMarchStage(EMarchStage::FirstDay);
}

void AGoryeoProjectGameMode::OnMarchStageOver()
{
	if (MarchStage != EMarchStage::LastMorning)
	{
		StartMarchStage(static_cast<EMarchStage>(static_cast<uint8>(MarchStage) + 1));
		return;
	}

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	const UTestimonyListenerComponent* Listener = PlayerPawn ? PlayerPawn->FindComponentByClass<UTestimonyListenerComponent>() : nullptr;
	PassDays(NorthMarch::GetClosing(Listener ? Listener->GetKnowledge() : TSet<FName>()), FString());
}

bool AGoryeoProjectGameMode::BuildStoryPlace(const FString& PlaceFile, APlayerController* PlayerController, APawn* PlayerPawn)
{
	UWorld* World = GetWorld();

	for (AWitnessActor* Witness : PlaceWitnesses)
	{
		if (IsValid(Witness))
		{
			Witness->Destroy();
		}
	}
	PlaceWitnesses.Reset();
	if (IsValid(RescueMission))
	{
		// it lets go of the player before the place disappears
		RescueMission->Destroy();
	}
	RescueMission = nullptr;
	if (IsValid(DepartureNight))
	{
		DepartureNight->Destroy();
	}
	DepartureNight = nullptr;
	if (IsValid(MorningAfter))
	{
		MorningAfter->Destroy();
	}
	MorningAfter = nullptr;
	if (IsValid(MarchNorth))
	{
		// its people are kept for the next part of the march
		MarchNorth->Leave();
	}
	if (CurrentPlace)
	{
		CurrentPlace->Destroy();
		CurrentPlace = nullptr;
	}

	// far enough from the template level that none of it can be seen
	const FVector PlaceLocation(0.0, 60000.0, 0.0);
	AStoryPlaceActor* StoryPlace = World->SpawnActor<AStoryPlaceActor>(PlaceLocation, FRotator::ZeroRotator);
	if (!StoryPlace)
	{
		return false;
	}
	if (!StoryPlace->BuildPlace(PlaceFile))
	{
		StoryPlace->Destroy();
		return false;
	}
	CurrentPlace = StoryPlace;
	CurrentPlaceFile = PlaceFile;

	FTransform PlayerMark;
	if (StoryPlace->FindMark(TEXT("Player"), PlayerMark))
	{
		const FVector StandingLocation = PlayerMark.GetLocation() + FVector(0.0, 0.0, PlayerPawn->GetSimpleCollisionHalfHeight() + 3.0);
		PlayerPawn->SetActorLocationAndRotation(StandingLocation, PlayerMark.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
		PlayerController->SetControlRotation(PlayerMark.Rotator());
	}

	if (AGoryeoProjectCharacter* PlayerCharacter = Cast<AGoryeoProjectCharacter>(PlayerPawn))
	{
		PlayerCharacter->GetCharacterMovement()->MaxWalkSpeed = StoryWalkSpeed;
		// the template robot arms don't belong in 1010
		PlayerCharacter->GetFirstPersonMesh()->SetHiddenInGame(true);
	}

	if (PlaceFile == StoryPlaceFile)
	{
		SpawnWitnesses(*StoryPlace, GaegyeongWitnesses::GetNightOfDeparture());
		DepartureNight = World->SpawnActor<ADepartureNightActor>();
		if (DepartureNight)
		{
			DepartureNight->OnNightOver.BindUObject(this, &AGoryeoProjectGameMode::OnNightOver);
			DepartureNight->Begin(StoryPlace, Cast<AGoryeoProjectCharacter>(PlayerPawn), PlaceWitnesses.Num());
		}
	}
	else if (PlaceFile == BurningPlaceFile)
	{
		RescueMission = World->SpawnActor<ARescueMissionActor>();
		if (RescueMission)
		{
			RescueMission->OnMissionOver.BindUObject(this, &AGoryeoProjectGameMode::OnFireOver);
			RescueMission->Begin(StoryPlace, Cast<AGoryeoProjectCharacter>(PlayerPawn));
		}
	}
	else if (PlaceFile == MorningPlaceFile)
	{
		const UTestimonyListenerComponent* Listener = PlayerPawn->FindComponentByClass<UTestimonyListenerComponent>();
		SpawnWitnesses(*StoryPlace, GaegyeongWitnesses::GetMorningAfter(Listener ? Listener->GetKnowledge() : TSet<FName>()));
		MorningAfter = World->SpawnActor<AMorningAfterActor>();
		if (MorningAfter)
		{
			MorningAfter->OnEpisodeOver.BindUObject(this, &AGoryeoProjectGameMode::OnEpisodeOver);
			MorningAfter->Begin(StoryPlace, Cast<AGoryeoProjectCharacter>(PlayerPawn));
		}
	}

	const bool bMarching = PlaceFile == MarchDayFile || PlaceFile == MarchNightFile;
	if (bMarching)
	{
		if (!IsValid(MarchNorth))
		{
			MarchNorth = World->SpawnActor<AMarchNorthActor>();
		}
		if (MarchNorth)
		{
			MarchNorth->OnStageOver.BindUObject(this, &AGoryeoProjectGameMode::OnMarchStageOver);
			MarchNorth->Begin(StoryPlace, Cast<AGoryeoProjectCharacter>(PlayerPawn), MarchStage);
		}
		if (PlayerController->PlayerCameraManager && IsValid(PassingDays))
		{
			// the dark screen lifts by itself from here on
			PlayerController->PlayerCameraManager->StopCameraFade();
		}
	}
	else if (IsValid(MarchNorth))
	{
		MarchNorth->Destroy();
		MarchNorth = nullptr;
	}
	return true;
}

void AGoryeoProjectGameMode::SpawnWitnesses(const AStoryPlaceActor& StoryPlace, const TArray<FWitnessTestimony>& Testimonies)
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (const FWitnessTestimony& Testimony : Testimonies)
	{
		FTransform WitnessMark;
		if (!StoryPlace.FindMark(Testimony.WitnessId.ToString(), WitnessMark))
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("No place for witness %s"), *Testimony.WitnessId.ToString());
			continue;
		}
		if (AWitnessActor* Witness = GetWorld()->SpawnActor<AWitnessActor>(WitnessMark.GetLocation(), WitnessMark.Rotator(), SpawnParameters))
		{
			Witness->SetTestimony(Testimony);
			// the scene file already holds a figure standing here
			Witness->SetPlaceholderVisible(false);
			PlaceWitnesses.Add(Witness);
		}
	}
}

void AGoryeoProjectGameMode::SpawnPrototypeWitnesses(const APawn* PlayerPawn)
{
	UWorld* World = GetWorld();

	// witnesses placed by hand in the level take priority
	if (TActorIterator<AWitnessActor>(World))
	{
		return;
	}

	const TArray<FWitnessTestimony> Witnesses = GaegyeongWitnesses::GetNightOfDeparture();
	const FVector PlayerLocation = PlayerPawn->GetActorLocation();
	const float PlayerYaw = PlayerPawn->GetActorRotation().Yaw;
	const float StepDegrees = 30.0f;
	const float FirstDegrees = -StepDegrees * (Witnesses.Num() - 1) * 0.5f;
	const float SpawnDistance = 450.0f;

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(SpawnPrototypeWitnesses), false, PlayerPawn);

	for (int32 Index = 0; Index < Witnesses.Num(); ++Index)
	{
		const FVector Direction = FRotator(0.0f, PlayerYaw + FirstDegrees + StepDegrees * Index, 0.0f).Vector();
		FVector SpawnLocation = PlayerLocation + Direction * SpawnDistance;

		// stop in front of walls
		FHitResult WallHit;
		if (World->SweepSingleByChannel(WallHit, PlayerLocation, SpawnLocation, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(40.0f), QueryParams))
		{
			SpawnLocation = WallHit.Location;
		}

		// stand on the ground
		FHitResult GroundHit;
		if (World->LineTraceSingleByChannel(GroundHit, SpawnLocation, SpawnLocation - FVector(0.0f, 0.0f, 1000.0f), ECC_Visibility, QueryParams))
		{
			SpawnLocation = GroundHit.ImpactPoint;
		}

		FActorSpawnParameters SpawnParameters;
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AWitnessActor* Witness = World->SpawnActor<AWitnessActor>(SpawnLocation, (-Direction).Rotation(), SpawnParameters))
		{
			Witness->SetTestimony(Witnesses[Index]);
		}
	}

	UE_LOG(LogGoryeoProject, Log, TEXT("Spawned %d prototype witnesses"), Witnesses.Num());
}

#undef LOCTEXT_NAMESPACE
