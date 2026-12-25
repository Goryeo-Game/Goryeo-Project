#pragma once

#include "CoreMinimal.h"
#include "Story/StorySceneActor.h"
#include "YeoriDawnActor.generated.h"

class AArrowRainActor;
class AFieldPeopleActor;
class AGallopActor;

/** 여리참의 새벽. 안개 속에서 화살이 쏟아지는 동안 떨어진 칼을 주워 줄을 끊는다. */
UCLASS()
class AYeoriDawnActor : public AStorySceneActor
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
		/** 줄이 멈춰 있고, 안개 속에 누군가 서 있다. */
		Quiet,
		TakeCover,
		ReachKnife,
		CutSelf,
		CutOthers,
		/** 끝쇠가 길을 막아선다. */
		Argue,
		Follow
	};

	void EnterPhase(EPhase NewPhase);
	void AddPeople();
	void StartAttack();
	void UpdateArrows(float DeltaTime);
	void OnArrowsLanded();
	void UpdateQuiet();
	void UpdateCover();
	void UpdateKnife(float DeltaTime);
	void UpdateCutting(float DeltaTime);
	void SendRiders();
	void RefreshObjectives();
	/** 줄을 자르는 동안 나는 소리 */
	void PlaySawing(float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<AFieldPeopleActor> People;

	UPROPERTY(Transient)
	TObjectPtr<AArrowRainActor> Arrows;

	UPROPERTY(Transient)
	TObjectPtr<AGallopActor> Riders;

	/** 줄을 끊어 줄 사람 */
	struct FBound
	{
		int32 PersonIndex = INDEX_NONE;
		FText Prompt;
		const TCHAR* LineName = nullptr;
		bool bFree = false;
	};
	TArray<FBound> Bound;

	EPhase Phase = EPhase::Quiet;
	float PhaseSeconds = 0.0f;
	FVector StartLocation = FVector::ZeroVector;
	FVector CoverLocation = FVector::ZeroVector;
	FVector KnifeLocation = FVector::ZeroVector;

	TArray<int32> GuardIndices;
	int32 GuideIndex = INDEX_NONE;
	int32 CarriedIndex = INDEX_NONE;
	TArray<int32> FogRiders;
	TArray<int32> LaneRiders;
	int32 NextLane = 0;

	float VolleyTimeLeft = 0.0f;
	bool bArrowsFalling = false;
	bool bPulledDown = false;
	float RidersTimeLeft = 0.0f;
	float SawTimeLeft = 0.0f;
	int32 FreedCount = 0;
	bool bSoldiersCame = false;
};
