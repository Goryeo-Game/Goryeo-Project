#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GallopActor.generated.h"

class AStoryPersonActor;

/** 말을 타고 달려 지나가거나, 먼 곳에서 뒤엉켜 싸우거나, 안개 속에 서 있는 군사들 */
UCLASS()
class AGallopActor : public AActor
{
	GENERATED_BODY()

public:

	AGallopActor();

	/** 말 탄 군사 하나를 세워 둔다. 사람의 이름은 SceneData/People의 파일 이름이다. */
	int32 AddRider(const FString& PersonId, const FVector& Location, float Yaw);

	/** DelaySeconds 뒤에 From에서 To까지 달린다. 닿으면 사라진다. */
	void Ride(int32 Index, const FVector& From, const FVector& To, float Speed, float DelaySeconds);

	/** Center 둘레를 돌며 맞붙는다. */
	void Clash(int32 Index, const FVector& Center, float Radius, float Phase, bool bClockwise);

	/** 달리는 말 가운데 이 자리에 가장 먼저 닿을 말이 올 때까지 남은 시간. 다가오는 말이 없으면 큰 수 */
	float GetSecondsUntil(const FVector& Location) const;
	/** 달리는 말과의 가장 가까운 거리 */
	float GetNearestDistance(const FVector& Location) const;
	bool IsAnyoneRiding() const;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class ERiderMode : uint8
	{
		Standing,
		Riding,
		Clashing,
		Gone
	};

	struct FRider
	{
		AStoryPersonActor* Person = nullptr;
		ERiderMode Mode = ERiderMode::Standing;
		FVector Location = FVector::ZeroVector;
		FVector Target = FVector::ZeroVector;
		float Speed = 0.0f;
		float DelaySeconds = 0.0f;
		/** 도는 자리의 가운데와 반지름 */
		FVector Center = FVector::ZeroVector;
		float Radius = 0.0f;
		float Angle = 0.0f;
		float Turn = 1.0f;
		/** 달리는 동안 몸이 오르내리는 박자 */
		float Beat = 0.0f;
	};

	void Gallop(FRider& Rider, const FVector& NewLocation, float NewYaw, float Distance) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AStoryPersonActor>> People;

	TArray<FRider> Riders;
};
