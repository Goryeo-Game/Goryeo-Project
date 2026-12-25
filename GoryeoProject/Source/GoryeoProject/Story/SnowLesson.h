#pragma once

#include "CoreMinimal.h"
#include "Story/LowStance.h"

class AGoryeoProjectCharacter;
class APlayerController;
class AStoryPlaceActor;
class UStaticMeshComponent;

/**
 * 떠나는 밤, 돌이 앞의 눈 위에 글자를 써 주는 장면.
 * 몸을 낮추고 획을 하나씩 긋는 동안, 돌이가 옆에 비뚤비뚤하게 따라 쓴다.
 */
struct FSnowLesson
{
	/** 글자를 모두 감추고, 이미 가르친 글자만 보이게 한다. */
	void Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter, const TSet<FName>& Knowledge);

	/** 이 말이 글자를 가르치는 것이면 장면을 시작하고 true를 돌려준다. */
	bool Start(FName AskId);

	/** 다 쓰고 대답을 들을 때가 되면 한 번 true를 돌려준다. */
	bool Update(float DeltaTime);

	/** 장면을 멈추고 눈높이와 시선을 플레이어에게 돌려준다. */
	void End();

	bool IsTeaching() const { return bTeaching; }

private:

	/** 획의 한 토막이 나타나는 때 */
	struct FPiece
	{
		TWeakObjectPtr<UStaticMeshComponent> Component;
		float ShowSeconds = 0.0f;
		bool bStrokeStart = false;
	};

	/** 이 사람이 쓴 글자의 토막들을 쓰는 차례대로 더하고, 다 쓰는 때를 돌려준다. */
	float AddLetter(const FString& Writer, const FString& Letter, float StartSeconds, float SecondsPerPiece, float StrokeGap);
	void TurnLetters(double Yaw) const;
	bool WasHurried() const;
	APlayerController* GetPlayerController() const;

	TWeakObjectPtr<AStoryPlaceActor> Place;
	TWeakObjectPtr<AGoryeoProjectCharacter> Character;
	FLowStance LowStance;

	TArray<FPiece> Pieces;
	int32 ShownPieces = 0;
	float Seconds = 0.0f;
	float FinishSeconds = 0.0f;

	FVector SpotLocation = FVector::ZeroVector;
	/** 글자가 바로 보이도록 물러설 자리와 바라볼 자리 */
	FVector StandLocation = FVector::ZeroVector;
	FVector LookLocation = FVector::ZeroVector;
	double LetterYaw = 90.0;

	bool bTeaching = false;
	bool bLowered = false;
	/** 첫 글자를 쓴 뒤에는 글자의 방향을 바꾸지 않는다. */
	bool bYawChosen = false;
	/** 다 쓴 뒤 돌이를 바라보는 시간 */
	float LookBackSeconds = 0.0f;
};
