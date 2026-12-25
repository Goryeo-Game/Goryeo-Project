#include "Yeori/YeoriDawnActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GoryeoProjectCharacter.h"
#include "Rescue/RescueWidget.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "World/StoryPlaceActor.h"
#include "Yeori/ArrowRainActor.h"
#include "Yeori/FieldPeopleActor.h"
#include "Yeori/GallopActor.h"
#include "Yeori/YeoriStory.h"

#define LOCTEXT_NAMESPACE "YeoriDawn"

namespace YeoriDawnSettings
{
	/** 줄에 묶여 있을 때 움직일 수 있는 거리 */
	constexpr double RopeReach = 55.0;
	constexpr float LowEnough = 0.6f;

	constexpr float FirstVolleyWarning = 1.3f;
	constexpr float VolleyWarning = 1.7f;
	constexpr float ShortestVolleyWait = 6.0f;
	constexpr float LongestVolleyWait = 8.5f;
	/** 이만큼 사람들을 풀어 주면 화살이 그친다. */
	constexpr int32 FreedToEndArrows = 2;

	constexpr double CoverReach = 190.0;
	constexpr double KnifeReach = 130.0;
	constexpr double PersonReach = 150.0;
	constexpr float SecondsToCutSelf = 2.6f;
	constexpr float SecondsToCut = 1.7f;
	constexpr float SawSeconds = 0.62f;
	constexpr float RideSpeed = 760.0f;
	/** 이만큼 개울 쪽으로 가면 장면이 끝난다. */
	constexpr double FollowDistance = 1150.0;
}

FText AYeoriDawnActor::GetSceneTitle() const
{
	return YeoriStory::GetTitle(EYeoriStage::Dawn);
}

FText AYeoriDawnActor::GetSpeakerName(const FString& SpeakerId) const
{
	return YeoriStory::GetSpeakerName(SpeakerId, SceneListener->GetKnowledge());
}

FVector AYeoriDawnActor::FindMouth(const FString& SpeakerId) const
{
	const int32 Index = People ? People->FindSpeaker(SpeakerId) : INDEX_NONE;
	// 군사의 목소리는 안개 속에서 들려온다.
	return Index != INDEX_NONE ? People->GetMouth(Index) : GetPlayerFeet() + FVector(350.0, 450.0, 170.0);
}

void AYeoriDawnActor::SetUpScene()
{
	StartLocation = FindMarkLocation(TEXT("Player"));
	CoverLocation = FindMarkLocation(TEXT("Cart_Cover"));
	KnifeLocation = FindMarkLocation(TEXT("Knife"));
	PlacePlayer(StartLocation, FRotator::ZeroRotator);

	const FVector PlaceLocation = ScenePlace->GetActorLocation();
	People = GetWorld()->SpawnActor<AFieldPeopleActor>(PlaceLocation, FRotator::ZeroRotator);
	Arrows = GetWorld()->SpawnActor<AArrowRainActor>(PlaceLocation, FRotator::ZeroRotator);
	Riders = GetWorld()->SpawnActor<AGallopActor>(PlaceLocation, FRotator::ZeroRotator);
	if (!People || !Arrows || !Riders)
	{
		return;
	}
	Arrows->Begin(*ScenePlace);
	Arrows->OnFirstHit.BindUObject(this, &AYeoriDawnActor::OnArrowsLanded);
	AddPeople();

	QueueLine(YeoriStory::GetLine(TEXT("Gopdan_Fog_1")));
	QueueLine(YeoriStory::GetLine(TEXT("Handol_Fog_1")));
	QueueLine(YeoriStory::GetLine(TEXT("Soli_Fog_1")));
	EnterPhase(EPhase::Quiet);
}

void AYeoriDawnActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (AActor* Helper : { static_cast<AActor*>(People.Get()), static_cast<AActor*>(Arrows.Get()), static_cast<AActor*>(Riders.Get()) })
	{
		if (IsValid(Helper))
		{
			Helper->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AYeoriDawnActor::AddPeople()
{
	auto Place = [this](double Ahead, double Side) { return StartLocation + FVector(Ahead, Side, 0.0); };

	const int32 Handol = People->AddPerson(TEXT("Handol"), Place(165.0, -6.0), 0.0f, false);
	const int32 Bau = People->AddPerson(TEXT("Bau"), Place(150.0, -128.0), 0.0f, false);
	const int32 Gopdan = People->AddPerson(TEXT("Gopdan"), Place(-128.0, -118.0), 0.0f, false);
	const int32 Soli = People->AddPerson(TEXT("Soli"), Place(-112.0, -16.0), 0.0f, false);
	GuideIndex = People->AddPerson(TEXT("Kkeutsoe"), Place(480.0, 760.0), -120.0f, true);
	People->SetHidden(GuideIndex, true);
	Bound =
	{
		{ Handol, LOCTEXT("CutHandol", "[E] 꾹 눌러 한돌의 줄을 끊는다"), TEXT("Handol_Cut_1") },
		{ Gopdan, LOCTEXT("CutGopdan", "[E] 꾹 눌러 곱단의 줄을 끊는다"), TEXT("Gopdan_Cut_1") },
		{ Soli, LOCTEXT("CutSoli", "[E] 꾹 눌러 솔이의 줄을 끊는다"), TEXT("Soli_Cut_1") },
		{ Bau, LOCTEXT("CutBau", "[E] 꾹 눌러 바우의 줄을 끊는다"), TEXT("Bau_Cut_1") },
	};

	// 앞뒤로 이어진 줄. 안개 속으로 곧 사라진다.
	const int32 LeftFront = People->AddPerson(TEXT("March_Man"), Place(285.0, -120.0), 0.0f, false);
	const int32 LeftBack = People->AddPerson(TEXT("March_Youth"), Place(-262.0, -112.0), 0.0f, false);
	const int32 MiddleFront = People->AddPerson(TEXT("March_Woman"), Place(300.0, 6.0), 0.0f, false);
	const int32 MiddleBack = People->AddPerson(TEXT("March_Old"), Place(-240.0, 4.0), 0.0f, false);
	People->Tie(LeftFront, Bau);
	People->Tie(Bau, Gopdan);
	People->Tie(Gopdan, LeftBack);
	People->Tie(MiddleFront, Handol);
	People->Tie(Handol, INDEX_NONE);
	People->Tie(INDEX_NONE, Soli);
	People->Tie(Soli, MiddleBack);

	GuardIndices.Add(People->AddPerson(TEXT("March_Soldier"), Place(330.0, 190.0), 60.0f, true));
	GuardIndices.Add(People->AddPerson(TEXT("March_Soldier2"), Place(-210.0, -300.0), 100.0f, true));
	GuardIndices.Add(People->AddPerson(TEXT("March_Soldier2"), Place(840.0, 60.0), 40.0f, true));

	// 안개 속에 말없이 서 있는 고려의 군사들
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FVector Location = FindMarkLocation(FString::Printf(TEXT("Fog_%d"), Index));
		const float Yaw = static_cast<float>((StartLocation + FVector(500.0, 0.0, 0.0) - Location).Rotation().Yaw);
		FogRiders.Add(Riders->AddRider(TEXT("Walk_Rider"), Location, Yaw));
	}
	for (const TCHAR* RiderId : { TEXT("March_Rider"), TEXT("March_Rider2"), TEXT("March_Rider") })
	{
		LaneRiders.Add(Riders->AddRider(RiderId, ScenePlace->GetActorLocation() + FVector(6000.0, -300.0, 0.0), 180.0f));
	}
}

void AYeoriDawnActor::EnterPhase(EPhase NewPhase)
{
	Phase = NewPhase;
	PhaseSeconds = 0.0f;
	ShowPrompt(FText::GetEmpty());
	RefreshObjectives();
}

void AYeoriDawnActor::RefreshObjectives()
{
	TArray<FRescueObjective> Objectives;
	TArray<FRescueMark> Marks;
	switch (Phase)
	{
	case EPhase::Quiet:
		Objectives.Add({ LOCTEXT("GoalWait", "소리를 죽이고 기다린다"), false });
		break;
	case EPhase::TakeCover:
		Objectives.Add({ LOCTEXT("GoalCover", "[C] 몸을 낮추고 수레 뒤로 간다"), false });
		Marks.Add({ TEXT("Cart"), LOCTEXT("MarkCart", "수레"), CoverLocation + FVector(0.0, -60.0, 135.0) });
		break;
	case EPhase::ReachKnife:
		Objectives.Add({ LOCTEXT("GoalKnife", "화살이 멎은 사이에 떨어진 칼을 줍는다"), false });
		Marks.Add({ TEXT("Knife"), LOCTEXT("MarkKnife", "칼"), KnifeLocation + FVector(0.0, 0.0, 55.0) });
		break;
	case EPhase::CutSelf:
		Objectives.Add({ LOCTEXT("GoalCutSelf", "손목의 줄을 끊는다"), false });
		break;
	case EPhase::CutOthers:
		Objectives.Add({ FText::Format(LOCTEXT("GoalCutOthers", "함께 묶였던 사람들의 줄을 끊는다 ({0}/{1})"), FreedCount, Bound.Num()), false });
		for (const FBound& Person : Bound)
		{
			if (!Person.bFree)
			{
				Marks.Add({ FName(Person.LineName), LOCTEXT("MarkRope", "줄"), People->GetPlace(Person.PersonIndex) + FVector(0.0, 0.0, 125.0) });
			}
		}
		break;
	case EPhase::Argue:
		Objectives.Add({ LOCTEXT("GoalListen", "사람들과 함께 숨을 곳을 찾는다"), false });
		break;
	case EPhase::Follow:
		Objectives.Add({ LOCTEXT("GoalFollow", "끝쇠를 따라 개울 쪽으로 뛴다"), false });
		Marks.Add({ TEXT("Creek"), LOCTEXT("MarkCreek", "개울"), StartLocation + FVector(560.0, YeoriDawnSettings::FollowDistance + 500.0, 140.0) });
		break;
	}
	SetObjectives(Objectives);
	if (GuideWidget)
	{
		GuideWidget->SetMarks(Marks);
	}
}

void AYeoriDawnActor::UpdateScene(float DeltaTime)
{
	if (!People || !Arrows || !Riders)
	{
		return;
	}
	PhaseSeconds += DeltaTime;
	People->SetPlayerFeet(GetPlayerFeet(), static_cast<float>(ScenePlayer->GetActorRotation().Yaw));
	if (IsSceneOver())
	{
		return;
	}

	UpdateArrows(DeltaTime);
	switch (Phase)
	{
	case EPhase::Quiet:
		UpdateQuiet();
		break;
	case EPhase::TakeCover:
		UpdateCover();
		break;
	case EPhase::ReachKnife:
	case EPhase::CutSelf:
		UpdateKnife(DeltaTime);
		break;
	case EPhase::CutOthers:
		UpdateCutting(DeltaTime);
		break;
	case EPhase::Argue:
		if (!IsTalking())
		{
			EnterPhase(EPhase::Follow);
			// 솔이는 바우의 등에 업혀 간다.
			People->SetHidden(Bound[2].PersonIndex, true);
			CarriedIndex = People->AddPerson(TEXT("SoliSit"), People->GetPlace(Bound[3].PersonIndex), 0.0f, true);
			People->FreeHands(CarriedIndex);
			People->Carry(Bound[3].PersonIndex, CarriedIndex);
			const FVector Creek = StartLocation + FVector(640.0, 2600.0, 0.0);
			People->Go(GuideIndex, { Creek }, 300.0f, true);
			People->Go(Bound[0].PersonIndex, { Creek + FVector(-90.0, 0.0, 0.0) }, 285.0f, true);
			People->Go(Bound[1].PersonIndex, { Creek + FVector(90.0, 0.0, 0.0) }, 275.0f, true);
			People->Go(Bound[3].PersonIndex, { Creek + FVector(10.0, 0.0, 0.0) }, 262.0f, true);
		}
		break;
	case EPhase::Follow:
		if (GetPlayerFeet().Y - StartLocation.Y > YeoriDawnSettings::FollowDistance)
		{
			FinishScene();
		}
		break;
	}
}

void AYeoriDawnActor::UpdateQuiet()
{
	// 묶인 채 눈 위에 무릎을 꿇고 있다.
	ForceLow(0.3f);
	const FVector FromStart = (GetPlayerFeet() - StartLocation) * FVector(1.0, 1.0, 0.0);
	if (FromStart.Size() > YeoriDawnSettings::RopeReach)
	{
		FVector NewLocation = StartLocation + FromStart.GetSafeNormal2D() * YeoriDawnSettings::RopeReach;
		NewLocation.Z = ScenePlayer->GetActorLocation().Z;
		ScenePlayer->SetActorLocation(NewLocation);
	}
	if (!IsTalking() && PhaseSeconds > 3.0f)
	{
		StartAttack();
	}
}

void AYeoriDawnActor::StartAttack()
{
	using namespace YeoriDawnSettings;

	SayNow(YeoriStory::GetLine(TEXT("Handol_Fog_2")));
	QueueLine(YeoriStory::GetLine(TEXT("Bau_Arrow_1")));
	bArrowsFalling = true;
	Arrows->SetSafeSpot(StartLocation, 210.0f);
	Arrows->Shoot(StartLocation + FVector(480.0, 130.0, 0.0), 520.0f, 46, FVector(-0.45, -1.0, 0.0), FirstVolleyWarning);
	VolleyTimeLeft = LongestVolleyWait;
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		Sounds->PlayEffect(TEXT("War_Horn"), 0.9f);
	}
	PlaySoundAt(TEXT("Battle_Cry"), FindMarkLocation(TEXT("Fog_1")), 1.5f);

	// 안개 속의 군사들이 달려 나와 수레 줄을 가로지르고, 지키던 군사들은 흩어진다.
	const FVector LaneStart = FindMarkLocation(TEXT("Lane_0a"));
	const FVector LaneEnd = FindMarkLocation(TEXT("Lane_0b"));
	for (int32 Index = 0; Index < FogRiders.Num(); ++Index)
	{
		const FVector From = FindMarkLocation(FString::Printf(TEXT("Fog_%d"), Index));
		const FVector To = Index % 2 == 0 ? LaneEnd + FVector(0.0, Index * 60.0, 0.0) : LaneStart + FVector(-1500.0, -1100.0 - Index * 90.0, 0.0);
		Riders->Ride(FogRiders[Index], From, To, RideSpeed + Index * 25.0f, 0.9f + Index * 0.35f);
	}
	const FVector Escape = StartLocation + FVector(3600.0, -900.0, 0.0);
	for (const int32 GuardIndex : GuardIndices)
	{
		People->Go(GuardIndex, { Escape }, 330.0f, true);
	}
	EnterPhase(EPhase::TakeCover);
}

void AYeoriDawnActor::UpdateArrows(float DeltaTime)
{
	using namespace YeoriDawnSettings;

	Arrows->SetSafeSpot(GetPlayerFeet(), 115.0f);
	const float SecondsUntilHit = Arrows->GetSecondsUntilHit();
	const bool bComing = SecondsUntilHit > 0.0f;
	if (bComing && GetLowAmount() < LowEnough && Phase != EPhase::Quiet && !IsHoldingKey())
	{
		ShowPrompt(LOCTEXT("ArrowsComing", "[C] 몸을 낮춘다 · 화살이 날아온다"));
	}

	if (!bArrowsFalling || bComing)
	{
		return;
	}
	VolleyTimeLeft -= DeltaTime;
	if (VolleyTimeLeft <= 0.0f)
	{
		VolleyTimeLeft = FMath::FRandRange(ShortestVolleyWait, LongestVolleyWait);
		// 화살은 늘 플레이어 가까이에 떨어지지만 맞히지는 않는다.
		const FVector Center = GetPlayerFeet() + FVector(FMath::FRandRange(-160.0f, 220.0f), FMath::FRandRange(-190.0f, 190.0f), 0.0);
		Arrows->Shoot(Center, 430.0f, 30, FVector(-0.35, -1.0, 0.0), VolleyWarning);
	}
}

void AYeoriDawnActor::OnArrowsLanded()
{
	if (IsSceneOver() || Phase == EPhase::Quiet || (Phase == EPhase::TakeCover && PhaseSeconds < 1.5f))
	{
		return;
	}
	if (GetLowAmount() >= YeoriDawnSettings::LowEnough)
	{
		return;
	}
	// 맞지는 않는다. 바우가 옷자락을 잡아당겨 눈 위로 넘어뜨린다.
	DarkenView(0.85f, 1.5f);
	ForceLow(2.8f);
	if (!bPulledDown || !IsTalking())
	{
		bPulledDown = true;
		SayNow(YeoriStory::GetLine(TEXT("Bau_Arrow_2")));
	}
}

void AYeoriDawnActor::UpdateCover()
{
	const bool bBehindCart = FVector::Dist2D(GetPlayerFeet(), CoverLocation) < YeoriDawnSettings::CoverReach;
	if (bBehindCart && GetLowAmount() > YeoriDawnSettings::LowEnough)
	{
		QueueLine(YeoriStory::GetLine(TEXT("Soli_Knife_1")));
		QueueLine(YeoriStory::GetLine(TEXT("Handol_Knife_1")));
		People->UntiePlayer();
		EnterPhase(EPhase::ReachKnife);
		if (GuideWidget)
		{
			GuideWidget->ShowNote(LOCTEXT("RopeTitle", "풀린 줄"), LOCTEXT("RopeBody", "수레바퀴에 걸린 줄이 화살에 끊어졌다. 손목은 아직 묶여 있다."), 6.0f);
		}
		return;
	}
	if (Arrows->GetSecondsUntilHit() < 0.0f)
	{
		ShowPrompt(GetLowAmount() < 0.2f ? LOCTEXT("LowHint", "[C] 몸을 낮춘다") : FText::GetEmpty());
	}
}

void AYeoriDawnActor::UpdateKnife(float DeltaTime)
{
	using namespace YeoriDawnSettings;

	if (Phase == EPhase::ReachKnife)
	{
		if (FVector::Dist2D(GetPlayerFeet(), KnifeLocation) > KnifeReach)
		{
			if (Arrows->GetSecondsUntilHit() < 0.0f)
			{
				ShowPrompt(FText::GetEmpty());
			}
			return;
		}
		if (HoldKey(LOCTEXT("PickKnife", "[E] 칼을 줍는다"), 0.35f, DeltaTime))
		{
			for (const TCHAR* PartName : { TEXT("knife_blade"), TEXT("knife_grip") })
			{
				if (UStaticMeshComponent* Part = ScenePlace->FindProp(PartName))
				{
					Part->SetVisibility(false);
				}
			}
			PlaySoundAt(TEXT("Snow_2"), KnifeLocation, 1.0f);
			EnterPhase(EPhase::CutSelf);
		}
		return;
	}

	if (HoldKey(LOCTEXT("CutSelf", "[E] 꾹 눌러 손목의 줄을 끊는다"), SecondsToCutSelf, DeltaTime))
	{
		if (UStorySoundSubsystem* Sounds = GetSounds())
		{
			Sounds->PlayEffect(TEXT("Rope_Snap"), 1.0f);
		}
		EnterPhase(EPhase::CutOthers);
		return;
	}
	PlaySawing(DeltaTime);
}

void AYeoriDawnActor::PlaySawing(float DeltaTime)
{
	SawTimeLeft -= DeltaTime;
	if (IsHoldingKey() && SawTimeLeft <= 0.0f)
	{
		SawTimeLeft = YeoriDawnSettings::SawSeconds;
		if (UStorySoundSubsystem* Sounds = GetSounds())
		{
			Sounds->PlayEffect(FString::Printf(TEXT("Rope_Saw_%d"), FMath::RandRange(1, 2)), 0.8f);
		}
	}
}

void AYeoriDawnActor::UpdateCutting(float DeltaTime)
{
	using namespace YeoriDawnSettings;

	RidersTimeLeft -= DeltaTime;
	if (RidersTimeLeft <= 0.0f)
	{
		SendRiders();
	}

	FBound* Nearest = nullptr;
	double NearestDistance = PersonReach;
	for (FBound& Person : Bound)
	{
		const double Distance = FVector::Dist2D(GetPlayerFeet(), People->GetPlace(Person.PersonIndex));
		if (!Person.bFree && Distance < NearestDistance && IsLookingAt(People->GetPlace(Person.PersonIndex) + FVector(0.0, 0.0, 60.0), 320.0, 0.55))
		{
			Nearest = &Person;
			NearestDistance = Distance;
		}
	}
	if (!Nearest)
	{
		if (Arrows->GetSecondsUntilHit() < 0.0f)
		{
			ShowPrompt(FText::GetEmpty());
		}
		return;
	}
	if (!HoldKey(Nearest->Prompt, SecondsToCut, DeltaTime))
	{
		PlaySawing(DeltaTime);
		return;
	}

	PlaySoundAt(TEXT("Rope_Snap"), People->GetPlace(Nearest->PersonIndex), 1.1f);
	Nearest->bFree = true;
	++FreedCount;
	People->Untie(Nearest->PersonIndex);
	People->FaceToward(Nearest->PersonIndex, GetPlayerFeet());
	QueueLine(YeoriStory::GetLine(Nearest->LineName));
	if (FreedCount >= FreedToEndArrows)
	{
		bArrowsFalling = false;
	}
	if (FreedCount >= FreedToEndArrows && !bSoldiersCame)
	{
		// 수레 줄을 따라 고려의 군사들이 뛰어 지나간다.
		bSoldiersCame = true;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const FVector From = StartLocation + FVector(-900.0 - Index * 190.0, 330.0 + Index * 80.0, 0.0);
			const int32 Soldier = People->AddPerson(TEXT("Walk_Guard"), From, 0.0f, true, TEXT("Soldier"));
			People->Go(Soldier, { From + FVector(3800.0, 60.0, 0.0) }, 330.0f, true);
		}
		QueueLine(YeoriStory::GetLine(TEXT("Soldier_Dawn_1")));
	}
	RefreshObjectives();

	if (FreedCount >= Bound.Num())
	{
		for (const FBound& Person : Bound)
		{
			People->SetStanding(Person.PersonIndex, true);
			People->FaceToward(Person.PersonIndex, StartLocation + FVector(480.0, 760.0, 0.0));
		}
		People->SetHidden(GuideIndex, false);
		People->Go(GuideIndex, { StartLocation + FVector(210.0, 250.0, 0.0) }, 190.0f, false);
		QueueLine(YeoriStory::GetLine(TEXT("Kkeutsoe_Way_1")));
		QueueLine(YeoriStory::GetLine(TEXT("Handol_Way_1")));
		QueueLine(YeoriStory::GetLine(TEXT("Kkeutsoe_Way_2")));
		QueueLine(YeoriStory::GetLine(TEXT("Kkeutsoe_Way_3")));
		EnterPhase(EPhase::Argue);
	}
}

void AYeoriDawnActor::SendRiders()
{
	RidersTimeLeft = FMath::FRandRange(11.0f, 16.0f);
	if (LaneRiders.IsEmpty())
	{
		return;
	}
	// 묶인 사람들이 있는 길 위로는 달리지 않는다.
	const int32 Lane = NextLane % 2 == 0 ? 2 : 1;
	++NextLane;
	const FVector From = FindMarkLocation(FString::Printf(TEXT("Lane_%da"), Lane));
	const FVector To = FindMarkLocation(FString::Printf(TEXT("Lane_%db"), Lane));
	const FVector Side = Lane == 1 ? FVector(0.0, -390.0, 0.0) : FVector::ZeroVector;
	for (int32 Index = 0; Index < LaneRiders.Num(); ++Index)
	{
		Riders->Ride(LaneRiders[Index], From + Side, To + Side, YeoriDawnSettings::RideSpeed + Index * 30.0f, 1.0f + Index * 0.45f);
	}
	PlaySoundAt(TEXT("Gallop"), GetPlayerFeet() + (Lane == 1 ? FVector(0.0, -420.0, 0.0) : FVector(0.0, 700.0, 0.0)), 1.2f);
}

#undef LOCTEXT_NAMESPACE
