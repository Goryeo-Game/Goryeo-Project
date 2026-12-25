#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArrowRainActor.generated.h"

class AStoryPlaceActor;
class UInstancedStaticMeshComponent;

/** 한꺼번에 날아와 땅에 박히는 화살들. 먼저 바람 가르는 소리가 들리고, 잠시 뒤에 떨어진다. */
UCLASS()
class AArrowRainActor : public AActor
{
	GENERATED_BODY()

public:

	AArrowRainActor();

	/** 화살의 모양을 장소에서 빌려 온다. */
	void Begin(const AStoryPlaceActor& Place);

	/** Center 둘레에 화살을 쏟는다. Flight는 화살이 날아가는 쪽이고, WarningSeconds 뒤에 떨어지기 시작한다. */
	void Shoot(const FVector& Center, float Spread, int32 Count, const FVector& Flight, float WarningSeconds);

	/** 이 자리에는 화살이 떨어지지 않는다. 플레이어를 직접 맞히지 않으려고 쓴다. */
	void SetSafeSpot(const FVector& Location, float Radius);

	/** 첫 화살이 떨어질 때까지 남은 시간. 날아오는 것이 없으면 음수 */
	float GetSecondsUntilHit() const { return SecondsUntilHit; }

	/** 첫 화살이 땅에 박힌 순간 */
	FSimpleDelegate OnFirstHit;

	virtual void Tick(float DeltaTime) override;

private:

	struct FFlyingArrow
	{
		int32 Slot = 0;
		FVector Start = FVector::ZeroVector;
		FVector End = FVector::ZeroVector;
		/** 떨어질 때까지 남은 시간 */
		float SecondsLeft = 0.0f;
	};

	FTransform MakeFlyingTransform(const FFlyingArrow& Arrow) const;
	void PushTransforms();

	/** 화살대와 깃 */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Parts;

	TArray<FTransform> Slots;
	TArray<FFlyingArrow> Flying;
	int32 NextSlot = 0;
	float SecondsUntilHit = -1.0f;
	int32 HitSoundsLeft = 0;
	FVector SafeSpot = FVector::ZeroVector;
	float SafeRadius = 0.0f;
};
