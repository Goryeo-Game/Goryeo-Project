#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StoryPersonActor.generated.h"

class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

/** 이야기 속 사람의 모습. 숨을 쉬고, 눈을 깜빡이고, 다가온 플레이어를 바라보고, 말할 때 입을 움직인다. */
UCLASS()
class AStoryPersonActor : public AActor
{
	GENERATED_BODY()

public:

	AStoryPersonActor();

	/** SceneData/People 폴더에 이 이름의 사람이 있는지 */
	static bool HasPerson(const FString& PersonId);

	/** 같은 모습의 사람을 이미 만들었다면 Twin으로 건넨다. 모양을 함께 써서 빨리 만든다. */
	bool BuildPerson(const FString& NewPersonId, const AStoryPersonActor* Twin = nullptr);

	/** 이보다 멀면 움직이지 않는다. BuildPerson보다 먼저 불러야 한다. (cm) */
	void SetMotionDistance(float NewMotionDistance) { MotionDistance = NewMotionDistance; }

	/** 같은 모습의 사람들이 발을 맞춰 걷지 않게 한다. */
	void SetRhythm(float NewRhythm);

	const FString& GetPersonId() const { return PersonId; }

	/** 목소리 파일에 적힌 이름. 앉은 모습(뒤에 Sit)과 걷는 모습(앞에 March_)은 같은 사람이다. */
	const FString& GetSpeakerId() const { return SpeakerId; }
	void SetSpeakerId(const FString& NewSpeakerId) { SpeakerId = NewSpeakerId; }

	/** 땅에서 목까지의 높이 (cm) */
	double GetNeckHeight() const { return NeckLocation.Z; }

	/** 손목에 감긴 줄(rope)처럼 옷차림의 한 부분을 보이거나 감춘다. */
	void SetPartVisible(const FString& PartName, bool bNewVisible);

	/** 입의 자리. 목소리가 나는 곳이다. */
	FVector GetMouthLocation() const;

	/** 목표 쪽으로 몸을 돌리며 걷는다. 닿으면 true. 부르지 않은 때에는 멈춰 선다. */
	bool WalkToward(const FVector& Target, float Speed, float DeltaTime);

	/** 정해진 길을 따라 걷는다. 길 위의 자리는 부르는 쪽에서 정하고, 여기서는 걸은 만큼 발을 옮긴다. */
	void WalkAt(const FVector& NewLocation, float NewYaw, float WalkedDistance);

	/** 발을 옮기지 않고 그 자리에 놓는다. */
	void PlaceAt(const FVector& NewLocation, float NewYaw);

	/** 손에 든 횃불이나 등불의 자리 (이 사람을 기준으로 한 cm). 든 것이 없으면 false */
	bool FindLamp(FVector& OutLocation) const;

	/** 그 자리에 선 채 목표 쪽으로 몸을 돌린다. 거의 마주 보면 true */
	bool TurnToward(const FVector& Target, float DeltaTime);

	/** 발밑의 바닥이나 계단에 높이를 맞춘다. */
	void StandOnFloor(float DeltaTime, const AActor* IgnoredActor);

	virtual void Tick(float DeltaTime) override;

private:

	/** 몸이 향한 쪽을 재질에 알린다. */
	void UpdateFacing();
	/** 걸은 거리만큼 발걸음을 옮긴다. */
	void AdvanceSteps(float WalkedDistance);
	void UpdateBlink(float DeltaTime);
	void UpdateGaze(float DeltaTime, const FVector& ViewLocation, bool bSpeaking);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;

	/** 파일에 적힌 차례대로. 만들지 못한 모양은 비어 있다. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMesh>> Meshes;

	/** 부분의 이름으로 찾는다. 부품은 이 액터가 붙들고 있다. */
	TMultiMap<FString, TWeakObjectPtr<UStaticMeshComponent>> Parts;

	FString PersonId;
	FString SpeakerId;
	/** 멀리 있는 사람은 움직이지 않아 그림자를 다시 그리는 일을 줄인다. (cm) */
	float MotionDistance = 1500.0f;
	TOptional<FVector> LampLocation;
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
