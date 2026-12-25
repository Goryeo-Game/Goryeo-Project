#pragma once

#include "CoreMinimal.h"
#include "Story/StorySceneActor.h"
#include "World/StoryRoad.h"
#include "YeoriEveningActor.generated.h"

class AFieldPeopleActor;
class AFootprintTrailActor;
class UPointLightComponent;

/** 여리참의 저녁. 눈보라 속에서 끝쇠의 발자국을 따라 숲을 지난다. 맨 뒤의 한 사람을 데리러 돌아갈지는 플레이어가 정한다. */
UCLASS()
class AYeoriEveningActor : public AStorySceneActor
{
	GENERATED_BODY()

protected:

	virtual void SetUpScene() override;
	virtual void UpdateScene(float DeltaTime) override;
	virtual FText GetSceneTitle() const override;
	virtual FText GetSpeakerName(const FString& SpeakerId) const override;
	virtual FVector FindMouth(const FString& SpeakerId) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class EPhase : uint8
	{
		Walk,
		/** 횃불을 든 거란 군사들이 지나간다. */
		Patrol,
		WalkAgain,
		/** 한 사람이 없는 것을 알고 멈춰 섰다. */
		Count,
		/** 되돌아가 찾는다. */
		Search,
		/** 찾은 사람을 부축해 함께 걷는다. */
		Together,
		/** 찾지 않고 간다. 끝쇠가 혼자 되돌아갔다. */
		WithoutGuide,
		Rest
	};

	struct FFollower
	{
		int32 PersonIndex = INDEX_NONE;
		/** 플레이어보다 뒤로 떨어진 거리 */
		float Behind = 0.0f;
		float Along = 0.0f;
	};

	void EnterPhase(EPhase NewPhase);
	void AddPeople();
	void AddPatrol();
	void UpdatePlayerAlong();
	void UpdateGuide(float DeltaTime);
	void UpdateFollowers(float DeltaTime);
	/** 길 위의 한 자리로 사람을 옮기고 발자국을 찍는다. 실제로 걸은 거리를 돌려준다. */
	void WalkPersonTo(int32 PersonIndex, float& Along, float WantedAlong, float Speed, float DeltaTime);
	FVector GetRoadPoint(float Along, float& OutYaw) const;
	void UpdateStray(float DeltaTime);
	void UpdatePatrol(float DeltaTime);
	void UpdateCount();
	void UpdateSearch(float DeltaTime);
	void UpdateRest();
	void SettleAtRock();
	void SetEveryoneStanding(bool bStanding);
	void RefreshObjectives();

	UPROPERTY(Transient)
	TObjectPtr<AFieldPeopleActor> People;

	UPROPERTY(Transient)
	TObjectPtr<AFootprintTrailActor> Footprints;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> TorchLights;

	FStoryRoad Road;
	EPhase Phase = EPhase::Walk;
	float PhaseSeconds = 0.0f;
	/** 플레이어가 길의 어디쯤에 있는지와, 길에서 벗어난 거리 */
	float PlayerAlong = 0.0f;
	float PlayerAside = 0.0f;

	int32 GuideIndex = INDEX_NONE;
	float GuideAlong = 0.0f;
	bool bGuideAway = false;
	TArray<FFollower> Followers;
	int32 HandolIndex = INDEX_NONE;
	int32 SeatedOldIndex = INDEX_NONE;
	int32 WalkingOldIndex = INDEX_NONE;

	TArray<int32> PatrolIndices;
	/** 횃불과 같은 차례. 횃불을 들지 않은 군사는 없다. */
	TArray<int32> TorchHolders;
	float ExposedSeconds = 0.0f;
	bool bStoneThrown = false;
	FVector LastPlayerFeet = FVector::ZeroVector;

	bool bQuietAsked = false;
	float StraySeconds = 0.0f;
	float StrayCallWait = 0.0f;
	float CallTimeLeft = 0.0f;
	bool bFoundTold = false;
	bool bNameTold = false;
	bool bLateTold = false;
	bool bScoutCame = false;
	bool bCountAsked = false;
	int32 ScoutIndex = INDEX_NONE;
};
