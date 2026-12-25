#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/StoryRoad.h"
#include "MarchColumnActor.generated.h"

class AStoryPersonActor;
class AStoryPlaceActor;
class UInstancedStaticMeshComponent;
enum class EMarchStage : uint8;

/** 줄에 묶여 걷는 사람들과 끌고 가는 군사들. 낮에는 길 위에 줄지어 서고, 밤에는 자리에 앉는다. */
UCLASS()
class AMarchColumnActor : public AActor
{
	GENERATED_BODY()

public:

	AMarchColumnActor();

	/** 플레이어의 자리가 길의 StartDistance에 오도록 줄을 세운다. */
	void LineUp(const AStoryPlaceActor& Place, float StartDistance, bool bMakdongMissing);

	/** 그날 밤 곁에 있는 사람들을 자리에 앉힌다. */
	void SitDown(const AStoryPlaceActor& Place, EMarchStage Stage);

	/** 모두 감춘다. 한 번 만든 사람은 다음에 다시 쓴다. */
	void Clear();

	/** 줄 전체가 길을 따라 나아간다. */
	void Advance(float WalkedDistance, float DeltaTime);

	/** 플레이어 자리의 가운데와 나아가는 쪽 */
	void FindPlayerSlot(FVector& OutLocation, FVector& OutDirection) const;

	/** 플레이어 자리가 지금 길의 어디쯤인지 */
	float GetHead() const { return Head; }

	AStoryPersonActor* FindPerson(const FString& SpeakerId) const;

	/** 한 사람을 줄에서 이만큼 앞이나 뒤로 서서히 옮긴다. */
	void SetShift(const FString& SpeakerId, float WantedShift);

	/** 뒤에 있던 말 탄 군사가 줄 옆을 지나 앞으로 간다. */
	void SendRider() { bRiderPassing = true; }
	void SetRiderStopped(bool bNewStopped) { bRiderStopped = bNewStopped; }
	/** 말 탄 군사가 플레이어보다 얼마나 앞에 있는지. 뒤에 있으면 음수 */
	float GetRiderAhead() const;

	/** 묶은 줄을 사람들의 지금 자리에 맞춘다. 플레이어의 발이 있는 자리를 건넨다. */
	void UpdateRopes(const FVector& PlayerFeet);

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	struct FWalker
	{
		AStoryPersonActor* Person = nullptr;
		/** 플레이어 자리에서 앞으로, 그리고 오른쪽으로 떨어진 거리 */
		float Ahead = 0.0f;
		float Side = 0.0f;
		float Shift = 0.0f;
		float WantedShift = 0.0f;
	};

	/** 줄로 이어진 앞사람과 뒷사람. 플레이어는 INDEX_NONE으로 적는다. */
	struct FRopeLink
	{
		int32 Front = INDEX_NONE;
		int32 Back = INDEX_NONE;
		float Sag = 0.0f;
	};

	/** 쉬고 있는 같은 모습의 사람을 꺼내고, 없으면 새로 만든다. */
	AStoryPersonActor* TakePerson(const FString& PersonId, float MotionDistance);
	void PlaceWalker(const FWalker& Walker, float WalkedDistance) const;
	void TieRopes(bool bMakdongMissing);
	void MakeRopeComponent();

	UPROPERTY(Transient)
	TArray<TObjectPtr<AStoryPersonActor>> People;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Ropes;

	FStoryRoad Road;
	TArray<FWalker> Walkers;
	TArray<FRopeLink> RopeLinks;
	TArray<FTransform> RopeTransforms;
	float Head = 0.0f;

	int32 RiderIndex = INDEX_NONE;
	bool bRiderPassing = false;
	bool bRiderStopped = false;
};
