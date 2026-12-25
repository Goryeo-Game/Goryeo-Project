#pragma once

#include "CoreMinimal.h"
#include "Story/StorySceneActor.h"
#include "YeoriNoonActor.generated.h"

class AFieldPeopleActor;
class AGallopActor;

/** 여리참의 낮. 안개가 걷힌 들판에서 말 탄 군사들을 피해 가며 남은 사람들의 줄을 끊는다. */
UCLASS()
class AYeoriNoonActor : public AStorySceneActor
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

	/** 줄에 묶인 채 들판에 남은 사람 */
	struct FBound
	{
		int32 PersonIndex = INDEX_NONE;
		const TCHAR* LineName = nullptr;
		/** 한 번 마다하는 사람은 이 말을 먼저 하고, 다시 다가가야 줄을 내민다. */
		const TCHAR* RefusalName = nullptr;
		bool bRefused = false;
		bool bFree = false;
	};

	void AddPeople();
	void AddRiders();
	void UpdateSweep(float DeltaTime);
	void KnockDown();
	void UpdateCutting(float DeltaTime);
	void SendToForest(int32 PersonIndex, float Speed) const;
	void GatherAtForest();
	void UpdateForestEdge(float DeltaTime);
	void RefreshObjectives();
	int32 CountFree() const;

	UPROPERTY(Transient)
	TObjectPtr<AFieldPeopleActor> People;

	UPROPERTY(Transient)
	TObjectPtr<AGallopActor> Riders;

	TArray<FBound> Bound;
	int32 HandolIndex = INDEX_NONE;
	int32 BauIndex = INDEX_NONE;
	int32 GopdanIndex = INDEX_NONE;
	int32 GuideIndex = INDEX_NONE;
	int32 LastFreedPerson = INDEX_NONE;

	TArray<int32> SweepRiders;
	float SweepTimeLeft = 14.0f;
	int32 NextSweep = 0;
	bool bWarned = false;
	bool bKnockedThisSweep = false;
	bool bHorseExplained = false;
	bool bSoldiersSpoke = false;

	FVector EdgeLocation = FVector::ZeroVector;
	bool bGathered = false;
	bool bTrustTold = false;
	float SawTimeLeft = 0.0f;
};
