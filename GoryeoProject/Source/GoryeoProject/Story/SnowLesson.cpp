#include "Story/SnowLesson.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GoryeoProject.h"
#include "GoryeoProjectCharacter.h"
#include "InputCoreTypes.h"
#include "Sound/StorySoundSubsystem.h"
#include "World/StoryPersonActor.h"
#include "World/StoryPlaceActor.h"

namespace SnowLessonSettings
{
	const TCHAR* const ChildId = TEXT("ChildLearningLetters");
	/** 플레이어가 쓴 글자와 돌이가 따라 쓴 글자. 물건 이름은 snow_<누가>_<글자>_<획>_<토막>이다. */
	const TCHAR* const Writers[] = { TEXT("mine"), TEXT("child") };

	struct FLetter
	{
		const TCHAR* AskId;
		const TCHAR* Name;
	};
	const FLetter Letters[] =
	{
		{ TEXT("ChildLearningLetters.Stone"), TEXT("stone") },
		{ TEXT("ChildLearningLetters.Home"), TEXT("home") },
		{ TEXT("ChildLearningLetters.Live"), TEXT("live") },
		{ TEXT("ChildLearningLetters.Go"), TEXT("go") },
	};

	constexpr float FirstStrokeSeconds = 1.1f;
	constexpr float SecondsPerPiece = 0.085f;
	constexpr float ChildSecondsPerPiece = 0.11f;
	constexpr float StrokeGapSeconds = 0.22f;
	/** 플레이어가 글자를 이만큼 썼을 때 돌이가 따라 쓰기 시작한다. */
	constexpr float ChildStartsAt = 0.45f;
	constexpr float RestSeconds = 1.1f;
	constexpr float ShortestSeconds = 0.6f;
	constexpr float StepBackSeconds = 1.2f;

	/** 글자를 내려다보기 좋은 거리 (cm) */
	constexpr double NearestStand = 82.0;
	constexpr double FarthestStand = 112.0;
	/** 첫 글자는 가운데보다 위에, 두 번째 글자는 아래에 있다. */
	constexpr double RowOffset = 12.0;
}

void FSnowLesson::Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, const TSet<FName>& Knowledge)
{
	Place = NewPlace;
	Character = NewCharacter;

	FTransform Spot;
	if (!NewPlace || !NewCharacter || !NewPlace->FindMark(TEXT("SnowLetters"), Spot))
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No snow to write on"));
		Place.Reset();
		return;
	}
	SpotLocation = Spot.GetLocation();

	for (const SnowLessonSettings::FLetter& Letter : SnowLessonSettings::Letters)
	{
		Pieces.Reset();
		for (const TCHAR* Writer : SnowLessonSettings::Writers)
		{
			AddLetter(Writer, Letter.Name, 0.0f, 0.0f, 0.0f);
		}
		const bool bTaught = Knowledge.Contains(FName(Letter.AskId));
		for (const FPiece& Piece : Pieces)
		{
			if (UStaticMeshComponent* Component = Piece.Component.Get())
			{
				Component->SetVisibility(bTaught);
			}
		}
	}
	Pieces.Reset();
}

float FSnowLesson::AddLetter(const FString& Writer, const FString& Letter, float StartSeconds, float SecondsPerPiece, float StrokeGap)
{
	float ShowSeconds = StartSeconds;
	for (int32 StrokeIndex = 0; ; ++StrokeIndex)
	{
		int32 PieceIndex = 0;
		while (UStaticMeshComponent* Component = Place->FindProp(FString::Printf(TEXT("snow_%s_%s_%d_%d"), *Writer, *Letter, StrokeIndex, PieceIndex)))
		{
			FPiece& Piece = Pieces.AddDefaulted_GetRef();
			Piece.Component = Component;
			Piece.ShowSeconds = ShowSeconds;
			Piece.bStrokeStart = PieceIndex == 0;
			ShowSeconds += SecondsPerPiece;
			++PieceIndex;
		}
		if (PieceIndex == 0)
		{
			return ShowSeconds;
		}
		ShowSeconds += StrokeGap;
	}
}

bool FSnowLesson::Start(FName AskId)
{
	using namespace SnowLessonSettings;

	const FLetter* TaughtLetter = nullptr;
	for (const FLetter& Letter : Letters)
	{
		if (AskId == FName(Letter.AskId))
		{
			TaughtLetter = &Letter;
		}
	}
	AGoryeoProjectCharacter* Player = Character.Get();
	APlayerController* Controller = GetPlayerController();
	const AStoryPersonActor* Child = Place.IsValid() ? Place->FindPerson(ChildId) : nullptr;
	if (bTeaching || !TaughtLetter || !Player || !Controller || !Child)
	{
		return false;
	}

	Pieces.Reset();
	const float MineEnds = AddLetter(Writers[0], TaughtLetter->Name, FirstStrokeSeconds, SecondsPerPiece, StrokeGapSeconds);
	const float ChildStarts = FMath::Lerp(FirstStrokeSeconds, MineEnds, ChildStartsAt);
	const float ChildEnds = AddLetter(Writers[1], TaughtLetter->Name, ChildStarts, ChildSecondsPerPiece, StrokeGapSeconds);
	if (Pieces.IsEmpty())
	{
		UE_LOG(LogGoryeoProject, Warning, TEXT("No snow letter %s"), TaughtLetter->Name);
		return false;
	}
	Pieces.StableSort([](const FPiece& First, const FPiece& Second) { return First.ShowSeconds < Second.ShowSeconds; });

	// 플레이어가 돌이를 마주 보는 쪽에서 글자가 바로 보이게 한다.
	const FVector PlayerLocation = Player->GetActorLocation();
	FVector Away = (PlayerLocation - Child->GetActorLocation()) * FVector(1.0, 1.0, 0.0);
	if (!Away.Normalize())
	{
		Away = FVector(0.0, -1.0, 0.0);
	}
	if (!bYawChosen)
	{
		bYawChosen = true;
		LetterYaw = (-Away).Rotation().Yaw;
	}
	TurnLetters(LetterYaw);

	const double StandDistance = FMath::Clamp(FVector::Dist2D(PlayerLocation, SpotLocation), NearestStand, FarthestStand);
	StandLocation = SpotLocation + Away * StandDistance;
	StandLocation.Z = PlayerLocation.Z;
	const bool bFirstLetter = TaughtLetter == &Letters[0];
	LookLocation = SpotLocation + FRotator(0.0, LetterYaw, 0.0).Vector() * (bFirstLetter ? RowOffset : -RowOffset);

	Seconds = 0.0f;
	ShownPieces = 0;
	FinishSeconds = FMath::Max(MineEnds, ChildEnds) + RestSeconds;
	LookBackSeconds = 0.0f;
	bTeaching = true;
	Controller->SetIgnoreLookInput(true);
	if (!bLowered)
	{
		bLowered = true;
		LowStance.Begin(Player);
	}
	return true;
}

bool FSnowLesson::Update(float DeltaTime)
{
	AGoryeoProjectCharacter* Player = Character.Get();
	APlayerController* Controller = GetPlayerController();
	if (!Player || !Controller || !Place.IsValid())
	{
		return false;
	}

	if (bLowered)
	{
		LowStance.Update(DeltaTime, bTeaching);
		if (!bTeaching && LowStance.GetAmount() <= 0.0f)
		{
			bLowered = false;
			LowStance.End();
		}
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	auto TurnView = [Controller, &ViewLocation, DeltaTime](const FVector& Target, float Speed)
	{
		Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), (Target - ViewLocation).Rotation(), DeltaTime, Speed));
	};

	if (!bTeaching)
	{
		if (LookBackSeconds > 0.0f)
		{
			LookBackSeconds -= DeltaTime;
			if (const AStoryPersonActor* Child = Place->FindPerson(SnowLessonSettings::ChildId))
			{
				TurnView(Child->GetMouthLocation(), 4.0f);
			}
		}
		return false;
	}

	Seconds += DeltaTime;
	if (Seconds < SnowLessonSettings::StepBackSeconds)
	{
		// 글자를 밟고 서 있지 않게 조금 물러서거나 다가간다.
		Player->SetActorLocation(FMath::VInterpTo(Player->GetActorLocation(), StandLocation, DeltaTime, 4.0f), true);
	}
	TurnView(LookLocation, 3.6f);

	if (WasHurried() && Seconds > SnowLessonSettings::ShortestSeconds)
	{
		// 남은 획을 한꺼번에 보여 준다.
		Seconds = FMath::Max(Seconds, FinishSeconds - SnowLessonSettings::RestSeconds * 0.6f);
	}

	UStorySoundSubsystem* Sounds = Player->GetWorld()->GetSubsystem<UStorySoundSubsystem>();
	bool bSoundPlayed = false;
	while (Pieces.IsValidIndex(ShownPieces) && Pieces[ShownPieces].ShowSeconds <= Seconds)
	{
		const FPiece& Piece = Pieces[ShownPieces];
		if (UStaticMeshComponent* Component = Piece.Component.Get())
		{
			Component->SetVisibility(true);
		}
		if (Piece.bStrokeStart && !bSoundPlayed && Sounds)
		{
			bSoundPlayed = true;
			Sounds->PlayEffect(FString::Printf(TEXT("Snow_%d"), ShownPieces % 3 + 1), 0.8f, &SpotLocation);
		}
		++ShownPieces;
	}

	if (Seconds < FinishSeconds)
	{
		return false;
	}
	bTeaching = false;
	LookBackSeconds = 1.3f;
	Controller->SetIgnoreLookInput(false);
	return true;
}

void FSnowLesson::End()
{
	if (bTeaching)
	{
		bTeaching = false;
		if (APlayerController* Controller = GetPlayerController())
		{
			Controller->SetIgnoreLookInput(false);
		}
	}
	if (bLowered)
	{
		bLowered = false;
		LowStance.End();
	}
	Place.Reset();
	Character.Reset();
}

void FSnowLesson::TurnLetters(double Yaw) const
{
	for (const FPiece& Piece : Pieces)
	{
		if (UStaticMeshComponent* Component = Piece.Component.Get())
		{
			Component->SetWorldRotation(FRotator(0.0, Yaw, 0.0));
		}
	}
}

bool FSnowLesson::WasHurried() const
{
	const APlayerController* Controller = GetPlayerController();
	return Controller->WasInputKeyJustPressed(EKeys::E) || Controller->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)
		|| Controller->WasInputKeyJustPressed(EKeys::LeftMouseButton) || Controller->WasInputKeyJustPressed(EKeys::Enter);
}

APlayerController* FSnowLesson::GetPlayerController() const
{
	const AGoryeoProjectCharacter* Player = Character.Get();
	return Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
}
