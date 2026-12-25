#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FieldPeopleActor.generated.h"

class AStoryPersonActor;
class UInstancedStaticMeshComponent;

/** 들판과 숲에 있는 사람들. 무릎을 꿇거나 일어서고, 정해 준 길을 따라 달리고, 줄에 묶여 있다. */
UCLASS()
class AFieldPeopleActor : public AActor
{
	GENERATED_BODY()

public:

	AFieldPeopleActor();

	/** SpeakerId는 이 사람이 말할 때 쓰는 이름이다. 비어 있으면 사람의 이름을 그대로 쓴다. */
	int32 AddPerson(const FString& PersonId, const FVector& Location, float Yaw, bool bStanding, const FString& SpeakerId = FString());

	void SetStanding(int32 Index, bool bStanding);
	void SetHidden(int32 Index, bool bNewHidden);
	void SetPlace(int32 Index, const FVector& Location, float Yaw);
	void FaceToward(int32 Index, const FVector& Target);
	/** 정해진 자리까지 한 틱만큼 걷는다. 길을 부르는 쪽에서 정할 때 쓴다. */
	void Walk(int32 Index, const FVector& Location, float Yaw);

	/** 일어서서 길을 따라 간다. bVanish이면 끝에 닿은 뒤 사라진다. */
	void Go(int32 Index, const TArray<FVector>& Path, float Speed, bool bVanish);
	void Stop(int32 Index);
	/** 가던 사람들이 모두 멈추어 엎드리거나, 다시 일어나 간다. */
	void SetDucking(bool bNewDucking) { bDucking = bNewDucking; }

	/** 업힌 사람은 업은 사람을 따라다닌다. */
	void Carry(int32 CarrierIndex, int32 CarriedIndex);

	/** 앞사람의 허리와 뒷사람의 손목을 줄로 잇는다. */
	void Tie(int32 FrontIndex, int32 BackIndex);
	/** 플레이어와 이어진 줄. 앞이나 뒤에 INDEX_NONE을 준다. */
	void Untie(int32 Index);
	void UntiePlayer();
	void SetPlayerFeet(const FVector& Feet, float Yaw);
	/** 손목에 감긴 줄까지 없앤다. */
	void FreeHands(int32 Index);

	bool IsMoving(int32 Index) const;
	bool IsHidden(int32 Index) const;
	FVector GetPlace(int32 Index) const;
	FVector GetMouth(int32 Index) const;
	/** 이 이름으로 말하는 첫 번째 사람. 없으면 INDEX_NONE */
	int32 FindSpeaker(const FString& SpeakerId) const;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	struct FFieldPerson
	{
		AStoryPersonActor* Model = nullptr;
		FVector Location = FVector::ZeroVector;
		float Yaw = 0.0f;
		float WantedYaw = 0.0f;
		/** 일어선 정도. 0이면 무릎을 꿇었고, 1이면 다 일어섰다. */
		float Height = 1.0f;
		bool bWantsStanding = true;
		bool bHidden = false;
		int32 CarrierIndex = INDEX_NONE;

		TArray<FVector> Path;
		float Speed = 0.0f;
		bool bVanish = false;
	};

	struct FTie
	{
		int32 Front = INDEX_NONE;
		int32 Back = INDEX_NONE;
	};

	AStoryPersonActor* SpawnPerson(const FString& PersonId);
	void UpdatePerson(FFieldPerson& Person, float DeltaTime);
	/** 지금 자세에 맞는 높이로 그 자리에 놓는다. */
	void ShowPerson(const FFieldPerson& Person, float StepDistance) const;
	void UpdateRopes();
	FVector FindKnot(int32 Index, const FVector& Knot) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AStoryPersonActor>> Models;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Ropes;

	TArray<FFieldPerson> People;
	TArray<FTie> Ties;
	FTransform PlayerTransform = FTransform::Identity;
	bool bDucking = false;
};
