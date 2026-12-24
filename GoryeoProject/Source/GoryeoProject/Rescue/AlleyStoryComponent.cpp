#include "Rescue/AlleyStoryComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "Rescue/RescueWidget.h"
#include "Sound/StorySoundSubsystem.h"
#include "Testimony/TestimonyListenerComponent.h"
#include "World/StoryPersonActor.h"
#include "World/StoryPlaceActor.h"

#define LOCTEXT_NAMESPACE "AlleyStory"

namespace AlleyStorySettings
{
	const TCHAR* const GrandmotherId = TEXT("OpenGateGrandmother");
	const TCHAR* const ChildId = TEXT("ChildLearningLetters");
	const TCHAR* const KeeperId = TEXT("GranaryKeeper");

	constexpr double ChildSpeaksDistance = 560.0;
	/** 창고지기가 플레이어를 보고 뛰어드는 거리. 두 번째 들보를 치우고 넘어온 자리다. */
	constexpr double KeeperRunsDistance = 540.0;
	constexpr double KeeperHeardDistance = 1100.0;
	constexpr double EyeHeight = 155.0;

	constexpr float SecondsPerLetter = 0.19f;
	/** 길이 막혀 걷지 못하더라도 장면이 멈추지 않게 한다. */
	constexpr float LongestMoveSeconds = 9.0f;
	constexpr float ShortestLineSeconds = 2.2f;

	constexpr float ElderWalkSpeed = 135.0f;
	constexpr float ChildWalkSpeed = 215.0f;
	constexpr float KeeperRunSpeed = 330.0f;
}

UAlleyStoryComponent::UAlleyStoryComponent()
{
	// 구조 미션이 차례를 맞춰 불러 준다.
	PrimaryComponentTick.bCanEverTick = false;
}

void UAlleyStoryComponent::Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, UTestimonyListenerComponent* NewListener, URescueWidget* NewWidget)
{
	StoryPlace = NewPlace;
	StoryPlayer = NewCharacter;
	StoryListener = NewListener;
	StoryWidget = NewWidget;
	if (!StoryPlace)
	{
		return;
	}

	Lines = GaegyeongRescue::GetStoryLines();
	Grandmother = StoryPlace->FindPerson(AlleyStorySettings::GrandmotherId);
	Child = StoryPlace->FindPerson(AlleyStorySettings::ChildId);
	Keeper = StoryPlace->FindPerson(AlleyStorySettings::KeeperId);
	if (!Grandmother || !Child)
	{
		// 사람 파일이 없으면 그 장면 없이도 골목을 빠져나갈 수 있어야 한다.
		UE_LOG(LogGoryeoProject, Warning, TEXT("No people for the gate scene"));
		GateState = EGateState::Done;
	}
	if (!Keeper)
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No person for the granary scene"));
		KeeperState = EKeeperState::Done;
	}

	// 대문의 글과 손바닥은 쓰기 전까지 보이지 않는다.
	for (const TCHAR* GateLine : { TEXT("son"), TEXT("child"), TEXT("south"), TEXT("open"), TEXT("lamp") })
	{
		int32 LetterIndex = 0;
		while (UStaticMeshComponent* Letter = StoryPlace->FindProp(FString::Printf(TEXT("gate_%s_%d"), GateLine, LetterIndex)))
		{
			Letter->SetVisibility(false);
			++LetterIndex;
		}
	}
	if (UStaticMeshComponent* Hand = StoryPlace->FindProp(TEXT("gate_hand")))
	{
		Hand->SetVisibility(false);
	}
}

void UAlleyStoryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Beats.Reset();
	OnSceneDone.Reset();
	HoldPlayer(false);
	Super::EndPlay(EndPlayReason);
}

void UAlleyStoryComponent::UpdateStory(float DeltaTime, bool bCanStart, bool bQuiet)
{
	if (!IsValid(StoryPlace) || !IsValid(StoryPlayer) || !StoryWidget)
	{
		return;
	}

	LineTimeLeft = FMath::Max(LineTimeLeft - DeltaTime, 0.0f);
	UpdateScene(DeltaTime);
	UpdateView(DeltaTime);

	const bool bMayStart = bCanStart && !bHoldingTime;
	const bool bMaySpeak = bMayStart && bQuiet && !IsTalking();
	UpdateGate(bMaySpeak);
	UpdateKeeper(DeltaTime, bMayStart, bMaySpeak);
	UpdateChild(DeltaTime);
}

void UAlleyStoryComponent::PlayScene(TArray<FBeat>&& NewBeats, TFunction<void()>&& NewOnSceneDone)
{
	Beats = MoveTemp(NewBeats);
	OnSceneDone = MoveTemp(NewOnSceneDone);
	BeatIndex = 0;
	bBeatStarted = false;
}

void UAlleyStoryComponent::UpdateScene(float DeltaTime)
{
	if (!Beats.IsValidIndex(BeatIndex))
	{
		return;
	}

	FBeat& Beat = Beats[BeatIndex];
	if (!bBeatStarted)
	{
		bBeatStarted = true;
		BeatSeconds = 0.0f;
		if (Beat.OnStart)
		{
			Beat.OnStart();
		}
		BeatLength = Beat.LineId.IsNone() ? Beat.Seconds : Say(Beat.LineId);
	}

	BeatSeconds += DeltaTime;
	const bool bMoved = !Beat.Move || Beat.Move(DeltaTime) || BeatSeconds > AlleyStorySettings::LongestMoveSeconds;
	if (!bMoved || BeatSeconds < BeatLength)
	{
		return;
	}

	bBeatStarted = false;
	++BeatIndex;
	if (BeatIndex >= Beats.Num())
	{
		Beats.Reset();
		BeatIndex = 0;
		// 마무리에서 다음 장면을 시작할 수 있으므로 먼저 비워 둔다.
		const TFunction<void()> Finish = MoveTemp(OnSceneDone);
		OnSceneDone.Reset();
		if (Finish)
		{
			Finish();
		}
	}
}

bool UAlleyStoryComponent::CanSkipLine() const
{
	constexpr float ShortestSeconds = 0.5f;
	return Beats.IsValidIndex(BeatIndex) && !Beats[BeatIndex].LineId.IsNone() && bBeatStarted && BeatSeconds > ShortestSeconds && BeatSeconds < BeatLength;
}

void UAlleyStoryComponent::SkipLine()
{
	if (!CanSkipLine())
	{
		return;
	}

	BeatLength = 0.0f;
	LineTimeLeft = 0.0f;
	StoryWidget->HideSpeech();
	if (UStorySoundSubsystem* Sounds = GetSounds())
	{
		Sounds->StopVoice();
	}
}

float UAlleyStoryComponent::Say(FName LineId, const FText& ShownName)
{
	const FStoryLine* Line = Lines.Find(LineId);
	if (!Line)
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No story line %s"), *LineId.ToString());
		return 0.0f;
	}

	float Seconds = FMath::Max(AlleyStorySettings::ShortestLineSeconds, Line->Text.ToString().Len() * 0.17f);
	const FString VoiceName = LineId.ToString();
	FString SpeakerId;
	VoiceName.Split(TEXT("_"), &SpeakerId, nullptr);
	// 플레이어의 말에는 목소리가 없다.
	const AStoryPersonActor* Speaker = StoryPlace->FindPerson(SpeakerId);
	UStorySoundSubsystem* Sounds = GetSounds();
	if (Speaker && Sounds && Sounds->PlayVoiceLine(VoiceName, Speaker->GetMouthLocation()))
	{
		Seconds = FMath::Max(Seconds, Sounds->GetVoiceSeconds() + 0.35f);
	}
	StoryWidget->ShowSpeech(ShownName.IsEmpty() ? Line->SpeakerName : ShownName, Line->Text, Seconds + 0.3f);
	LineTimeLeft = Seconds;
	return Seconds;
}

void UAlleyStoryComponent::UpdateGate(bool bQuiet)
{
	if (GateState == EGateState::Waiting && !bChildSpoke && bQuiet && FVector::Dist2D(GetPlayerLocation(), Child->GetActorLocation()) < AlleyStorySettings::ChildSpeaksDistance)
	{
		bChildSpoke = true;
		Say(TEXT("ChildLearningLetters_Lost_1"));
	}
}

void UAlleyStoryComponent::StartGateTalk()
{
	GateState = EGateState::Talking;
	HoldPlayer(true);
	LookToward(Grandmother->GetMouthLocation(), 1.2f);

	TArray<FBeat> Scene;
	{
		FBeat& Refuse = Scene.AddDefaulted_GetRef();
		Refuse.LineId = TEXT("OpenGateGrandmother_Refuse_1");
		Refuse.Move = Face(Grandmother, GetPlayerLocation());
	}
	Scene.AddDefaulted_GetRef().LineId = TEXT("Me_Write_1");
	{
		// 좁은 문 안쪽으로 들어서는 동안 화면을 잠깐 가린다.
		FBeat& Close = Scene.AddDefaulted_GetRef();
		Close.Seconds = 0.5f;
		Close.OnStart = [this]() { FadeView(true, 0.4f); };
	}
	{
		FBeat& Step = Scene.AddDefaulted_GetRef();
		Step.Seconds = 0.5f;
		Step.OnStart = [this]()
		{
			const FVector Spot = GetMark(TEXT("Gate_View"));
			const FVector Door = GetMark(TEXT("Gate_Door"));
			StoryPlayer->SetActorLocation(FVector(Spot.X, Spot.Y, StoryPlayer->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
			ViewTimeLeft = 0.0f;
			if (APlayerController* Controller = GetPlayerController())
			{
				Controller->SetControlRotation((Door - FVector(Spot.X, Spot.Y, Spot.Z + AlleyStorySettings::EyeHeight)).Rotation());
			}
			FadeView(false, 0.6f);
		};
	}
	PlayScene(MoveTemp(Scene), [this]() { StartWriting(); });
}

void UAlleyStoryComponent::StartWriting()
{
	GateState = EGateState::Writing;
	GateLetters.Reset();
	WrittenLetters = 0.0f;
	ShownLetters = 0;

	// 그날 밤 무엇을 물었는지에 따라 대문의 글이 달라진다.
	TArray<FString> GateLines;
	GateLines.Add(Knows(TEXT("OpenGateGrandmother.Son")) ? TEXT("son") : TEXT("child"));
	GateLines.Add(TEXT("south"));
	GateLines.Add(TEXT("open"));
	if (Knows(TEXT("OpenGateGrandmother.Stay")))
	{
		GateLines.Add(TEXT("lamp"));
	}
	for (const FString& GateLine : GateLines)
	{
		int32 LetterIndex = 0;
		while (UStaticMeshComponent* Letter = StoryPlace->FindProp(FString::Printf(TEXT("gate_%s_%d"), *GateLine, LetterIndex)))
		{
			GateLetters.Add(Letter);
			++LetterIndex;
		}
	}
	if (GateLetters.IsEmpty())
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No letters to write on the gate"));
		FinishWriting();
	}
}

bool UAlleyStoryComponent::WriteOnGate(float DeltaTime)
{
	if (GateState != EGateState::Writing)
	{
		return true;
	}

	WrittenLetters += DeltaTime / AlleyStorySettings::SecondsPerLetter;
	while (ShownLetters < GateLetters.Num() && ShownLetters < FMath::FloorToInt32(WrittenLetters))
	{
		if (UStaticMeshComponent* Letter = GateLetters[ShownLetters].Get())
		{
			Letter->SetVisibility(true);
			UStorySoundSubsystem* Sounds = GetSounds();
			if (Sounds && ShownLetters % 2 == 0)
			{
				const FVector LetterLocation = Letter->GetComponentLocation();
				Sounds->PlayEffect(FString::Printf(TEXT("Brush_%d"), ShownLetters / 2 % 3 + 1), 0.8f, &LetterLocation);
			}
		}
		++ShownLetters;
	}
	if (ShownLetters < GateLetters.Num())
	{
		return false;
	}
	FinishWriting();
	return true;
}

float UAlleyStoryComponent::GetWrittenAmount() const
{
	return GateLetters.IsEmpty() ? 0.0f : FMath::Clamp(WrittenLetters / GateLetters.Num(), 0.0f, 1.0f);
}

void UAlleyStoryComponent::FinishWriting()
{
	GateState = EGateState::Printing;
	const FVector Door = GetMark(TEXT("Gate_Door"));

	TArray<FBeat> Scene;
	{
		FBeat& Pause = Scene.AddDefaulted_GetRef();
		Pause.Seconds = 0.7f;
	}
	{
		FBeat& Come = Scene.AddDefaulted_GetRef();
		Come.LineId = TEXT("OpenGateGrandmother_Ink_1");
		Come.Move = WalkPath(Grandmother, { GetMark(TEXT("Gate_Near")), GetMark(TEXT("Gate_Turn")), GetMark(TEXT("Gate_Hand")) }, AlleyStorySettings::ElderWalkSpeed, Door);
	}
	{
		FBeat& Reach = Scene.AddDefaulted_GetRef();
		Reach.Seconds = 1.0f;
		Reach.Move = Face(Grandmother, Door);
	}
	{
		// 손을 대고 있는 동안에는 몸에 가려 자국이 보이지 않는다.
		FBeat& Press = Scene.AddDefaulted_GetRef();
		Press.Seconds = 1.5f;
		Press.OnStart = [this]()
		{
			if (UStaticMeshComponent* Hand = StoryPlace->FindProp(TEXT("gate_hand")))
			{
				Hand->SetVisibility(true);
				if (UStorySoundSubsystem* Sounds = GetSounds())
				{
					const FVector HandLocation = Hand->GetComponentLocation();
					Sounds->PlayEffect(TEXT("Palm"), 1.0f, &HandLocation);
				}
			}
		};
	}
	{
		FBeat& Show = Scene.AddDefaulted_GetRef();
		Show.LineId = TEXT("OpenGateGrandmother_Palm_1");
		Show.Move = WalkPath(Grandmother, { GetMark(TEXT("Gate_Aside")) }, AlleyStorySettings::ElderWalkSpeed, Child->GetActorLocation());
	}
	{
		FBeat& Wait = Scene.AddDefaulted_GetRef();
		Wait.LineId = TEXT("ChildLearningLetters_Wait_1");
		Wait.Move = WalkPath(Child, { GetMark(TEXT("Gate_ChildNear")), GetMark(TEXT("Gate_Child")) }, AlleyStorySettings::ChildWalkSpeed, Door);
	}
	{
		// 연기 사이로 돌이의 뒷모습만 어렴풋이 비친다. 무엇을 하는지는 소리로만 들린다.
		FBeat& Hide = Scene.AddDefaulted_GetRef();
		Hide.Seconds = 2.4f;
		Hide.OnStart = [this]()
		{
			StoryWidget->SetGust(true);
			StoryWidget->ShowNote(FText::GetEmpty(), LOCTEXT("Gust", "바람이 돌아 연기가 대문 앞을 덮쳤다."), 4.0f);
			if (UStorySoundSubsystem* Sounds = GetSounds())
			{
				Sounds->PlayEffect(TEXT("Gust"), 0.9f);
				Sounds->PlayEffect(TEXT("Cough_2"), 0.7f);
			}
		};
	}
	{
		FBeat& Scratch = Scene.AddDefaulted_GetRef();
		Scratch.Seconds = 3.0f;
		Scratch.OnStart = [this]()
		{
			if (UStorySoundSubsystem* Sounds = GetSounds())
			{
				const FVector ScratchLocation = GetMark(TEXT("Gate_Child"));
				Sounds->PlayEffect(TEXT("Charcoal"), 0.7f, &ScratchLocation);
			}
		};
	}
	{
		// 연기가 걷히기 전에 할머니 곁으로 돌아간다.
		FBeat& Return = Scene.AddDefaulted_GetRef();
		Return.Seconds = 1.0f;
		Return.Move = WalkPath(Child, { GetMark(TEXT("Gate_Wait")) }, AlleyStorySettings::ChildWalkSpeed, GetPlayerLocation());
	}
	{
		FBeat& Clear = Scene.AddDefaulted_GetRef();
		Clear.Seconds = 2.2f;
		Clear.OnStart = [this]() { StoryWidget->SetGust(false); };
	}
	if (Knows(TEXT("OpenGateGrandmother.Shoes")))
	{
		FBeat& Shoes = Scene.AddDefaulted_GetRef();
		Shoes.LineId = TEXT("OpenGateGrandmother_NewShoes_1");
		Shoes.Move = Face(Grandmother, GetPlayerLocation());
		Shoes.OnStart = [this]()
		{
			StoryWidget->ShowNote(FText::GetEmpty(), LOCTEXT("NewShoes", "할머니가 품에서 새 짚신을 꺼내 신었다."), 5.0f);
		};
	}

	PlayScene(MoveTemp(Scene), [this]()
	{
		GateState = EGateState::Done;
		HoldPlayer(false);
		if (StoryListener)
		{
			StoryListener->AddKnowledge(TEXT("Fire.GateWritten"));
		}
		OnReadyToFollow.ExecuteIfBound(AlleyStorySettings::GrandmotherId);
	});
}

void UAlleyStoryComponent::UpdateChild(float DeltaTime)
{
	if (GateState != EGateState::Done || !IsValid(Child) || !IsValid(Grandmother))
	{
		return;
	}
	if (Grandmother->IsHidden())
	{
		Child->SetActorHiddenInGame(true);
		return;
	}

	// 할머니의 손을 잡은 듯 옆에서 걷는다.
	const FVector Beside = Grandmother->GetActorTransform().TransformPosition(FVector(4.0, 46.0, 0.0));
	const double Distance = FVector::Dist2D(Child->GetActorLocation(), Beside);
	constexpr double SlackDistance = 26.0;
	if (Distance > SlackDistance)
	{
		Child->WalkToward(Beside, FMath::Clamp(static_cast<float>(Distance) * 3.5f, 90.0f, 300.0f), DeltaTime);
		Child->StandOnFloor(DeltaTime, StoryPlayer);
	}
}

void UAlleyStoryComponent::UpdateKeeper(float DeltaTime, bool bCanStart, bool bQuiet)
{
	if (!IsValid(Keeper))
	{
		return;
	}

	const double Distance = FVector::Dist2D(GetPlayerLocation(), Keeper->GetActorLocation());
	if (KeeperState == EKeeperState::Outside)
	{
		// 지나쳐 버리지 않도록 이웃이 부르는 중이라도 시작한다.
		if (bCanStart && Distance < AlleyStorySettings::KeeperRunsDistance)
		{
			StartKeeperRun();
		}
		return;
	}

	if (KeeperState == EKeeperState::Trapped)
	{
		KeeperCallTimeLeft -= DeltaTime;
		if (KeeperCallTimeLeft <= 0.0f && bQuiet && Distance < AlleyStorySettings::KeeperHeardDistance)
		{
			KeeperCallCount = KeeperCallCount % 2 + 1;
			Say(*FString::Printf(TEXT("GranaryKeeper_Call_%d"), KeeperCallCount), LOCTEXT("KeeperUnseen", "창고 안의 목소리"));
			KeeperCallTimeLeft = FMath::FRandRange(8.0f, 11.0f);
		}
	}
}

void UAlleyStoryComponent::StartKeeperRun()
{
	KeeperState = EKeeperState::RunningIn;
	HoldPlayer(true);
	LookToward(Keeper->GetMouthLocation(), 1.0f);
	const FVector Steps = GetMark(TEXT("Granary_Steps"));
	const FVector Ledger = GetMark(TEXT("Granary_Ledger"));

	TArray<FBeat> Scene;
	{
		FBeat& Stop = Scene.AddDefaulted_GetRef();
		Stop.LineId = TEXT("Me_Stop_1");
		Stop.Move = WalkPath(Keeper, { Steps }, AlleyStorySettings::KeeperRunSpeed, GetPlayerLocation());
	}
	{
		FBeat& Answer = Scene.AddDefaulted_GetRef();
		Answer.LineId = TEXT("GranaryKeeper_Run_1");
		Answer.OnStart = [this, Steps]() { LookToward(Steps + FVector(0.0, 0.0, 145.0), 1.0f); };
		Answer.Move = Face(Keeper, GetPlayerLocation());
	}
	{
		FBeat& Enter = Scene.AddDefaulted_GetRef();
		Enter.OnStart = [this]() { LookToward(GetMark(TEXT("Granary_Inside")) + FVector(0.0, 0.0, 190.0), 1.6f); };
		Enter.Move = WalkPath(Keeper, { GetMark(TEXT("Granary_Inside")), GetMark(TEXT("Granary_Keeper")) }, AlleyStorySettings::KeeperRunSpeed, Ledger);
	}
	{
		FBeat& Fall = Scene.AddDefaulted_GetRef();
		Fall.Seconds = 1.2f;
		Fall.OnStart = [this]()
		{
			OnGranaryBlocked.ExecuteIfBound();
			StoryWidget->ShowNote(LOCTEXT("BlockedTitle", "불붙은 들보가 창고 문을 막았다"), Knows(TEXT("GranaryKeeper.Ledger"))
				? LOCTEXT("BlockedKnown", "열일곱 집에 한 자루씩. 그날 밤 보여 준 그 장부를 찾는 것이다.")
				: LOCTEXT("Blocked", "창고지기가 안에 있다. 들보를 치우고 데리고 나와야 한다."), 7.0f);
		};
	}
	PlayScene(MoveTemp(Scene), [this]()
	{
		KeeperState = EKeeperState::Trapped;
		HoldPlayer(false);
	});
}

void UAlleyStoryComponent::StartKeeperTalk()
{
	KeeperState = EKeeperState::Talking;
	HoldPlayer(true);
	LookToward(Keeper->GetMouthLocation(), 0.9f);
	const FVector Ledger = GetMark(TEXT("Granary_Ledger"));

	TArray<FBeat> Scene;
	{
		FBeat& Refuse = Scene.AddDefaulted_GetRef();
		Refuse.LineId = TEXT("GranaryKeeper_Refuse_1");
		Refuse.Move = Face(Keeper, Ledger);
	}
	{
		FBeat& Promise = Scene.AddDefaulted_GetRef();
		Promise.LineId = TEXT("Me_Promise_1");
		Promise.Move = Face(Keeper, GetPlayerLocation());
	}
	{
		// 아무 말 없이 불붙은 장부를 바라본다.
		FBeat& Look = Scene.AddDefaulted_GetRef();
		Look.Seconds = 2.8f;
		Look.OnStart = [this, Ledger]() { LookToward(Ledger, 1.4f); };
		Look.Move = Face(Keeper, Ledger);
	}
	{
		FBeat& Turn = Scene.AddDefaulted_GetRef();
		Turn.Seconds = 0.6f;
		Turn.Move = Face(Keeper, GetPlayerLocation());
	}
	PlayScene(MoveTemp(Scene), [this]()
	{
		KeeperState = EKeeperState::Done;
		HoldPlayer(false);
		if (StoryListener)
		{
			StoryListener->AddKnowledge(TEXT("Fire.LedgerBurned"));
		}
		OnReadyToFollow.ExecuteIfBound(AlleyStorySettings::KeeperId);
	});
}

void UAlleyStoryComponent::AddTargets(TArray<FAlleyStoryTarget>& OutTargets) const
{
	if (IsPlayingScene())
	{
		return;
	}
	if (GateState == EGateState::Waiting && IsValid(Grandmother))
	{
		OutTargets.Add({ EAlleyStoryAction::TalkToGrandmother, Grandmother->GetActorLocation(), 230.0 });
	}
	if (KeeperState == EKeeperState::Trapped && bGranaryOpen && IsValid(Keeper))
	{
		OutTargets.Add({ EAlleyStoryAction::HoldKeeper, Keeper->GetActorLocation(), 190.0 });
	}
}

FText UAlleyStoryComponent::GetPrompt(EAlleyStoryAction Action) const
{
	switch (Action)
	{
	case EAlleyStoryAction::TalkToGrandmother:
		return LOCTEXT("TalkToGrandmother", "[E] 할머니에게 떠나자고 한다");
	case EAlleyStoryAction::WriteOnGate:
		return LOCTEXT("WriteOnGate", "[E] 꾹 눌러 대문에 적는다");
	case EAlleyStoryAction::HoldKeeper:
		return LOCTEXT("HoldKeeper", "[E] 창고지기를 붙잡는다");
	default:
		return FText::GetEmpty();
	}
}

void UAlleyStoryComponent::Act(EAlleyStoryAction Action)
{
	if (Action == EAlleyStoryAction::TalkToGrandmother && GateState == EGateState::Waiting)
	{
		StartGateTalk();
	}
	else if (Action == EAlleyStoryAction::HoldKeeper && KeeperState == EKeeperState::Trapped)
	{
		StartKeeperTalk();
	}
}

void UAlleyStoryComponent::AddMarks(TArray<FRescueMark>& OutMarks) const
{
	if (bHoldingTime)
	{
		return;
	}
	if (GateState == EGateState::Waiting && IsValid(Grandmother))
	{
		OutMarks.Add({ TEXT("Grandmother"), LOCTEXT("GrandmotherMark", "할머니"), Grandmother->GetActorLocation() + FVector(0.0, 0.0, 168.0) });
	}
	if (KeeperState == EKeeperState::Trapped)
	{
		OutMarks.Add({ TEXT("Granary"), LOCTEXT("GranaryMark", "창고지기"), Keeper->GetActorLocation() + FVector(0.0, 0.0, 196.0) });
	}
}

TFunction<bool(float)> UAlleyStoryComponent::WalkPath(AStoryPersonActor* Person, TArray<FVector> Points, float Speed, const FVector& FinalLook)
{
	return [this, WeakPerson = TWeakObjectPtr<AStoryPersonActor>(Person), Points = MoveTemp(Points), Speed, FinalLook, PointIndex = 0](float DeltaTime) mutable
	{
		AStoryPersonActor* Walker = WeakPerson.Get();
		if (!Walker)
		{
			return true;
		}
		if (Points.IsValidIndex(PointIndex))
		{
			if (Walker->WalkToward(Points[PointIndex], Speed, DeltaTime))
			{
				++PointIndex;
			}
			Walker->StandOnFloor(DeltaTime, StoryPlayer);
			return false;
		}
		Walker->StandOnFloor(DeltaTime, StoryPlayer);
		return Walker->TurnToward(FinalLook, DeltaTime);
	};
}

TFunction<bool(float)> UAlleyStoryComponent::Face(AStoryPersonActor* Person, const FVector& Target)
{
	return [WeakPerson = TWeakObjectPtr<AStoryPersonActor>(Person), Target](float DeltaTime)
	{
		AStoryPersonActor* Turner = WeakPerson.Get();
		return !Turner || Turner->TurnToward(Target, DeltaTime);
	};
}

void UAlleyStoryComponent::HoldPlayer(bool bHold)
{
	if (bHoldingTime == bHold)
	{
		return;
	}

	bHoldingTime = bHold;
	if (APlayerController* Controller = GetPlayerController())
	{
		Controller->SetIgnoreMoveInput(bHold);
		StoryPlayer->GetCharacterMovement()->StopMovementImmediately();
	}
}

void UAlleyStoryComponent::LookToward(const FVector& Target, float Seconds)
{
	ViewTarget = Target;
	ViewTimeLeft = Seconds;
}

void UAlleyStoryComponent::UpdateView(float DeltaTime)
{
	APlayerController* Controller = GetPlayerController();
	if (ViewTimeLeft <= 0.0f || !Controller)
	{
		return;
	}

	ViewTimeLeft -= DeltaTime;
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FRotator WantedRotation = (ViewTarget - ViewLocation).Rotation();
	Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), WantedRotation, DeltaTime, 4.5f));
}

void UAlleyStoryComponent::FadeView(bool bToBlack, float Seconds) const
{
	const APlayerController* Controller = GetPlayerController();
	if (Controller && Controller->PlayerCameraManager)
	{
		Controller->PlayerCameraManager->StartCameraFade(bToBlack ? 0.0f : 1.0f, bToBlack ? 1.0f : 0.0f, Seconds, FLinearColor::Black, false, bToBlack);
	}
}

bool UAlleyStoryComponent::Knows(const TCHAR* Knowledge) const
{
	return StoryListener && StoryListener->GetKnowledge().Contains(FName(Knowledge));
}

FVector UAlleyStoryComponent::GetMark(const TCHAR* MarkName) const
{
	FTransform Mark;
	if (!StoryPlace->FindMark(MarkName, Mark))
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No story mark %s"), MarkName);
		return GetPlayerLocation();
	}
	return Mark.GetLocation();
}

FVector UAlleyStoryComponent::GetPlayerLocation() const
{
	return StoryPlayer->GetActorLocation();
}

APlayerController* UAlleyStoryComponent::GetPlayerController() const
{
	return IsValid(StoryPlayer) ? Cast<APlayerController>(StoryPlayer->GetController()) : nullptr;
}

UStorySoundSubsystem* UAlleyStoryComponent::GetSounds() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UStorySoundSubsystem>() : nullptr;
}

#undef LOCTEXT_NAMESPACE
