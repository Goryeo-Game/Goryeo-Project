#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "World/StoryRoad.h"
#include "ProcessionActor.generated.h"

class AStoryPersonActor;
class AStoryPlaceActor;
class UPointLightComponent;

/** 골목 끝의 문밖 큰길을 지나는 사람들. 피란민이 드문드문 지나다가, 때가 되면 임금의 행렬이 지나간다. */
UCLASS()
class AProcessionActor : public AActor
{
	GENERATED_BODY()

public:

	AProcessionActor();

	/** 큰길의 자리를 장소에서 찾아 사람들을 만들어 둔다. */
	void Begin(const AStoryPlaceActor& Place);

	/** 임금의 행렬을 지나가게 한다. 한 번만 지나가고, 다시 불러도 아무 일도 없다. */
	void CallRoyalParty();

	/** 임금이 문 앞을 지날 때까지 남은 시간. 이미 지났거나 부르지 않았으면 0 */
	float GetSecondsUntilKing() const;

	/** 행렬을 바라볼 때 눈을 둘 자리. 문 앞을 지나는 동안에는 임금을 따라간다. */
	FVector GetWatchPoint() const;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	struct FWalker
	{
		AStoryPersonActor* Person = nullptr;
		/** 든 불이 없으면 비어 있다. */
		UPointLightComponent* Lamp = nullptr;
		float Candela = 0.0f;
		/** 무리의 앞머리에서 뒤로 떨어진 거리와, 길 가운데에서 오른쪽으로 비킨 거리 */
		float Back = 0.0f;
		float Side = 0.0f;
	};
	/** 함께 걷는 한 무리 */
	struct FParty
	{
		TArray<FWalker> Walkers;
		bool bWalking = false;
		/** 앞머리가 길의 처음부터 걸어온 거리 */
		float Head = 0.0f;
	};

	void AddWalker(FParty& Party, const FString& PersonId, float Back, float Side);
	void StartParty(FParty& Party);
	void MoveParty(FParty& Party, float DeltaTime);

	/** 무리들이 가리키는 사람과 불빛을 붙들어 둔다. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AStoryPersonActor>> People;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> Lamps;

	FParty RoyalParty;
	TArray<FParty> TownParties;
	FStoryRoad Road;

	int32 NextTownParty = 0;
	float TownWaitSeconds = 3.0f;
	bool bRoyalCalled = false;
};
