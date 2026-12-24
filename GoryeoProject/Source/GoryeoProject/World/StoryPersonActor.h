#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StoryPersonActor.generated.h"

class UMaterialInstanceDynamic;

/** 이야기 속 사람의 모습. 숨을 쉬고, 눈을 깜빡이고, 다가온 플레이어를 바라보고, 말할 때 입을 움직인다. */
UCLASS()
class AStoryPersonActor : public AActor
{
	GENERATED_BODY()

public:

	AStoryPersonActor();

	/** SceneData/People 폴더에 이 이름의 사람이 있는지 */
	static bool HasPerson(const FString& PersonId);

	bool BuildPerson(const FString& NewPersonId);

	const FString& GetPersonId() const { return PersonId; }

	/** 입의 자리. 목소리가 나는 곳이다. */
	FVector GetMouthLocation() const;

	/** 목표 쪽으로 몸을 돌리며 걷는다. 닿으면 true. 부르지 않은 때에는 멈춰 선다. */
	bool WalkToward(const FVector& Target, float Speed, float DeltaTime);

	/** 그 자리에 선 채 목표 쪽으로 몸을 돌린다. 거의 마주 보면 true */
	bool TurnToward(const FVector& Target, float DeltaTime);

	/** 발밑의 바닥이나 계단에 높이를 맞춘다. */
	void StandOnFloor(float DeltaTime, const AActor* IgnoredActor);

	/** 다른 자리로 곧바로 옮겨 목표 쪽을 보게 한다. */
	void PlaceAt(const FVector& NewLocation, const FVector& Target);

	virtual void Tick(float DeltaTime) override;

private:

	/** 몸이 향한 쪽을 재질에 알린다. */
	void UpdateFacing();
	void UpdateBlink(float DeltaTime);
	void UpdateGaze(float DeltaTime, const FVector& ViewLocation, bool bSpeaking);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;

	FString PersonId;
	/** 목이 도는 자리 (이 사람을 기준으로 한 cm) */
	FVector NeckLocation = FVector(0.0, 0.0, 140.0);
	/** 사람마다 다르게 움직이게 한다. */
	float Phase = 0.0f;

	float BlinkClock = 0.0f;
	float NextBlinkSeconds = 2.0f;
	float Blink = 0.0f;
	float Mouth = 0.0f;
	float HeadYaw = 0.0f;
	float HeadPitch = 0.0f;
	float EyeYaw = 0.0f;
	float EyePitch = 0.0f;
	FVector2f EyeDrift = FVector2f::ZeroVector;
	float EyeDriftTimeLeft = 0.0f;

	float WalkPhase = 0.0f;
	float WalkAmount = 0.0f;
	/** 이번 틱에 걸었는지 */
	bool bWalkedThisTick = false;
};
