#pragma once

#include "CoreMinimal.h"

class AActor;
class UInstancedStaticMeshComponent;

/** 두 자리 사이에 늘어진 줄 하나 */
struct FRopeSpan
{
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	/** 가운데가 아래로 처진 정도 (cm) */
	float Sag = 11.0f;
};

/** 사람들을 묶은 삼줄을 짧은 원기둥을 이어 그린다. */
namespace StoryRopes
{
	/** 서 있는 사람의 허리 뒤 매듭과 묶인 손목의 자리. 그 사람을 기준으로 한 cm */
	extern const FVector WaistKnot;
	extern const FVector Wrists;

	UInstancedStaticMeshComponent* MakeComponent(AActor& Owner);

	/** 줄을 지금 자리에 맞춘다. 바닥 아래로는 내려가지 않는다. */
	void Update(UInstancedStaticMeshComponent& Component, const TArray<FRopeSpan>& Spans, double GroundHeight);
}
