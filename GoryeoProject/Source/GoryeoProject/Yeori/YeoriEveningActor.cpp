#include "Yeori/YeoriEveningActor.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GoryeoProjectCharacter.h"
#include "Rescue/RescueWidget.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "World/StoryPlaceActor.h"
#include "Yeori/FieldPeopleActor.h"
#include "Yeori/FootprintTrailActor.h"
#include "Yeori/YeoriStory.h"

#define LOCTEXT_NAMESPACE "YeoriEvening"

namespace YeoriEveningSettings
{
	constexpr float LowEnough = 0.6f;
	/** 눈이 깊어 빨리 걷지 못한다. */
	constexpr float SnowWalkSpeed = 215.0f;
	constexpr float SupportWalkSpeed = 135.0f;

	/** 길 위에서 일이 벌어지는 자리 (cm) */
	constexpr float QuietAt = 950.0f;
	constexpr float PatrolAt = 2350.0f;
	constexpr float CountAt = 5300.0f;
	constexpr float RestAt = 9300.0f;
	/** 여기까지 되돌아오면 찾으러 온 것이고, 여기를 지나 앞으로 가면 두고 간 것이다. */
	constexpr float SearchBack = 620.0f;
	constexpr float LeaveAhead = 420.0f;

	/** 끝쇠는 플레이어보다 이만큼 앞에서 걷는다. 눈보라 속에서 겨우 보이는 거리다. */
	constexpr float GuideLead = 760.0f;
	constexpr float GuideSpeed = 245.0f;
	constexpr float FollowSpeed = 235.0f;
	constexpr float SecondsToCoverPrints = 75.0f;

	constexpr float StrayDistance = 400.0f;
	constexpr float StraySecondsToCall = 2.5f;

	constexpr float PatrolSpeed = 125.0f;
	constexpr float SecondsUntilSeen = 1.3f;
	constexpr float StillSpeed = 70.0f;

	constexpr double FoundReach = 230.0;
	constexpr float CallWait = 7.5f;
	constexpr float TorchCandela = 20.0f;
}

FText AYeoriEveningActor::GetSceneTitle() const
{
	return YeoriStory::GetTitle(EYeoriStage::Evening);
}

FText AYeoriEveningActor::GetSpeakerName(const FString& SpeakerId) const
{
	return YeoriStory::GetSpeakerName(SpeakerId, SceneListener->GetKnowledge());
}

FVector AYeoriEveningActor::FindMouth(const FString& SpeakerId) const
{
	const int32 Index = People ? People->FindSpeaker(SpeakerId) : INDEX_NONE;
	return Index != INDEX_NONE ? People->GetMouth(Index) : Super::FindMouth(SpeakerId);
}

FVector AYeoriEveningActor::GetRoadPoint(float Along, float& OutYaw) const
{
	FVector Location;
	FVector Direction;
	Road.FindPoint(FMath::Clamp(Along, 0.0f, Road.GetLength()), Location, Direction);
	OutYaw = static_cast<float>(Direction.Rotation().Yaw);
	return Location;
}

void AYeoriEveningActor::SetUpScene()
{
	Road.Read(*ScenePlace);
	const FVector PlaceLocation = ScenePlace->GetActorLocation();
	People = GetWorld()->SpawnActor<AFieldPeopleActor>(PlaceLocation, FRotator::ZeroRotator);
	Footprints = GetWorld()->SpawnActor<AFootprintTrailActor>(PlaceLocation, FRotator::ZeroRotator);
	if (!People || !Footprints || Road.IsEmpty())
	{
		return;
	}
	Footprints->Begin(*ScenePlace, YeoriEveningSettings::SecondsToCoverPrints);

	float StartYaw = 0.0f;
	PlayerAlong = 700.0f;
	const FVector Start = GetRoadPoint(PlayerAlong, StartYaw);
	PlacePlayer(Start, FRotator(0.0, StartYaw, 0.0));
	LastPlayerFeet = Start;
	SetWalkSpeed(YeoriEveningSettings::SnowWalkSpeed);
	AddPeople();
	AddPatrol();

	QueueLine(YeoriStory::GetLine(TEXT("Kkeutsoe_Snow_1")));
	EnterPhase(EPhase::Walk);
}

void AYeoriEveningActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	TorchLights.Reset();
	for (AActor* Helper : { static_cast<AActor*>(People.Get()), static_cast<AActor*>(Footprints.Get()) })
	{
		if (IsValid(Helper))
		{
			Helper->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AYeoriEveningActor::AddPeople()
{
	float Yaw = 0.0f;
	GuideAlong = PlayerAlong + 420.0f;
	const FVector GuidePlace = GetRoadPoint(GuideAlong, Yaw);
	GuideIndex = People->AddPerson(TEXT("Kkeutsoe"), GuidePlace, Yaw, true);

	auto AddFollower = [this](const TCHAR* PersonId, float Behind)
	{
		FFollower& Follower = Followers.AddDefaulted_GetRef();
		Follower.Behind = Behind;
		Follower.Along = PlayerAlong - Behind;
		float FollowerYaw = 0.0f;
		const FVector Place = GetRoadPoint(Follower.Along, FollowerYaw);
		Follower.PersonIndex = People->AddPerson(PersonId, Place, FollowerYaw, true);
		People->FreeHands(Follower.PersonIndex);
		return Follower.PersonIndex;
	};
	const int32 BauIndex = AddFollower(TEXT("Bau"), 170.0f);
	AddFollower(TEXT("Gopdan"), 285.0f);
	HandolIndex = AddFollower(TEXT("Handol"), 400.0f);
	AddFollower(TEXT("March_Man"), 520.0f);
	AddFollower(TEXT("March_Woman"), 630.0f);
	const int32 SoliIndex = People->AddPerson(TEXT("SoliSit"), GuidePlace, 0.0f, true);
	People->FreeHands(SoliIndex);
	People->Carry(BauIndex, SoliIndex);

	// 맨 뒤에 오던 할머니는 언제 처졌는지 아무도 모른다. 처음부터 뒤에 보이지 않는다.
	FTransform LostMark;
	ScenePlace->FindMark(TEXT("Lost"), LostMark);
	SeatedOldIndex = People->AddPerson(TEXT("DeokgeumSit"), LostMark.GetLocation() - FVector(0.0, 0.0, 16.0), static_cast<float>(LostMark.Rotator().Yaw), true);
	WalkingOldIndex = People->AddPerson(TEXT("Deokgeum"), LostMark.GetLocation(), static_cast<float>(LostMark.Rotator().Yaw), true);
	People->SetHidden(WalkingOldIndex, true);
}

void AYeoriEveningActor::AddPatrol()
{
	const FVector From = FindMarkLocation(TEXT("Torch_a"));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const bool bTorch = Index % 2 == 0;
		const FVector Place = From + FVector(Index * 170.0, (Index % 2) * 110.0 - 55.0, 0.0);
		const int32 PersonIndex = People->AddPerson(bTorch ? TEXT("March_SoldierTorch") : TEXT("March_Soldier"), Place, 180.0f, true);
		People->SetHidden(PersonIndex, true);
		PatrolIndices.Add(PersonIndex);
		if (bTorch)
		{
			TorchHolders.Add(PersonIndex);
		}
	}
	ScoutIndex = People->AddPerson(TEXT("Walk_GuardTorch"), FindMarkLocation(TEXT("Scout_a")), 0.0f, true, TEXT("Soldier"));
	People->SetHidden(ScoutIndex, true);
	TorchHolders.Add(ScoutIndex);

	for (int32 Index = 0; Index < TorchHolders.Num(); ++Index)
	{
		UPointLightComponent* Torch = NewObject<UPointLightComponent>(People);
		Torch->SetMobility(EComponentMobility::Movable);
		Torch->SetupAttachment(People->GetRootComponent());
		Torch->IntensityUnits = ELightUnits::Candelas;
		Torch->Intensity = 0.0f;
		Torch->LightColor = FLinearColor(1.0f, 0.50f, 0.19f).ToFColor(true);
		Torch->AttenuationRadius = 1300.0f;
		Torch->SourceRadius = 6.0f;
		Torch->CastShadows = false;
		Torch->VolumetricScatteringIntensity = 2.5f;
		Torch->RegisterComponent();
		People->AddInstanceComponent(Torch);
		TorchLights.Add(Torch);
	}
}

void AYeoriEveningActor::EnterPhase(EPhase NewPhase)
{
	Phase = NewPhase;
	PhaseSeconds = 0.0f;
	ShowPrompt(FText::GetEmpty());
	RefreshObjectives();
}

void AYeoriEveningActor::RefreshObjectives()
{
	TArray<FRescueObjective> Objectives;
	TArray<FRescueMark> Marks;
	switch (Phase)
	{
	case EPhase::Patrol:
		Objectives.Add({ LOCTEXT("GoalHide", "불빛이 지나갈 때까지 엎드려 기다린다"), false });
		break;
	case EPhase::Count:
		Objectives.Add({ LOCTEXT("GoalBack", "되돌아가 할머니를 찾는다"), false });
		Objectives.Add({ LOCTEXT("GoalAhead", "또는, 끝쇠를 따라 앞으로 간다"), false });
		break;
	case EPhase::Search:
		Objectives.Add({ LOCTEXT("GoalSearch", "덮여 가는 발자국을 거슬러 할머니를 찾는다"), bNameTold });
		break;
	case EPhase::Together:
		Objectives.Add({ LOCTEXT("GoalTogether", "할머니와 함께 사람들에게 돌아간다"), false });
		break;
	case EPhase::WithoutGuide:
		Objectives.Add({ LOCTEXT("GoalRock", "바위가 보일 때까지 곧장 간다"), false });
		break;
	case EPhase::Rest:
		Objectives.Add({ LOCTEXT("GoalRest", "바위 아래에서 숨을 돌린다"), false });
		break;
	default:
		Objectives.Add({ LOCTEXT("GoalPrints", "끝쇠의 발자국을 따라 걷는다"), false });
		break;
	}
	SetObjectives(Objectives);
	if (GuideWidget)
	{
		GuideWidget->SetMarks(Marks);
	}
}

void AYeoriEveningActor::UpdateScene(float DeltaTime)
{
	if (!People || !Footprints || Road.IsEmpty() || IsSceneOver())
	{
		return;
	}
	PhaseSeconds += DeltaTime;
	UpdatePlayerAlong();
	Footprints->Step(0, GetPlayerFeet(), static_cast<float>(ScenePlayer->GetActorRotation().Yaw));

	for (int32 Index = 0; Index < TorchLights.Num(); ++Index)
	{
		// 눈보라에 불꽃이 눕는다.
		const float Time = GetWorld()->GetTimeSeconds() + Index * 7.3f;
		const bool bLit = !People->IsHidden(TorchHolders[Index]);
		TorchLights[Index]->SetWorldLocation(People->GetPlace(TorchHolders[Index]) + FVector(0.0, 0.0, 205.0));
		TorchLights[Index]->SetIntensity(bLit ? YeoriEveningSettings::TorchCandela * (1.0f + 0.5f * FMath::PerlinNoise1D(Time * 7.0f)) : 0.0f);
	}

	if (Phase == EPhase::Rest)
	{
		UpdateRest();
		return;
	}
	UpdateGuide(DeltaTime);
	UpdateFollowers(DeltaTime);
	UpdateStray(DeltaTime);
	switch (Phase)
	{
	case EPhase::Walk:
		if (!bQuietAsked && PlayerAlong > YeoriEveningSettings::QuietAt && !IsTalking())
		{
			bQuietAsked = true;
			QueueLine(YeoriStory::GetLine(TEXT("Kkeutsoe_Snow_2")));
		}
		if (PlayerAlong > YeoriEveningSettings::PatrolAt)
		{
			SayNow(YeoriStory::GetLine(TEXT("Kkeutsoe_Patrol_1")));
			SetEveryoneStanding(false);
			const FVector From = FindMarkLocation(TEXT("Torch_a"));
			const FVector To = FindMarkLocation(TEXT("Torch_b"));
			for (int32 Index = 0; Index < PatrolIndices.Num(); ++Index)
			{
				const FVector Offset(Index * 170.0, (Index % 2) * 110.0 - 55.0, 0.0);
				People->SetHidden(PatrolIndices[Index], false);
				People->Go(PatrolIndices[Index], { FMath::Lerp(From, To, 0.5) + Offset, To + Offset - FVector(900.0, 0.0, 0.0) }, YeoriEveningSettings::PatrolSpeed, true);
			}
			EnterPhase(EPhase::Patrol);
		}
		break;
	case EPhase::Patrol:
		UpdatePatrol(DeltaTime);
		break;
	case EPhase::WalkAgain:
		// 할머니를 찾아 함께 돌아온 뒤에는 다시 세지 않는다.
		if (PlayerAlong > YeoriEveningSettings::CountAt && !bNameTold)
		{
			for (const TCHAR* LineName : { TEXT("Handol_Count_1"), TEXT("Bau_Count_1"), TEXT("Gopdan_Count_1"), TEXT("Kkeutsoe_Count_1") })
			{
				QueueLine(YeoriStory::GetLine(LineName));
			}
			EnterPhase(EPhase::Count);
		}
		break;
	case EPhase::Count:
		UpdateCount();
		break;
	case EPhase::Search:
	case EPhase::Together:
		UpdateSearch(DeltaTime);
		break;
	default:
		break;
	}
	if ((Phase == EPhase::WalkAgain || Phase == EPhase::WithoutGuide) && PlayerAlong > YeoriEveningSettings::RestAt)
	{
		SettleAtRock();
	}
}

void AYeoriEveningActor::UpdatePlayerAlong()
{
	// 지난번 자리의 앞뒤만 살펴 가장 가까운 길 위의 자리를 찾는다.
	const FVector Feet = GetPlayerFeet();
	float BestAlong = PlayerAlong;
	double BestDistance = 1000000.0;
	for (float Along = PlayerAlong - 240.0f; Along <= PlayerAlong + 240.0f; Along += 20.0f)
	{
		float Yaw = 0.0f;
		const double Distance = FVector::Dist2D(GetRoadPoint(Along, Yaw), Feet);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			BestAlong = FMath::Clamp(Along, 0.0f, Road.GetLength());
		}
	}
	PlayerAlong = BestAlong;
	PlayerAside = static_cast<float>(BestDistance);
}

void AYeoriEveningActor::WalkPersonTo(int32 PersonIndex, float& Along, float WantedAlong, float Speed, float DeltaTime)
{
	const float NewAlong = FMath::FInterpConstantTo(Along, WantedAlong, DeltaTime, Speed);
	if (FMath::IsNearlyEqual(NewAlong, Along, 0.01f))
	{
		return;
	}
	float Yaw = 0.0f;
	const bool bBackward = NewAlong < Along;
	const FVector Place = GetRoadPoint(NewAlong, Yaw);
	Along = NewAlong;
	const float Facing = bBackward ? Yaw + 180.0f : Yaw;
	People->Walk(PersonIndex, Place, Facing);
	Footprints->Step(PersonIndex + 1, Place, Facing);
}

void AYeoriEveningActor::UpdateGuide(float DeltaTime)
{
	using namespace YeoriEveningSettings;

	if (Phase == EPhase::Patrol || bGuideAway)
	{
		if (bGuideAway && !People->IsHidden(GuideIndex))
		{
			// 되돌아가는 끝쇠는 곧 눈보라 속으로 사라진다.
			WalkPersonTo(GuideIndex, GuideAlong, 0.0f, GuideSpeed, DeltaTime);
			if (PlayerAlong - GuideAlong > 1700.0f)
			{
				People->SetHidden(GuideIndex, true);
			}
		}
		return;
	}
	if (Phase == EPhase::Count || Phase == EPhase::Search || Phase == EPhase::Together)
	{
		People->FaceToward(GuideIndex, GetPlayerFeet());
		return;
	}
	// 너무 멀어지면 멈춰 서서 기다린다.
	const float WantedAlong = FMath::Clamp(PlayerAlong + GuideLead, GuideAlong, RestAt + 250.0f);
	WalkPersonTo(GuideIndex, GuideAlong, WantedAlong, GuideSpeed, DeltaTime);
}

void AYeoriEveningActor::UpdateFollowers(float DeltaTime)
{
	if (Phase == EPhase::Patrol || Phase == EPhase::Search || Phase == EPhase::Together)
	{
		return;
	}
	for (FFollower& Follower : Followers)
	{
		// 플레이어가 되돌아서도 뒤따르던 사람들은 물러서지 않는다.
		const float WantedAlong = FMath::Max(PlayerAlong - Follower.Behind, Follower.Along);
		WalkPersonTo(Follower.PersonIndex, Follower.Along, WantedAlong, YeoriEveningSettings::FollowSpeed, DeltaTime);
	}
}

void AYeoriEveningActor::UpdateStray(float DeltaTime)
{
	using namespace YeoriEveningSettings;

	StrayCallWait -= DeltaTime;
	const bool bMayStray = Phase == EPhase::Search || Phase == EPhase::Together;
	StraySeconds = PlayerAside > StrayDistance && !bMayStray ? StraySeconds + DeltaTime : 0.0f;
	if (StraySeconds > StraySecondsToCall && StrayCallWait <= 0.0f)
	{
		StrayCallWait = 13.0f;
		SayNow(YeoriStory::GetLine(TEXT("Bau_Lost_1")));
	}
}

void AYeoriEveningActor::SetEveryoneStanding(bool bStanding)
{
	People->SetStanding(GuideIndex, bStanding);
	for (const FFollower& Follower : Followers)
	{
		People->SetStanding(Follower.PersonIndex, bStanding);
	}
}

void AYeoriEveningActor::UpdatePatrol(float DeltaTime)
{
	using namespace YeoriEveningSettings;

	const FVector Feet = GetPlayerFeet();
	const float MoveSpeed = static_cast<float>(FVector::Dist2D(Feet, LastPlayerFeet)) / FMath::Max(DeltaTime, 0.001f);
	LastPlayerFeet = Feet;

	bool bAnyoneLeft = false;
	double NearestDistance = 1000000.0;
	for (const int32 PatrolIndex : PatrolIndices)
	{
		if (People->IsMoving(PatrolIndex))
		{
			bAnyoneLeft = true;
			NearestDistance = FMath::Min(NearestDistance, FVector::Dist2D(Feet, People->GetPlace(PatrolIndex)));
		}
	}
	if (!bAnyoneLeft)
	{
		SetEveryoneStanding(true);
		QueueLine(YeoriStory::GetLine(TEXT("Kkeutsoe_Patrol_2")));
		if (bStoneThrown)
		{
			QueueLine(YeoriStory::GetLine(TEXT("Handol_Patrol_1")));
		}
		EnterPhase(EPhase::WalkAgain);
		return;
	}

	const bool bExposed = GetLowAmount() < LowEnough || MoveSpeed > StillSpeed;
	ShowPrompt(bExposed ? LOCTEXT("StayLow", "[C] 엎드린 채 움직이지 않는다") : FText::GetEmpty());
	if (bExposed && NearestDistance < 1500.0 && PhaseSeconds > 3.0f)
	{
		ExposedSeconds += DeltaTime;
	}
	if (ExposedSeconds > SecondsUntilSeen && !bStoneThrown)
	{
		// 군사들이 이쪽을 돌아보는 순간, 끝쇠가 돌을 던져 눈길을 돌린다.
		bStoneThrown = true;
		ForceLow(6.0f);
		const FVector StonePlace = FindMarkLocation(TEXT("Torch_b")) + FVector(-300.0, -350.0, 0.0);
		PlaySoundAt(TEXT("Stone_Throw"), Feet + (StonePlace - Feet).GetSafeNormal2D() * 900.0, 1.4f);
		for (const int32 PatrolIndex : PatrolIndices)
		{
			People->Go(PatrolIndex, { StonePlace + FVector(PatrolIndex % 3 * 90.0, 0.0, 0.0), StonePlace + FVector(-900.0, -200.0, 0.0) }, PatrolSpeed * 1.7f, true);
		}
		if (GuideWidget)
		{
			GuideWidget->ShowNote(LOCTEXT("StoneTitle", "돌 구르는 소리"), LOCTEXT("StoneBody", "횃불이 이쪽을 향하다가, 골짜기 아래에서 난 소리를 따라 돌아섰다."), 6.0f);
		}
	}
}

void AYeoriEveningActor::UpdateCount()
{
	using namespace YeoriEveningSettings;

	if (PlayerAlong < CountAt - SearchBack)
	{
		CallTimeLeft = 1.0f;
		EnterPhase(EPhase::Search);
		return;
	}
	if (PlayerAlong > CountAt + LeaveAhead)
	{
		// 찾으러 가지 않으면 끝쇠가 말없이 되돌아간다.
		SayNow(YeoriStory::GetLine(TEXT("Kkeutsoe_Back_1")));
		QueueLine(YeoriStory::GetLine(TEXT("Handol_Alone_1")));
		bGuideAway = true;
		EnterPhase(EPhase::WithoutGuide);
	}
}

void AYeoriEveningActor::UpdateSearch(float DeltaTime)
{
	using namespace YeoriEveningSettings;

	if (Phase == EPhase::Together)
	{
		// 한 걸음 뒤에서 부축을 받으며 따라온다.
		const FVector ToPlayer = GetPlayerFeet() - People->GetPlace(WalkingOldIndex);
		if (ToPlayer.Size2D() > 135.0)
		{
			People->Go(WalkingOldIndex, { GetPlayerFeet() - ToPlayer.GetSafeNormal2D() * 105.0 }, SupportWalkSpeed * 1.12f, false);
		}
		Footprints->Step(WalkingOldIndex + 1, People->GetPlace(WalkingOldIndex), static_cast<float>(ToPlayer.Rotation().Yaw));
		if (PlayerAlong > CountAt - 330.0f)
		{
			SayNow(YeoriStory::GetLine(TEXT("Handol_Back_1")));
			// 돌아온 뒤에는 바우 바로 뒤에서 함께 걷는다.
			FFollower& Follower = Followers.AddDefaulted_GetRef();
			Follower.PersonIndex = WalkingOldIndex;
			Follower.Behind = 95.0f;
			Follower.Along = PlayerAlong - 95.0f;
			People->Stop(WalkingOldIndex);
			SetWalkSpeed(SnowWalkSpeed * 0.86f);
			EnterPhase(EPhase::WalkAgain);
		}
		return;
	}

	const FVector LostPlace = People->GetPlace(SeatedOldIndex);
	const double Distance = FVector::Dist2D(GetPlayerFeet(), LostPlace);
	if (!bFoundTold)
	{
		CallTimeLeft -= DeltaTime;
		if (Distance < FoundReach)
		{
			bFoundTold = true;
			SayNow(YeoriStory::GetLine(TEXT("Deokgeum_Found_1")));
		}
		else if (CallTimeLeft <= 0.0f && !IsTalking() && Distance < 1700.0)
		{
			CallTimeLeft = CallWait;
			QueueLine(YeoriStory::GetLine(TEXT("Deokgeum_Call_1")));
		}
		return;
	}
	if (IsTalking() || Distance > FoundReach + 60.0)
	{
		ShowPrompt(FText::GetEmpty());
		return;
	}
	if (!bNameTold)
	{
		if (HoldKey(LOCTEXT("AskName", "[E] 이름을 묻는다"), 0.35f, DeltaTime))
		{
			bNameTold = true;
			Learn(TEXT("Yeori.Deokgeum"));
			QueueLine(YeoriStory::GetLine(TEXT("Deokgeum_Name_1")));
			QueueLine(YeoriStory::GetLine(TEXT("Deokgeum_Name_2")));
			RefreshObjectives();
		}
		return;
	}
	if (HoldKey(LOCTEXT("HelpUp", "[E] 꾹 눌러 덕금을 부축해 일으킨다"), 1.3f, DeltaTime))
	{
		DarkenView(1.0f, 1.4f);
		People->SetHidden(SeatedOldIndex, true);
		People->SetPlace(WalkingOldIndex, GetPlayerFeet() + (LostPlace - GetPlayerFeet()).GetSafeNormal2D() * 95.0, static_cast<float>((GetPlayerFeet() - LostPlace).Rotation().Yaw));
		People->SetHidden(WalkingOldIndex, false);
		SetWalkSpeed(SupportWalkSpeed);
		EnterPhase(EPhase::Together);
	}
}

void AYeoriEveningActor::SettleAtRock()
{
	EnterPhase(EPhase::Rest);
	SetWalkSpeed(150.0f);
	TArray<int32> Resting;
	for (const FFollower& Follower : Followers)
	{
		Resting.Add(Follower.PersonIndex);
	}
	if (!bGuideAway)
	{
		Resting.Add(GuideIndex);
	}
	for (int32 Index = 0; Index < Resting.Num(); ++Index)
	{
		const FVector Seat = FindMarkLocation(FString::Printf(TEXT("Rock_%d"), Index));
		People->Go(Resting[Index], { Seat }, 200.0f, false);
	}
	QueueLine(YeoriStory::GetLine(TEXT("Gopdan_Rock_1")));
}

void AYeoriEveningActor::UpdateRest()
{
	const FVector RockPlace = FindMarkLocation(TEXT("Rock"));
	for (const FFollower& Follower : Followers)
	{
		// 자리에 닿은 사람부터 무릎을 꿇고 앉는다.
		if (!People->IsMoving(Follower.PersonIndex) && FVector::Dist2D(People->GetPlace(Follower.PersonIndex), RockPlace) < 700.0)
		{
			People->SetStanding(Follower.PersonIndex, false);
			People->FaceToward(Follower.PersonIndex, RockPlace - FVector(120.0, 0.0, 0.0));
		}
	}

	if (bGuideAway && !bLateTold)
	{
		// 끝쇠가 할머니를 데리고 눈보라 속에서 나타난다.
		if (PhaseSeconds > 7.0f && !IsTalking())
		{
			bLateTold = true;
			People->SetHidden(SeatedOldIndex, true);
			float Yaw = 0.0f;
			const FVector Arrival = GetRoadPoint(YeoriEveningSettings::RestAt - 1000.0f, Yaw);
			for (const int32 Late : { GuideIndex, WalkingOldIndex })
			{
				const double Side = Late == GuideIndex ? -38.0 : 38.0;
				People->SetPlace(Late, Arrival + FVector(0.0, Side, 0.0), Yaw);
				People->SetHidden(Late, false);
				People->Go(Late, { RockPlace + FVector(-190.0, Side - 40.0, 0.0) }, 150.0f, false);
			}
			PhaseSeconds = 0.0f;
		}
		return;
	}
	if (bGuideAway && PhaseSeconds > 6.0f && PhaseSeconds < 1000.0f)
	{
		PhaseSeconds = 1000.0f;
		QueueLine(YeoriStory::GetLine(TEXT("Kkeutsoe_Late_1")));
		QueueLine(YeoriStory::GetLine(TEXT("Handol_Late_1")));
		return;
	}
	if (bGuideAway && PhaseSeconds < 1000.0f)
	{
		return;
	}

	if (!bScoutCame && PhaseSeconds > 9.0f && !IsTalking())
	{
		bScoutCame = true;
		People->SetHidden(ScoutIndex, false);
		People->Go(ScoutIndex, { FindMarkLocation(TEXT("Scout_b")) }, 190.0f, false);
		return;
	}
	if (bScoutCame && !People->IsMoving(ScoutIndex) && !IsTalking())
	{
		if (!bCountAsked)
		{
			bCountAsked = true;
			QueueLine(YeoriStory::GetLine(TEXT("Soldier_Rock_1")));
			QueueLine(YeoriStory::GetLine(TEXT("Bau_Rock_1")));
			return;
		}
		FinishScene();
	}
}

#undef LOCTEXT_NAMESPACE
