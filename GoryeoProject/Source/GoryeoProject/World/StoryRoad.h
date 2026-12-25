#pragma once

#include "CoreMinimal.h"

class AStoryPlaceActor;

/** 장면 파일에 Road_0, Road_1, …로 적힌 자리를 이은 길 */
struct FStoryRoad
{
	void Read(const AStoryPlaceActor& Place);

	bool IsEmpty() const { return Points.Num() < 2; }
	float GetLength() const { return Length; }

	/** 길을 따라 Distance만큼 간 자리와 나아가는 쪽 */
	void FindPoint(float Distance, FVector& OutLocation, FVector& OutDirection) const;

private:

	TArray<FVector> Points;
	float Length = 0.0f;
};
