#include "Yeori/YeoriNoonActor.h"
#include "Engine/World.h"
#include "GoryeoProjectCharacter.h"
#include "Rescue/RescueWidget.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "World/StoryPlaceActor.h"
#include "Yeori/FieldPeopleActor.h"
#include "Yeori/GallopActor.h"
#include "Yeori/YeoriStory.h"

#define LOCTEXT_NAMESPACE "YeoriNoon"

namespace YeoriNoonSettings
{
	constexpr float LowEnough = 0.6f;
	/** 이만큼 풀어 주면 숲으로 갈 수 있다. 나머지는 플레이어에게 달렸다. */
	constexpr int32 EnoughFreed = 4;

	constexpr double PersonReach = 160.0;
	constexpr float SecondsToCut = 1.8f;
	constexpr float SawSeconds = 0.62f;

	constexpr float RideSpeed = 820.0f;
	constexpr float ShortestSweepWait = 15.0f;
	constexpr float LongestSweepWait = 22.0f;
	/** 땅이 울리기 시작한 뒤 말이 닿을 때까지 대략 이만큼 걸린다. */
	constexpr float WarningSeconds = 5.0f;
	/** 이보다 가까이 말이 지나가는데 서 있으면 부딪혀 넘어진다. */
	constexpr float KnockDistance = 430.0f;
	/** 말이 이보다 멀리 지나가면 엎드리지 않아도 된다. */
	constexpr double SweepNoticeDistance = 1100.0;

	constexpr double EdgeReach = 520.0;
}

FText AYeoriNoonActor::GetSceneTitle() const
{
	return YeoriStory::GetTitle(EYeoriStage::Noon);
}

FText AYeoriNoonActor::GetSpeakerName(const FString& SpeakerId) const
{
	return YeoriStory::GetSpeakerName(SpeakerId, SceneListener->GetKnowledge());
}

FVector AYeoriNoonActor::FindMouth(const FString& SpeakerId) const
{
	if (!People)
	{
		return Super::FindMouth(SpeakerId);
	}
	// 이름 없는 사람은 둘씩 있으므로 방금 줄을 끊어 준 사람을 먼저 찾는다.
	const int32 Index = People->FindSpeaker(SpeakerId);
	const bool bNameless = SpeakerId == TEXT("Man") || SpeakerId == TEXT("Youth") || SpeakerId == TEXT("Woman") || SpeakerId == TEXT("Old");
	return People->GetMouth(bNameless && LastFreedPerson != INDEX_NONE ? LastFreedPerson : Index);
}

void AYeoriNoonActor::SetUpScene()
{
	const FVector PlaceLocation = ScenePlace->GetActorLocation();
	EdgeLocation = FindMarkLocation(TEXT("Edge"));
	PlacePlayer(FindMarkLocation(TEXT("Player")), FRotator(0.0, -62.0, 0.0));

	People = GetWorld()->SpawnActor<AFieldPeopleActor>(PlaceLocation, FRotator::ZeroRotator);
	Riders = GetWorld()->SpawnActor<AGallopActor>(PlaceLocation, FRotator::ZeroRotator);
	if (!People || !Riders)
	{
		return;
	}
	AddPeople();
	AddRiders();
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		// 언덕 너머의 싸움 소리가 들판까지 들려온다.
		FPlaceSounds BattleSounds;
		BattleSounds.WindFile = TEXT("Places/Far_Battle.wav");
		Sounds->StartPlace(BattleSounds);
	}

	QueueLine(YeoriStory::GetLine(TEXT("Handol_Field_1")));
	QueueLine(YeoriStory::GetLine(TEXT("Bau_Field_1")));
	RefreshObjectives();
}

void AYeoriNoonActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (AActor* Helper : { static_cast<AActor*>(People.Get()), static_cast<AActor*>(Riders.Get()) })
	{
		if (IsValid(Helper))
		{
			Helper->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AYeoriNoonActor::AddPeople()
{
	const FVector Start = FindMarkLocation(TEXT("Player"));
	HandolIndex = People->AddPerson(TEXT("Handol"), Start + FVector(120.0, 95.0, 0.0), -70.0f, false);
	BauIndex = People->AddPerson(TEXT("Bau"), Start + FVector(-60.0, 130.0, 0.0), -60.0f, false);
	GopdanIndex = People->AddPerson(TEXT("Gopdan"), Start + FVector(-190.0, 60.0, 0.0), -50.0f, false);
	const int32 SoliIndex = People->AddPerson(TEXT("SoliSit"), Start, 0.0f, true);
	People->Carry(BauIndex, SoliIndex);
	GuideIndex = People->AddPerson(TEXT("Kkeutsoe"), FindMarkLocation(TEXT("Guide")), -95.0f, true);
	for (const int32 FreedIndex : { HandolIndex, BauIndex, GopdanIndex, SoliIndex })
	{
		People->FreeHands(FreedIndex);
	}

	struct FPlacedBound
	{
		const TCHAR* PersonId;
		const TCHAR* LineName;
		const TCHAR* RefusalName;
	};
	const FPlacedBound PlacedBound[] =
	{
		{ TEXT("March_Woman"), TEXT("Woman_Free_1"), nullptr },
		{ TEXT("March_Man"), TEXT("Man_Free_1"), nullptr },
		{ TEXT("March_Youth"), TEXT("Youth_Free_1"), nullptr },
		{ TEXT("March_Old"), TEXT("Old_Free_2"), TEXT("Old_Free_1") },
		{ TEXT("March_Youth"), TEXT("Youth_Far_1"), nullptr },
		{ TEXT("March_Man"), TEXT("Man_Far_1"), nullptr },
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(PlacedBound); ++Index)
	{
		FTransform Mark;
		ScenePlace->FindMark(FString::Printf(TEXT("Tied_%d"), Index), Mark);
		FBound& Person = Bound.AddDefaulted_GetRef();
		Person.PersonIndex = People->AddPerson(PlacedBound[Index].PersonId, Mark.GetLocation(), static_cast<float>(Mark.Rotator().Yaw), false);
		Person.LineName = PlacedBound[Index].LineName;
		Person.RefusalName = PlacedBound[Index].RefusalName;
	}
	People->Tie(Bound[0].PersonIndex, Bound[1].PersonIndex);
	People->Tie(Bound[2].PersonIndex, Bound[3].PersonIndex);

	// 바우와 곱단은 아이를 데리고 먼저 간다.
	SendToForest(BauIndex, 250.0f);
	SendToForest(GopdanIndex, 240.0f);

	// 길 쪽으로 달려가는 고려의 군사들
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FVector From = Start + FVector(-1500.0 - Index * 170.0, -720.0 + Index * 90.0, 0.0);
		const int32 Soldier = People->AddPerson(TEXT("Walk_Guard"), From, 0.0f, true, TEXT("Soldier"));
		People->Go(Soldier, { From + FVector(2700.0 + Index * 330.0, -260.0, 0.0) }, 300.0f, false);
	}
}

void AYeoriNoonActor::AddRiders()
{
	// 먼 곳에서 고려와 거란의 말 탄 군사들이 맞붙는다.
	for (int32 ClashIndex = 0; ClashIndex < 3; ++ClashIndex)
	{
		const FVector Center = FindMarkLocation(FString::Printf(TEXT("Clash_%d"), ClashIndex));
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const bool bGoryeo = Index % 2 == 0;
			const FString RiderId = bGoryeo ? TEXT("Walk_Rider") : Index % 4 == 1 ? TEXT("March_Rider") : TEXT("March_Rider2");
			const int32 Rider = Riders->AddRider(RiderId, Center, 0.0f);
			Riders->Clash(Rider, Center + FVector(Index * 70.0 - 140.0, Index * 45.0, 0.0), 300.0f + Index * 85.0f, 1.3f * Index + ClashIndex, bGoryeo);
		}
	}
	const FVector Hidden = FindMarkLocation(TEXT("Sweep_0a"));
	for (const TCHAR* RiderId : { TEXT("March_Rider"), TEXT("March_Rider2"), TEXT("March_Rider"), TEXT("March_Rider2") })
	{
		SweepRiders.Add(Riders->AddRider(RiderId, Hidden, 180.0f));
	}
}

void AYeoriNoonActor::UpdateScene(float DeltaTime)
{
	if (!People || !Riders)
	{
		return;
	}
	if (IsSceneOver())
	{
		return;
	}

	UpdateSweep(DeltaTime);
	if (CountFree() >= YeoriNoonSettings::EnoughFreed && !bGathered)
	{
		GatherAtForest();
	}
	const bool bAtEdge = bGathered && FVector::Dist2D(GetPlayerFeet(), EdgeLocation) < YeoriNoonSettings::EdgeReach;
	if (bAtEdge)
	{
		UpdateForestEdge(DeltaTime);
	}
	else
	{
		UpdateCutting(DeltaTime);
	}
}

void AYeoriNoonActor::UpdateSweep(float DeltaTime)
{
	using namespace YeoriNoonSettings;

	const FVector Feet = GetPlayerFeet();
	if (!Riders->IsAnyoneRiding())
	{
		People->SetDucking(false);
		SweepTimeLeft -= DeltaTime;
		// 숲 앞에 모인 뒤에는 더 쫓아오지 않는다.
		if (SweepTimeLeft > 0.0f || bTrustTold)
		{
			return;
		}
		SweepTimeLeft = FMath::FRandRange(ShortestSweepWait, LongestSweepWait);
		bWarned = false;
		bKnockedThisSweep = false;

		// 플레이어에게 가까운 길을 골라 지나가되, 같은 길로 두 번 잇달아 오지 않는다.
		int32 ChosenLane = 0;
		double NearestDistance = 1000000.0;
		for (int32 Lane = 0; Lane < 3; ++Lane)
		{
			const double Distance = FMath::Abs(FindMarkLocation(FString::Printf(TEXT("Sweep_%da"), Lane)).Y - Feet.Y) + (Lane == NextSweep ? 0.0 : 600.0);
			if (Distance < NearestDistance)
			{
				NearestDistance = Distance;
				ChosenLane = Lane;
			}
		}
		NextSweep = (ChosenLane + 1) % 3;
		const FVector From = FindMarkLocation(FString::Printf(TEXT("Sweep_%da"), ChosenLane));
		const FVector To = FindMarkLocation(FString::Printf(TEXT("Sweep_%db"), ChosenLane));
		for (int32 Index = 0; Index < SweepRiders.Num(); ++Index)
		{
			const FVector Side(0.0, (Index % 2 == 0 ? -1.0 : 1.0) * 85.0, 0.0);
			Riders->Ride(SweepRiders[Index], From + Side, To + Side, RideSpeed + Index * 12.0f, Index * 0.42f);
		}
		return;
	}

	const float SecondsUntil = Riders->GetSecondsUntil(Feet);
	const float Nearest = Riders->GetNearestDistance(Feet);
	if (!bWarned && SecondsUntil < WarningSeconds)
	{
		bWarned = true;
		if (UStorySoundSubsystem* Sounds = GetSounds())
		{
			Sounds->PlayEffect(TEXT("Gallop"), 1.3f);
		}
		if (!bHorseExplained)
		{
			bHorseExplained = true;
			SayNow(YeoriStory::GetLine(TEXT("Handol_Horse_1")));
		}
	}
	const bool bPassing = bWarned && (SecondsUntil < WarningSeconds || Nearest < SweepNoticeDistance);
	People->SetDucking(bPassing);
	if (bPassing && GetLowAmount() < LowEnough && !IsHoldingKey())
	{
		ShowPrompt(LOCTEXT("LieDown", "[C] 눈 속에 엎드린다 · 말이 달려온다"));
	}
	if (Nearest < KnockDistance && GetLowAmount() < LowEnough && !bKnockedThisSweep)
	{
		KnockDown();
	}
}

void AYeoriNoonActor::KnockDown()
{
	bKnockedThisSweep = true;
	DarkenView(1.0f, 2.4f);
	ForceLow(3.4f);
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		Sounds->PlayEffect(TEXT("Knock"), 1.0f);
	}
	QueueLine(YeoriStory::GetLine(TEXT("Handol_Horse_2")));
}

int32 AYeoriNoonActor::CountFree() const
{
	int32 FreeCount = 0;
	for (const FBound& Person : Bound)
	{
		FreeCount += Person.bFree ? 1 : 0;
	}
	return FreeCount;
}

void AYeoriNoonActor::UpdateCutting(float DeltaTime)
{
	using namespace YeoriNoonSettings;

	FBound* Nearest = nullptr;
	double NearestDistance = PersonReach;
	for (FBound& Person : Bound)
	{
		const FVector Place = People->GetPlace(Person.PersonIndex);
		const double Distance = FVector::Dist2D(GetPlayerFeet(), Place);
		if (!Person.bFree && Distance < NearestDistance && IsLookingAt(Place + FVector(0.0, 0.0, 60.0), 330.0, 0.55))
		{
			Nearest = &Person;
			NearestDistance = Distance;
		}
	}
	if (!Nearest)
	{
		if (!bWarned || !Riders->IsAnyoneRiding())
		{
			ShowPrompt(FText::GetEmpty());
		}
		return;
	}

	const bool bWillRefuse = Nearest->RefusalName && !Nearest->bRefused;
	const FText Prompt = bWillRefuse ? LOCTEXT("Approach", "[E] 줄을 잡는다")
		: Nearest->bRefused ? LOCTEXT("CutAnyway", "[E] 꾹 눌러 그래도 줄을 끊는다")
		: LOCTEXT("Cut", "[E] 꾹 눌러 줄을 끊는다");
	if (!HoldKey(Prompt, bWillRefuse ? 0.4f : SecondsToCut, DeltaTime))
	{
		SawTimeLeft -= DeltaTime;
		if (IsHoldingKey() && !bWillRefuse && SawTimeLeft <= 0.0f)
		{
			SawTimeLeft = SawSeconds;
			PlaySoundAt(FMath::RandBool() ? TEXT("Rope_Saw_1") : TEXT("Rope_Saw_2"), GetPlayerFeet(), 0.8f);
		}
		return;
	}

	LastFreedPerson = Nearest->PersonIndex;
	People->FaceToward(Nearest->PersonIndex, GetPlayerFeet());
	if (bWillRefuse)
	{
		Nearest->bRefused = true;
		SayNow(YeoriStory::GetLine(Nearest->RefusalName));
		return;
	}
	Nearest->bFree = true;
	PlaySoundAt(TEXT("Rope_Snap"), People->GetPlace(Nearest->PersonIndex), 1.1f);
	People->Untie(Nearest->PersonIndex);
	SayNow(YeoriStory::GetLine(Nearest->LineName));
	SendToForest(Nearest->PersonIndex, Nearest->RefusalName ? 185.0f : 255.0f);
	if (CountFree() >= 2 && !bSoldiersSpoke)
	{
		bSoldiersSpoke = true;
		QueueLine(YeoriStory::GetLine(TEXT("Soldier_Noon_1")));
	}
	if (CountFree() >= Bound.Num())
	{
		Learn(TEXT("Yeori.AllFreed"));
	}
	RefreshObjectives();
}

void AYeoriNoonActor::SendToForest(int32 PersonIndex, float Speed) const
{
	// 지금 있는 곳보다 숲에 가까운 자리부터 따라간다.
	const FVector Place = People->GetPlace(PersonIndex);
	TArray<FVector> Path;
	FTransform Mark;
	for (int32 Index = 0; ScenePlace->FindMark(FString::Printf(TEXT("Flee_%d"), Index), Mark); ++Index)
	{
		if (Mark.GetLocation().Y > Place.Y + 250.0)
		{
			Path.Add(Mark.GetLocation() + FVector((PersonIndex % 5 - 2) * 46.0, 0.0, 0.0));
		}
	}
	People->Go(PersonIndex, Path, Speed, true);
}

void AYeoriNoonActor::GatherAtForest()
{
	bGathered = true;
	// 숲 앞에서 플레이어를 기다린다.
	People->SetHidden(BauIndex, false);
	People->SetPlace(BauIndex, EdgeLocation + FVector(170.0, -70.0, 0.0), -100.0f);
	People->SetHidden(GopdanIndex, false);
	People->SetPlace(GopdanIndex, EdgeLocation + FVector(95.0, 40.0, 0.0), -95.0f);
	People->Go(HandolIndex, { FindMarkLocation(TEXT("Flee_2")), FindMarkLocation(TEXT("Flee_3")), EdgeLocation + FVector(-150.0, -150.0, 0.0) }, 300.0f, false);
	RefreshObjectives();
}

void AYeoriNoonActor::UpdateForestEdge(float DeltaTime)
{
	if (!bTrustTold)
	{
		bTrustTold = true;
		// 길을 두고 다투는 동안 한돌이 곁에 와 있어야 한다.
		People->SetPlace(HandolIndex, EdgeLocation + FVector(-150.0, -150.0, 0.0), 40.0f);
		People->FaceToward(HandolIndex, People->GetPlace(GuideIndex));
		People->FaceToward(GuideIndex, People->GetPlace(HandolIndex));
		for (const TCHAR* LineName : { TEXT("Handol_Trust_1"), TEXT("Kkeutsoe_Trust_1"), TEXT("Gopdan_Trust_1"), TEXT("Handol_Trust_2"), TEXT("Kkeutsoe_Trust_2") })
		{
			QueueLine(YeoriStory::GetLine(LineName));
		}
		RefreshObjectives();
	}
	if (IsTalking())
	{
		ShowPrompt(FText::GetEmpty());
		return;
	}
	if (HoldKey(LOCTEXT("EnterForest", "[E] 꾹 눌러 발자국을 따라 숲으로 들어간다"), 1.1f, DeltaTime))
	{
		People->Go(GuideIndex, { EdgeLocation + FVector(0.0, 700.0, 0.0) }, 170.0f, true);
		FinishScene();
	}
}

void AYeoriNoonActor::RefreshObjectives()
{
	const int32 FreeCount = CountFree();
	TArray<FRescueObjective> Objectives;
	Objectives.Add({ FText::Format(LOCTEXT("GoalCut", "묶인 사람들의 줄을 끊는다 ({0}/{1})"), FreeCount, Bound.Num()), FreeCount >= Bound.Num() });
	if (FreeCount >= YeoriNoonSettings::EnoughFreed)
	{
		Objectives.Add({ LOCTEXT("GoalForest", "숲 앞에서 기다리는 사람들에게 간다"), bTrustTold });
	}
	SetObjectives(Objectives);

	TArray<FRescueMark> Marks;
	for (int32 Index = 0; Index < Bound.Num(); ++Index)
	{
		if (!Bound[Index].bFree && !bTrustTold)
		{
			Marks.Add({ FName(TEXT("Bound"), Index + 1), LOCTEXT("MarkRope", "줄"), People->GetPlace(Bound[Index].PersonIndex) + FVector(0.0, 0.0, 135.0) });
		}
	}
	if (FreeCount >= YeoriNoonSettings::EnoughFreed && !bTrustTold)
	{
		Marks.Add({ TEXT("Forest"), LOCTEXT("MarkForest", "숲"), EdgeLocation + FVector(0.0, 0.0, 230.0) });
	}
	if (GuideWidget)
	{
		GuideWidget->SetMarks(Marks);
	}
}

#undef LOCTEXT_NAMESPACE
