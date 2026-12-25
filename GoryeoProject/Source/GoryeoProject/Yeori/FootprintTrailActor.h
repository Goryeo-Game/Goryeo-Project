#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FootprintTrailActor.generated.h"

class AStoryPlaceActor;
class UInstancedStaticMeshComponent;

/** 눈 위에 찍히는 발자국. 시간이 지나면 눈에 덮여 사라진다. */
UCLASS()
class AFootprintTrailActor : public AActor
{
	GENERATED_BODY()

public:

	AFootprintTrailActor();

	/** 발자국의 모양을 장소에서 빌려 온다. */
	void Begin(const AStoryPlaceActor& Place, float NewSecondsToCover);

	/** 걷는 사람의 자리를 알려 주면 한 걸음마다 왼발과 오른발을 번갈아 찍는다. */
	void Step(int32 WalkerIndex, const FVector& Location, float Yaw);

	virtual void Tick(float DeltaTime) override;

private:

	struct FWalkerStep
	{
		FVector LastPrint = FVector::ZeroVector;
		bool bHasPrint = false;
		bool bLeft = false;
	};

	void AddPrint(const FVector& Location, float Yaw);

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Prints;

	TArray<FWalkerStep> Walkers;
	TArray<FTransform> Slots;
	/** 찍힌 뒤로 지난 시간. 아직 쓰지 않은 자리는 음수 */
	TArray<float> Ages;
	int32 NextSlot = 0;
	float SecondsToCover = 60.0f;
	float RefreshTimeLeft = 0.0f;
};
