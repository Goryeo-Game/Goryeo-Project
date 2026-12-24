#include "Rescue/RescueMissionActor.h"
#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Rescue/AlleyStoryComponent.h"
#include "Rescue/RescueWidget.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/RecordBookComponent.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "TimerManager.h"
#include "World/PlaceMaterials.h"
#include "World/StoryPersonActor.h"
#include "World/StoryPlaceActor.h"

#define LOCTEXT_NAMESPACE "RescueMission"

namespace RescueSettings
{
	/** 골목을 막은 들보 더미 셋과, 창고 문을 막는 들보 하나 */
	constexpr int32 BarrierCount = 4;
	constexpr int32 GranaryGroup = 4;
	constexpr float BeamFallSeconds = 0.42f;
	constexpr double BeamFallHeight = 175.0;
	/** 들보 더미 하나를 몇 번에 나누어 치우는지 */
	constexpr int32 StagesPerBarrier = 3;
	constexpr float PushSeconds = 1.1f;
	constexpr float BeamMoveSeconds = 0.9f;

	/** 짙은 연기 속에 서서 버틸 수 있는 시간 */
	constexpr float StandingBreathSeconds = 13.0f;
	/** 몸을 낮추면 연기를 이만큼만 마신다. */
	constexpr float LowBreathScale = 0.25f;
	constexpr float BreathRecoverSeconds = 5.0f;
	constexpr double LowHeightDrop = 72.0;
	constexpr float LowSpeedScale = 0.55f;

	/** 쓰러졌다 깨어나는 사이에 흐른 시간 */
	constexpr float CollapseCostSeconds = 50.0f;

	constexpr double TrailStep = 35.0;
	constexpr double FollowGap = 130.0;
	/** 문에서 이만큼 가까워지면 이웃이 스스로 큰길로 나간다. */
	constexpr double ExitReach = 380.0;
	constexpr double RoadLength = 900.0;
	constexpr double HearDistance = 1500.0;
	constexpr float HurrySeconds = 45.0f;

	const FKey ActKey = EKeys::E;
	const FKey ActPadKey = EKeys::Gamepad_FaceButton_Left;
	const FKey LowKey = EKeys::C;
	const FKey LowPadKey = EKeys::Gamepad_RightThumbstick;
}

ARescueMissionActor::ARescueMissionActor()
{
	PrimaryActorTick.bCanEverTick = true;
	Story = CreateDefaultSubobject<UAlleyStoryComponent>(TEXT("Story"));
}

void ARescueMissionActor::Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter)
{
	Place = NewPlace;
	Character = NewCharacter;
	if (!Place || !Character)
	{
		return;
	}
	Listener = Character->FindComponentByClass<UTestimonyListenerComponent>();
	RecordBook = Character->FindComponentByClass<URecordBookComponent>();
	StandingMeshHeight = Character->GetFirstPersonMesh()->GetRelativeLocation().Z;
	StandingSpeed = Character->GetCharacterMovement()->MaxWalkSpeed;
	SafeTransform = Character->GetActorTransform();

	FTransform Mark;
	if (Place->FindMark(TEXT("Water"), Mark))
	{
		WaterLocation = Mark.GetLocation();
	}
	if (Place->FindMark(TEXT("Exit"), Mark))
	{
		ExitLocation = Mark.GetLocation();
	}
	SetupBarriers();
	SetupNeighbors();
	SetupPapers();

	if (APlayerController* Controller = GetController())
	{
		Widget = CreateWidget<URescueWidget>(Controller, URescueWidget::StaticClass());
		if (Widget)
		{
			Widget->AddToViewport();
			Widget->ShowNote(LOCTEXT("StartTitle", "셋째 날"), LOCTEXT("StartBody", "거란군이 도성에 불을 놓았다. 연기 속에서 부르는 소리가 들린다. 사람들을 데리고 큰길로 나가야 한다."), 9.0f);
		}
	}
	Story->OnGranaryBlocked.BindUObject(this, &ARescueMissionActor::BlockGranary);
	Story->OnReadyToFollow.BindUObject(this, &ARescueMissionActor::StartFollowing);
	Story->Begin(Place, Character, Listener, Widget);
	RefreshObjectives();
}

void ARescueMissionActor::SetupBarriers()
{
	for (int32 BarrierIndex = 1; BarrierIndex <= RescueSettings::BarrierCount; ++BarrierIndex)
	{
		FBarrier Barrier;
		Barrier.Group = BarrierIndex;
		for (int32 BeamIndex = 0; ; ++BeamIndex)
		{
			UStaticMeshComponent* Component = Place->FindProp(FString::Printf(TEXT("wreck%d_%d"), BarrierIndex, BeamIndex));
			if (!Component)
			{
				break;
			}

			FBeam Beam;
			Beam.Component = Component;
			Beam.Start = Component->GetRelativeTransform();
			// 들보를 양쪽 담 밑에 번갈아 눕혀 쌓는다.
			const double Side = BeamIndex % 2 == 0 ? 1.0 : -1.0;
			FVector Rest(Beam.Start.GetLocation().X + (BeamIndex - 3) * 22.0, Side * (168.0 - 9.0 * (BeamIndex / 2)), 9.0 + 12.0 * (BeamIndex / 2));
			if (BarrierIndex == RescueSettings::GranaryGroup)
			{
				// 창고의 들보는 문 양옆의 마루 위로 밀어낸다.
				Rest = FVector(Beam.Start.GetLocation().X + Side * 205.0, Beam.Start.GetLocation().Y, 107.0 + 15.0 * (BeamIndex / 2));
				Component->SetVisibility(false);
			}
			Beam.End = FTransform(FRotator(0.0, BeamIndex * 3.0 - 8.0, 0.0), Rest);
			Barrier.Location += Component->GetComponentLocation();
			Barrier.Beams.Add(Beam);
		}
		if (Barrier.Beams.IsEmpty())
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("No beams for barrier %d"), BarrierIndex);
			continue;
		}
		Barrier.Location /= Barrier.Beams.Num();
		if (BarrierIndex == RescueSettings::GranaryGroup)
		{
			Barrier.bWaiting = true;
			Barrier.FallAmount = 0.0f;
			Place->SetGroupActive(BarrierIndex, false);
		}
		Barriers.Add(MoveTemp(Barrier));
	}
}

void ARescueMissionActor::SetupNeighbors()
{
	const TSet<FName> NothingKnown;
	const TSet<FName>& Knowledge = Listener ? Listener->GetKnowledge() : NothingKnown;
	float FirstCall = 4.0f;
	for (const FRescueNeighbor& Info : GaegyeongRescue::GetNeighbors())
	{
		FNeighbor Neighbor;
		Neighbor.Info = Info;
		AStoryPersonActor* Person = Place->FindPerson(Info.NeighborId.ToString());
		Neighbor.Person = Person;
		if (Person && !Info.AbsentIfKnown.IsNone() && Knowledge.Contains(Info.AbsentIfKnown))
		{
			Person->SetActorHiddenInGame(true);
			Neighbor.Person = nullptr;
		}
		Neighbor.State = Neighbor.Person.IsValid() ? ENeighborState::Calling : ENeighborState::Absent;
		if (Info.bStoryPerson && Neighbor.Person.IsValid())
		{
			Neighbor.State = ENeighborState::Waiting;
		}
		else
		{
			Neighbor.CallTimeLeft = FirstCall;
			FirstCall += 3.0f;
		}
		BurningGroups.Append(Info.BlockingFires);
		Neighbors.Add(MoveTemp(Neighbor));
	}
}

void ARescueMissionActor::SetupPapers()
{
	Papers = GaegyeongRescue::GetPapers();
	PaperTaken.Init(false, Papers.Num());
}

void ARescueMissionActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Widget)
	{
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
	if (IsValid(Character))
	{
		FVector MeshLocation = Character->GetFirstPersonMesh()->GetRelativeLocation();
		MeshLocation.Z = StandingMeshHeight;
		Character->GetFirstPersonMesh()->SetRelativeLocation(MeshLocation);
		Character->GetCharacterMovement()->MaxWalkSpeed = StandingSpeed;
		if (APlayerController* Controller = GetController(); Controller && bCollapsed)
		{
			Controller->SetIgnoreMoveInput(false);
		}
		StopReading();
	}
	Super::EndPlay(EndPlayReason);
}

void ARescueMissionActor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!IsValid(Place) || !IsValid(Character) || !Widget || !GetController())
	{
		return;
	}

	if (bReading)
	{
		UpdateReading();
		return;
	}
	if (RecordBook && RecordBook->IsOpen())
	{
		// 기록책을 보는 동안에도 골목의 시간은 멈춘다.
		Widget->SetPrompt(FText::GetEmpty(), 0.0f);
		bWaitingForRelease = true;
		return;
	}

	SpeechPauseLeft -= DeltaTime;
	Story->UpdateStory(DeltaTime, !bCollapsed && !bFinished, SpeechPauseLeft <= 0.0f);
	if (Story->IsTalking() || Story->IsHoldingTime())
	{
		// 이야기 속의 말과 이웃이 부르는 소리가 겹치지 않게 한다.
		SpeechPauseLeft = FMath::Max(SpeechPauseLeft, 0.8f);
	}
	UpdateBeams(DeltaTime);
	UpdateNeighbors(DeltaTime);
	UpdateBucket();
	UpdateMarks();
	if (bCollapsed)
	{
		return;
	}

	UpdateStance(DeltaTime);
	if (!Story->IsHoldingTime())
	{
		if (!bFinished)
		{
			FireClock += DeltaTime;
		}
		UpdateGuide(DeltaTime);
		UpdateBreath(DeltaTime);
	}
	UpdateTrail();
	UpdateAction(DeltaTime);
}

void ARescueMissionActor::UpdateStance(float DeltaTime)
{
	const APlayerController* Controller = GetController();
	const bool bWantsLow = Controller->IsInputKeyDown(RescueSettings::LowKey) || Controller->IsInputKeyDown(RescueSettings::LowPadKey);
	LowAmount = FMath::FInterpConstantTo(LowAmount, bWantsLow ? 1.0f : 0.0f, DeltaTime, 4.0f);

	// 카메라가 이 메시에 붙어 있다. 메시는 보이지 않으므로 통째로 내린다.
	USkeletalMeshComponent* Mesh = Character->GetFirstPersonMesh();
	FVector MeshLocation = Mesh->GetRelativeLocation();
	MeshLocation.Z = StandingMeshHeight - RescueSettings::LowHeightDrop * FMath::SmoothStep(0.0f, 1.0f, LowAmount);
	Mesh->SetRelativeLocation(MeshLocation);
	Character->GetCharacterMovement()->MaxWalkSpeed = StandingSpeed * FMath::Lerp(1.0f, RescueSettings::LowSpeedScale, LowAmount);
}

void ARescueMissionActor::UpdateBreath(float DeltaTime)
{
	using namespace RescueSettings;

	const float Density = Place->GetSmokeDensity(Character->GetActorLocation());
	const float Inhaled = Density * FMath::Lerp(1.0f, LowBreathScale, LowAmount);
	if (Density > 0.05f)
	{
		Breath -= Inhaled * DeltaTime / StandingBreathSeconds;
	}
	else
	{
		Breath += DeltaTime / BreathRecoverSeconds;
		if (Breath > 0.9f)
		{
			SafeTransform = Character->GetActorTransform();
		}
	}
	Breath = FMath::Clamp(Breath, 0.0f, 1.0f);
	Widget->SetBreath(Breath, Inhaled);

	CoughTimeLeft -= DeltaTime;
	if (Breath < 0.72f && Density > 0.05f && CoughTimeLeft <= 0.0f)
	{
		CoughTimeLeft = FMath::Lerp(1.7f, 3.6f, Breath);
		CoughIndex = CoughIndex % 3 + 1;
		if (UStorySoundSubsystem* Sounds = GetSounds())
		{
			Sounds->PlayEffect(FString::Printf(TEXT("Cough_%d"), CoughIndex), 0.8f);
		}
	}

	if (Breath <= 0.0f)
	{
		Collapse();
	}
}

void ARescueMissionActor::Collapse()
{
	bCollapsed = true;
	bHasWater = false;
	HeldSeconds = 0.0f;
	Widget->SetPrompt(FText::GetEmpty(), 0.0f);

	APlayerController* Controller = GetController();
	Controller->SetIgnoreMoveInput(true);
	Character->GetCharacterMovement()->StopMovementImmediately();
	if (Controller->PlayerCameraManager)
	{
		Controller->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, 1.2f, FLinearColor::Black, false, true);
	}
	GetWorldTimerManager().SetTimer(WakeUpTimer, this, &ARescueMissionActor::WakeUp, 3.0f, false);
}

void ARescueMissionActor::WakeUp()
{
	bCollapsed = false;
	APlayerController* Controller = GetController();
	if (!Controller || !IsValid(Character))
	{
		return;
	}

	FireClock += RescueSettings::CollapseCostSeconds;
	Breath = 1.0f;
	Character->SetActorLocation(SafeTransform.GetLocation(), false, nullptr, ETeleportType::TeleportPhysics);
	Controller->SetIgnoreMoveInput(false);
	if (Controller->PlayerCameraManager)
	{
		Controller->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 2.5f, FLinearColor::Black);
	}
	Widget->ShowNote(LOCTEXT("WakeTitle", "정신을 차렸다"), LOCTEXT("WakeBody", "연기 밖이다. 얼마나 지났는지 모르겠다. 그사이 불이 더 번졌다."), 6.0f);
}

void ARescueMissionActor::UpdateTrail()
{
	const FVector Ground = Character->GetActorLocation() - FVector(0.0, 0.0, Character->GetSimpleCollisionHalfHeight());
	if (Trail.IsEmpty() || FVector::Dist2D(Trail.Last(), Ground) > RescueSettings::TrailStep)
	{
		Trail.Add(FVector(Ground.X, Ground.Y, Place->GetActorLocation().Z));
	}
}

void ARescueMissionActor::UpdateBeams(float DeltaTime)
{
	for (FBarrier& Barrier : Barriers)
	{
		const bool bFalling = !Barrier.bWaiting && Barrier.FallAmount < 1.0f;
		if (bFalling)
		{
			Barrier.FallAmount = FMath::Min(Barrier.FallAmount + DeltaTime / RescueSettings::BeamFallSeconds, 1.0f);
		}
		for (FBeam& Beam : Barrier.Beams)
		{
			UStaticMeshComponent* Component = Beam.Component.Get();
			if (Component && bFalling)
			{
				const double Height = RescueSettings::BeamFallHeight * (1.0 - FMath::Square(Barrier.FallAmount));
				Component->SetRelativeLocation(Beam.Start.GetLocation() + FVector(0.0, 0.0, Height));
				continue;
			}
			if (!Component || Beam.Progress < 0.0f || Beam.Progress >= 1.0f)
			{
				continue;
			}
			Beam.Progress = FMath::Min(Beam.Progress + DeltaTime / RescueSettings::BeamMoveSeconds, 1.0f);
			const float Alpha = FMath::SmoothStep(0.0f, 1.0f, Beam.Progress);
			FVector Location = FMath::Lerp(Beam.Start.GetLocation(), Beam.End.GetLocation(), static_cast<double>(Alpha));
			Location.Z += 20.0 * FMath::Sin(UE_PI * Alpha);
			Component->SetRelativeLocationAndRotation(Location, FQuat::Slerp(Beam.Start.GetRotation(), Beam.End.GetRotation(), Alpha));
		}
	}
}

void ARescueMissionActor::UpdateNeighbors(float DeltaTime)
{
	using namespace RescueSettings;

	const FVector PlayerLocation = Character->GetActorLocation();
	int32 FollowerOrder = 0;
	for (FNeighbor& Neighbor : Neighbors)
	{
		AStoryPersonActor* Person = Neighbor.Person.Get();
		if (!Person)
		{
			continue;
		}

		if (Neighbor.State == ENeighborState::Calling)
		{
			if (bFinished)
			{
				continue;
			}
			if (FireClock > Neighbor.Info.EnduranceSeconds)
			{
				// 쓰러진 모습은 보여 주지 않는다. 부르는 소리가 멎을 뿐이다.
				Neighbor.State = ENeighborState::Lost;
				Person->SetActorHiddenInGame(true);
				Widget->ShowNote(FText::GetEmpty(), Neighbor.Info.LostNote, 6.0f);
				RefreshObjectives();
				continue;
			}

			Neighbor.CallTimeLeft -= DeltaTime;
			const bool bHeard = FVector::Dist(PlayerLocation, Person->GetActorLocation()) < HearDistance;
			if (Neighbor.CallTimeLeft <= 0.0f && SpeechPauseLeft <= 0.0f && bHeard && !bCollapsed)
			{
				const int32 CallIndex = Neighbor.CallCount % Neighbor.Info.Calls.Num();
				++Neighbor.CallCount;
				Say(Neighbor, FString::Printf(TEXT("Call_%d"), CallIndex + 1), Neighbor.Info.Calls[CallIndex]);
				const bool bHurry = Neighbor.Info.EnduranceSeconds - FireClock < HurrySeconds;
				Neighbor.CallTimeLeft = bHurry ? FMath::FRandRange(4.5f, 6.0f) : FMath::FRandRange(8.0f, 11.0f);
			}
		}
		else if (Neighbor.State == ENeighborState::Following)
		{
			++FollowerOrder;
			if (FVector::Dist2D(Person->GetActorLocation(), ExitLocation) < ExitReach)
			{
				Neighbor.State = ENeighborState::Leaving;
				Say(Neighbor, TEXT("Safe_1"), Neighbor.Info.SafeLine);
				RefreshObjectives();
				continue;
			}

			// 플레이어가 멈춰 있으면 줄을 서듯 조금씩 떨어져 선다.
			const bool bClose = FVector::Dist2D(Person->GetActorLocation(), PlayerLocation) < FollowGap * FollowerOrder;
			if (!bClose && Trail.IsValidIndex(Neighbor.TrailIndex) && Person->WalkToward(Trail[Neighbor.TrailIndex], Neighbor.Info.WalkSpeed, DeltaTime))
			{
				++Neighbor.TrailIndex;
			}
			// 창고의 마루와 계단을 오르내릴 수 있게 발을 바닥에 맞춘다.
			Person->StandOnFloor(DeltaTime, Character);
		}
		else if (Neighbor.State == ENeighborState::Leaving)
		{
			const FVector GateLocation = ExitLocation + FVector(130.0, 0.0, 0.0);
			const FVector Target = Neighbor.bPassedGate ? GateLocation + FVector(RoadLength, 0.0, 0.0) : GateLocation;
			if (Person->WalkToward(Target, Neighbor.Info.WalkSpeed, DeltaTime))
			{
				if (Neighbor.bPassedGate)
				{
					Neighbor.State = ENeighborState::Safe;
					Person->SetActorHiddenInGame(true);
				}
				Neighbor.bPassedGate = true;
			}
		}
	}
}

void ARescueMissionActor::Say(const FNeighbor& Neighbor, const FString& VoiceSuffix, const FText& Line)
{
	const AStoryPersonActor* Person = Neighbor.Person.Get();
	if (!Person)
	{
		return;
	}
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		Sounds->PlayVoiceLine(FString::Printf(TEXT("%s_%s"), *Neighbor.Info.NeighborId.ToString(), *VoiceSuffix), Person->GetMouthLocation());
	}
	const float Seconds = FMath::Max(2.6f, Line.ToString().Len() * 0.17f);
	const FText& Speaker = Neighbor.State == ENeighborState::Calling ? Neighbor.Info.UnseenName : Neighbor.Info.DisplayName;
	Widget->ShowSpeech(Speaker, Line, Seconds);
	SpeechPauseLeft = Seconds + 0.6f;
}

void ARescueMissionActor::UpdateBucket()
{
	UStaticMeshComponent* Bucket = Place->FindProp(TEXT("bucket_body"));
	UStaticMeshComponent* Water = Place->FindProp(TEXT("bucket_water"));
	if (!Bucket || !Water)
	{
		return;
	}
	Water->SetVisibility(bHasWater);
	Bucket->SetVisibility(!bBucketTaken || bHasWater);
	if (!bHasWater)
	{
		return;
	}

	// 두 손으로 든 것처럼 눈앞 아래에 둔다. 걸을 때 조금 흔들린다.
	FVector ViewLocation;
	FRotator ViewRotation;
	GetController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FRotator Level(0.0, ViewRotation.Yaw, 0.0);
	const float Speed = static_cast<float>(Character->GetVelocity().Size2D());
	const double Bob = FMath::Sin(GetWorld()->GetTimeSeconds() * 8.5f) * FMath::Min(Speed / 330.0f, 1.0f) * 1.6;
	const FVector Location = ViewLocation + Level.RotateVector(FVector(46.0, 12.0, -50.0 + Bob));
	Bucket->SetWorldLocationAndRotation(Location, Level);
	Water->SetWorldLocationAndRotation(Location, Level);
}

void ARescueMissionActor::UpdateMarks()
{
	TArray<FRescueMark> Marks;
	if (!bFinished && !bCollapsed)
	{
		for (int32 Index = 0; Index < Papers.Num(); ++Index)
		{
			const FString MarkName = FString::Printf(TEXT("Paper_%d"), Index + 1);
			FTransform Mark;
			if (!PaperTaken[Index] && Place->FindMark(MarkName, Mark))
			{
				Marks.Add({ FName(*MarkName), LOCTEXT("PaperMark", "글"), Mark.GetLocation() + FVector(0.0, 0.0, 42.0) });
			}
		}
		// 물이 필요하다는 것을 안 뒤에만 항아리를 알려 준다.
		if (bKnowsWaterNeeded && !bHasWater && !BurningGroups.IsEmpty())
		{
			Marks.Add({ TEXT("Water"), LOCTEXT("WaterMark", "물"), WaterLocation + FVector(0.0, -50.0, 118.0) });
		}
		Story->AddMarks(Marks);
	}
	Widget->SetMarks(Marks);
}

void ARescueMissionActor::UpdateGuide(float DeltaTime)
{
	if (bGuideShown)
	{
		return;
	}
	GuideDelay -= DeltaTime;
	if (GuideDelay > 0.0f)
	{
		return;
	}

	bGuideShown = true;
	if (!PaperTaken.Contains(true))
	{
		Widget->ShowNote(LOCTEXT("GuideTitle", "흩어진 글"),
			LOCTEXT("GuideBody", "붉은 끈으로 묶인 종이를 찾아 줍는다. 가까이 가면 '글' 표시가 보인다. 모두 네 묶음이다."),
			10.0f, PlaceMaterials::LoadPicture(TEXT("Portraits/PaperGuide.png")));
	}
}

double ARescueMissionActor::GetAttention(const FVector& Target, double MaxDistance) const
{
	FVector ViewLocation;
	FRotator ViewRotation;
	GetController()->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ToTarget = (Target - ViewLocation) * FVector(1.0, 1.0, 0.0);
	const double Distance = ToTarget.Size();
	if (Distance > MaxDistance)
	{
		return -1.0;
	}

	const FVector Forward = FRotator(0.0, ViewRotation.Yaw, 0.0).Vector();
	const double Facing = Distance < 45.0 ? 1.0 : FVector::DotProduct(ToTarget / Distance, Forward);
	constexpr double WidestFacing = 0.5;
	return Facing < WidestFacing ? -1.0 : 0.5 * Facing + 0.5 * (1.0 - Distance / MaxDistance);
}

bool ARescueMissionActor::IsReachable(const FNeighbor& Neighbor) const
{
	for (const int32 Group : Neighbor.Info.BlockingFires)
	{
		if (BurningGroups.Contains(Group))
		{
			return false;
		}
	}
	return true;
}

ARescueMissionActor::FAction ARescueMissionActor::FindAction() const
{
	FAction BestAction;
	if (bFinished)
	{
		if (RecordBook && RecordBook->HasPeople() && !RecordBook->IsSealed())
		{
			BestAction.Kind = EActionKind::OpenBook;
			BestAction.Index = 0;
		}
		return BestAction;
	}
	double BestAttention = 0.0;
	auto Consider = [&](EActionKind Kind, int32 Index, const FVector& Target, double MaxDistance)
	{
		const double Attention = GetAttention(Target, MaxDistance);
		if (Attention > BestAttention)
		{
			BestAttention = Attention;
			BestAction.Kind = Kind;
			BestAction.Index = Index;
		}
	};

	const FVector PlayerLocation = Character->GetActorLocation();
	for (int32 Index = 0; Index < Barriers.Num(); ++Index)
	{
		const FBarrier& Barrier = Barriers[Index];
		if (Barrier.bCleared || Barrier.bWaiting)
		{
			continue;
		}
		if (Barrier.Group == RescueSettings::GranaryGroup)
		{
			Consider(EActionKind::PushBeam, Index, Barrier.Location, 190.0);
		}
		else
		{
			// 더미가 골목을 가로지르므로 플레이어가 선 높이의 가까운 곳을 본다.
			const FVector Nearest(Barrier.Location.X, PlayerLocation.Y, PlayerLocation.Z);
			Consider(EActionKind::PushBeam, Index, Nearest, 240.0);
		}
	}
	for (int32 Index = 0; Index < Neighbors.Num(); ++Index)
	{
		const FNeighbor& Neighbor = Neighbors[Index];
		if (Neighbor.State != ENeighborState::Calling || !Neighbor.Person.IsValid())
		{
			continue;
		}
		const FVector PersonLocation = Neighbor.Person->GetActorLocation();
		if (IsReachable(Neighbor))
		{
			Consider(EActionKind::MeetNeighbor, Index, PersonLocation, 230.0);
		}
		else
		{
			Consider(EActionKind::PourWater, Index, PersonLocation, 420.0);
		}
	}
	for (int32 Index = 0; Index < Papers.Num(); ++Index)
	{
		FTransform Mark;
		if (!PaperTaken[Index] && Place->FindMark(FString::Printf(TEXT("Paper_%d"), Index + 1), Mark))
		{
			Consider(EActionKind::PickPaper, Index, Mark.GetLocation(), 190.0);
		}
	}
	if (!bHasWater && !BurningGroups.IsEmpty())
	{
		Consider(EActionKind::FillBucket, 0, WaterLocation, 210.0);
	}
	TArray<FAlleyStoryTarget> StoryTargets;
	Story->AddTargets(StoryTargets);
	for (const FAlleyStoryTarget& Target : StoryTargets)
	{
		Consider(EActionKind::Story, static_cast<int32>(Target.Action), Target.Location, Target.MaxDistance);
	}
	Consider(EActionKind::Leave, 0, ExitLocation + FVector(130.0, 0.0, 0.0), 300.0);
	return BestAction;
}

FText ARescueMissionActor::GetActionPrompt(const FAction& Action) const
{
	switch (Action.Kind)
	{
	case EActionKind::PushBeam:
		return FText::Format(LOCTEXT("PushBeam", "[E] 꾹 눌러 들보 밀어내기 ({0}/{1})"), Barriers[Action.Index].MovedStages, RescueSettings::StagesPerBarrier);
	case EActionKind::MeetNeighbor:
		return FText::Format(LOCTEXT("MeetNeighbor", "[E] {0}에게 손 내밀기"), Neighbors[Action.Index].Info.DisplayName);
	case EActionKind::FillBucket:
		return LOCTEXT("FillBucket", "[E] 항아리에서 물 긷기");
	case EActionKind::PourWater:
		return bHasWater ? LOCTEXT("PourWater", "[E] 불에 물 끼얹기") : LOCTEXT("NeedWater", "불길이 막고 있다. 항아리에서 물을 길어 와야 한다");
	case EActionKind::PickPaper:
		return LOCTEXT("PickPaper", "[E] 붉은 끈으로 묶인 글 줍기");
	case EActionKind::Story:
		return Story->GetPrompt(static_cast<EAlleyStoryAction>(Action.Index));
	case EActionKind::Leave:
		if (CountNeighbors(ENeighborState::Waiting) > 0)
		{
			return Story->IsGateSceneDone()
				? LOCTEXT("KeeperLeft", "아직 떠날 수 없다. 창고지기가 창고 안에 있다")
				: LOCTEXT("GrandmotherLeft", "아직 떠날 수 없다. 할머니가 대문 앞에 있다");
		}
		return CountNeighbors(ENeighborState::Calling) > 0
			? LOCTEXT("LeaveEarly", "[E] 골목을 떠난다 · 아직 부르는 소리가 들린다")
			: LOCTEXT("Leave", "[E] 골목을 떠난다");
	case EActionKind::OpenBook:
		return LOCTEXT("OpenBook", "[E] 기록책을 펼쳐 두 사람의 이야기를 남긴다");
	default:
		return FText::GetEmpty();
	}
}

void ARescueMissionActor::UpdateAction(float DeltaTime)
{
	const APlayerController* Controller = GetController();
	const bool bKeyDown = Controller->IsInputKeyDown(RescueSettings::ActKey) || Controller->IsInputKeyDown(RescueSettings::ActPadKey);
	if (!bKeyDown)
	{
		bWaitingForRelease = false;
	}
	if (UpdateStoryKeys(bKeyDown, DeltaTime))
	{
		return;
	}

	const FAction Action = FindAction();
	if (!(Action == HeldAction))
	{
		HeldAction = Action;
		HeldSeconds = 0.0f;
	}

	if (Action.Kind == EActionKind::PourWater)
	{
		bKnowsWaterNeeded = true;
	}

	const bool bHold = Action.Kind == EActionKind::PushBeam;
	const bool bActing = bKeyDown && !bWaitingForRelease && Action.Kind != EActionKind::None;
	HeldSeconds = bActing && bHold ? HeldSeconds + DeltaTime : 0.0f;
	Widget->SetPrompt(GetActionPrompt(Action), bHold ? FMath::Min(HeldSeconds / RescueSettings::PushSeconds, 1.0f) : 0.0f);

	if (bActing && (!bHold || HeldSeconds >= RescueSettings::PushSeconds))
	{
		HeldSeconds = 0.0f;
		// 들보는 계속 누르고 있으면 이어서 민다.
		bWaitingForRelease = !bHold;
		DoAction(Action);
	}
}

bool ARescueMissionActor::UpdateStoryKeys(bool bKeyDown, float DeltaTime)
{
	if (!Story->IsHoldingTime())
	{
		return false;
	}

	HeldAction = FAction();
	HeldSeconds = 0.0f;
	const bool bPressed = bKeyDown && !bWaitingForRelease;
	if (Story->IsPlayingScene())
	{
		Widget->SetPrompt(Story->CanSkipLine() ? LOCTEXT("SkipLine", "[E] 넘기기") : FText::GetEmpty(), 0.0f);
		if (bPressed && Story->CanSkipLine())
		{
			bWaitingForRelease = true;
			Story->SkipLine();
		}
		return true;
	}

	// 대문에 글을 쓰는 동안에는 쓰는 일만 할 수 있다.
	Widget->SetPrompt(Story->GetPrompt(EAlleyStoryAction::WriteOnGate), Story->GetWrittenAmount());
	if (bPressed && Story->WriteOnGate(DeltaTime))
	{
		bWaitingForRelease = true;
	}
	return true;
}

void ARescueMissionActor::BlockGranary()
{
	for (FBarrier& Barrier : Barriers)
	{
		if (Barrier.Group != RescueSettings::GranaryGroup || !Barrier.bWaiting)
		{
			continue;
		}
		Barrier.bWaiting = false;
		for (const FBeam& Beam : Barrier.Beams)
		{
			if (UStaticMeshComponent* Component = Beam.Component.Get())
			{
				Component->SetVisibility(true);
			}
		}
		Place->SetGroupActive(Barrier.Group, true);
		if (UStorySoundSubsystem* Sounds = GetSounds())
		{
			Sounds->PlayEffect(TEXT("Beam_Fall"), 1.0f, &Barrier.Location);
		}
		RefreshObjectives();
		return;
	}
	// 들보가 없는 장면 파일이라면 막힌 것 없이 이어 간다.
	Story->OpenGranary();
	RefreshObjectives();
}

void ARescueMissionActor::StartFollowing(FName NeighborId)
{
	for (FNeighbor& Neighbor : Neighbors)
	{
		if (Neighbor.Info.NeighborId == NeighborId && Neighbor.State == ENeighborState::Waiting)
		{
			Neighbor.State = ENeighborState::Following;
			Neighbor.TrailIndex = FMath::Max(Trail.Num() - 1, 0);
		}
	}
	RefreshObjectives();
}

void ARescueMissionActor::DoAction(const FAction& Action)
{
	UStorySoundSubsystem* Sounds = GetSounds();
	switch (Action.Kind)
	{
	case EActionKind::PushBeam:
		PushBeams(Barriers[Action.Index]);
		break;

	case EActionKind::MeetNeighbor:
	{
		FNeighbor& Neighbor = Neighbors[Action.Index];
		Neighbor.State = ENeighborState::Following;
		// 지금 플레이어가 선 자리부터 따라온다.
		Neighbor.TrailIndex = FMath::Max(Trail.Num() - 1, 0);
		Say(Neighbor, TEXT("Found_1"), Neighbor.Info.FoundLine);
		break;
	}

	case EActionKind::FillBucket:
		bHasWater = true;
		bBucketTaken = true;
		if (Sounds)
		{
			Sounds->PlayEffect(TEXT("Water_Fill"), 0.8f);
		}
		break;

	case EActionKind::PourWater:
	{
		if (!bHasWater)
		{
			break;
		}
		bHasWater = false;
		const FNeighbor& Neighbor = Neighbors[Action.Index];
		for (const int32 Group : Neighbor.Info.BlockingFires)
		{
			if (BurningGroups.Remove(Group) > 0)
			{
				Place->SetGroupActive(Group, false);
				break;
			}
		}
		if (Sounds)
		{
			const FVector FireLocation = Neighbor.Person.IsValid() ? Neighbor.Person->GetActorLocation() : Character->GetActorLocation();
			Sounds->PlayEffect(TEXT("Water_Pour"), 1.0f, &FireLocation);
		}
		if (!IsReachable(Neighbor))
		{
			Widget->ShowNote(FText::GetEmpty(), LOCTEXT("HalfOut", "불길이 반쯤 잦아들었다. 한 번 더 길어 와야 한다."), 4.0f);
		}
		break;
	}

	case EActionKind::PickPaper:
	{
		PaperTaken[Action.Index] = true;
		// 묶음은 종이, 글씨, 끈, 탄 귀퉁이로 나뉘어 있다.
		for (const TCHAR* Part : { TEXT(""), TEXT("_ink"), TEXT("_cord"), TEXT("_burn") })
		{
			if (UStaticMeshComponent* Paper = Place->FindProp(FString::Printf(TEXT("paper%d%s"), Action.Index + 1, Part)))
			{
				Paper->SetVisibility(false);
			}
		}
		// 글이 놓인 자리를 비추던 빛의 묶음은 21번부터다.
		constexpr int32 FirstPaperGroup = 21;
		Place->SetGroupActive(FirstPaperGroup + Action.Index, false);
		if (Sounds)
		{
			Sounds->PlayEffect(TEXT("Paper"), 0.8f);
		}
		StartReading(Action.Index);
		if (Listener)
		{
			Listener->AddKnowledge(*FString::Printf(TEXT("Fire.Paper%d"), Action.Index + 1));
		}
		break;
	}

	case EActionKind::Story:
		Story->Act(static_cast<EAlleyStoryAction>(Action.Index));
		break;

	case EActionKind::Leave:
		if (CountNeighbors(ENeighborState::Waiting) == 0)
		{
			FinishMission();
		}
		break;

	case EActionKind::OpenBook:
		RecordBook->OpenBook();
		break;

	default:
		break;
	}
	RefreshObjectives();
}

void ARescueMissionActor::StartReading(int32 PaperIndex)
{
	APlayerController* Controller = GetController();
	if (bReading || !Controller)
	{
		return;
	}

	bReading = true;
	bGuideShown = true;
	ReadingStartSeconds = GetWorld()->GetRealTimeSeconds();
	Controller->SetIgnoreMoveInput(true);
	Controller->SetIgnoreLookInput(true);
	Character->GetCharacterMovement()->StopMovementImmediately();
	Widget->SetPrompt(FText::GetEmpty(), 0.0f);
	Widget->SetMarks({});
	Widget->OpenPaper(Papers[PaperIndex].Title, Papers[PaperIndex].Body,
		LOCTEXT("PaperHint", "읽는 동안에는 시간이 흐르지 않는다    [E] 품에 넣는다"),
		PlaceMaterials::LoadPicture(FString::Printf(TEXT("Portraits/Paper_%d.png"), PaperIndex + 1)));
}

void ARescueMissionActor::UpdateReading()
{
	const APlayerController* Controller = GetController();
	const bool bKeyDown = Controller->IsInputKeyDown(RescueSettings::ActKey) || Controller->IsInputKeyDown(RescueSettings::ActPadKey)
		|| Controller->IsInputKeyDown(EKeys::LeftMouseButton) || Controller->IsInputKeyDown(EKeys::Enter);
	if (!bKeyDown)
	{
		// 글을 주울 때 누른 키를 뗀 뒤에야 닫을 수 있다.
		bWaitingForRelease = false;
		return;
	}

	constexpr double ShortestSeconds = 0.5;
	if (!bWaitingForRelease && GetWorld()->GetRealTimeSeconds() - ReadingStartSeconds > ShortestSeconds)
	{
		bWaitingForRelease = true;
		StopReading();
		if (UStorySoundSubsystem* Sounds = GetSounds())
		{
			Sounds->PlayEffect(TEXT("Paper"), 0.6f);
		}
	}
}

void ARescueMissionActor::StopReading()
{
	if (!bReading)
	{
		return;
	}

	bReading = false;
	if (APlayerController* Controller = GetController())
	{
		Controller->SetIgnoreMoveInput(false);
		Controller->SetIgnoreLookInput(false);
	}
	if (Widget)
	{
		Widget->ClosePaper();
	}
}

void ARescueMissionActor::PushBeams(FBarrier& Barrier)
{
	if (Barrier.bCleared)
	{
		return;
	}

	// 위에 얹힌 들보부터 나누어 민다.
	++Barrier.MovedStages;
	const int32 BeamCount = Barrier.Beams.Num();
	const int32 LeftAfter = Barrier.MovedStages >= RescueSettings::StagesPerBarrier ? 0 : BeamCount - FMath::DivideAndRoundUp(BeamCount * Barrier.MovedStages, RescueSettings::StagesPerBarrier);
	for (int32 Index = LeftAfter; Index < BeamCount; ++Index)
	{
		if (Barrier.Beams[Index].Progress < 0.0f)
		{
			Barrier.Beams[Index].Progress = 0.0f;
		}
	}
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		Sounds->PlayEffect(FString::Printf(TEXT("Beam_%d"), FMath::Clamp(Barrier.MovedStages, 1, 3)), 1.0f, &Barrier.Location);
	}
	if (LeftAfter == 0)
	{
		Barrier.bCleared = true;
		Place->SetGroupActive(Barrier.Group, false);
		if (Barrier.Group == RescueSettings::GranaryGroup)
		{
			Story->OpenGranary();
		}
	}
}

void ARescueMissionActor::FinishMission()
{
	bFinished = true;
	if (RecordBook)
	{
		RecordBook->AllowWriting();
	}

	// 문까지 따라온 사람은 함께 나간 것으로 친다.
	TArray<FText> Notes;
	for (FNeighbor& Neighbor : Neighbors)
	{
		if (Neighbor.State == ENeighborState::Absent)
		{
			Notes.Add(LOCTEXT("LeftEarlier", "옆집은 비어 있었다. 그 밤에 이미 떠난 뒤였다."));
			continue;
		}
		const bool bSaved = Neighbor.State == ENeighborState::Following || Neighbor.State == ENeighborState::Leaving || Neighbor.State == ENeighborState::Safe;
		Notes.Add(bSaved ? Neighbor.Info.SavedNote : Neighbor.Info.LostNote);
		if (bSaved && Neighbor.State == ENeighborState::Following)
		{
			Neighbor.State = ENeighborState::Leaving;
		}
		if (bSaved && Listener)
		{
			Listener->AddKnowledge(*FString::Printf(TEXT("Fire.Saved.%s"), *Neighbor.Info.NeighborId.ToString()));
		}
	}
	int32 PaperCount = 0;
	for (const bool bTaken : PaperTaken)
	{
		PaperCount += bTaken ? 1 : 0;
	}
	Notes.Add(PaperCount > 0
		? FText::Format(LOCTEXT("PaperNote", "흩어진 글 {0}묶음을 품에 넣었다."), PaperCount)
		: LOCTEXT("NoPaperNote", "흩어진 글은 모두 탔다."));

	Widget->ShowNote(LOCTEXT("EndTitle", "그날의 기록"), FText::Join(FText::FromString(TEXT("\n")), Notes), 25.0f);
	UE_LOG(LogGoryeoProject, Log, TEXT("Rescue finished: %d papers, clock %.0f seconds"), PaperCount, FireClock);
}

void ARescueMissionActor::RefreshObjectives()
{
	if (!Widget)
	{
		return;
	}

	int32 PathCount = 0;
	int32 ClearedCount = 0;
	for (const FBarrier& Barrier : Barriers)
	{
		if (Barrier.Group != RescueSettings::GranaryGroup)
		{
			++PathCount;
			ClearedCount += Barrier.bCleared ? 1 : 0;
		}
	}
	const int32 AbsentCount = CountNeighbors(ENeighborState::Absent);
	const int32 LostCount = CountNeighbors(ENeighborState::Lost);
	const int32 OutCount = CountNeighbors(ENeighborState::Leaving) + CountNeighbors(ENeighborState::Safe);
	const int32 FollowingCount = CountNeighbors(ENeighborState::Following);
	const int32 NeighborCount = Neighbors.Num() - AbsentCount;
	int32 PaperCount = 0;
	for (const bool bTaken : PaperTaken)
	{
		PaperCount += bTaken ? 1 : 0;
	}

	TArray<FRescueObjective> Objectives;
	Objectives.Add({ FText::Format(LOCTEXT("GoalPath", "무너진 들보를 치운다 {0}/{1}"), ClearedCount, PathCount), ClearedCount == PathCount });
	Objectives.Add({ LOCTEXT("GoalGate", "대문 앞의 할머니가 떠날 수 있게 돕는다"), Story->IsGateSceneDone() });
	if (Story->HasKeeperRunIn())
	{
		Objectives.Add({ LOCTEXT("GoalKeeper", "창고에 뛰어든 창고지기를 데리고 나온다"), Story->IsKeeperSceneDone() });
	}
	Objectives.Add({ FollowingCount > 0
		? FText::Format(LOCTEXT("GoalNeighborFollowing", "이웃을 큰길까지 데리고 나간다 {0}/{1} (따라오는 사람 {2})"), OutCount, NeighborCount, FollowingCount)
		: FText::Format(LOCTEXT("GoalNeighbor", "이웃을 큰길까지 데리고 나간다 {0}/{1}"), OutCount, NeighborCount), OutCount + LostCount == NeighborCount });
	Objectives.Add({ FText::Format(LOCTEXT("GoalPaper", "붉은 끈으로 묶인 글을 줍는다 {0}/{1}"), PaperCount, Papers.Num()), PaperCount == Papers.Num() });
	Objectives.Add({ LOCTEXT("GoalLeave", "큰길로 나가는 문으로 간다"), bFinished });
	Widget->SetObjectives(Objectives);
}

int32 ARescueMissionActor::CountNeighbors(ENeighborState State) const
{
	int32 Count = 0;
	for (const FNeighbor& Neighbor : Neighbors)
	{
		Count += Neighbor.State == State ? 1 : 0;
	}
	return Count;
}

APlayerController* ARescueMissionActor::GetController() const
{
	return IsValid(Character) ? Cast<APlayerController>(Character->GetController()) : nullptr;
}

UStorySoundSubsystem* ARescueMissionActor::GetSounds() const
{
	return GetWorld()->GetSubsystem<UStorySoundSubsystem>();
}

#undef LOCTEXT_NAMESPACE
