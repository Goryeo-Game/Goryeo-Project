#include "World/StoryRoad.h"
#include "World/StoryPlaceActor.h"

void FStoryRoad::Read(const AStoryPlaceActor& Place)
{
	Points.Reset();
	Length = 0.0f;
	FTransform RoadMark;
	while (Place.FindMark(FString::Printf(TEXT("Road_%d"), Points.Num()), RoadMark))
	{
		if (!Points.IsEmpty())
		{
			Length += static_cast<float>(FVector::Dist2D(Points.Last(), RoadMark.GetLocation()));
		}
		Points.Add(RoadMark.GetLocation());
	}
}

void FStoryRoad::FindPoint(float Distance, FVector& OutLocation, FVector& OutDirection) const
{
	if (IsEmpty())
	{
		OutLocation = FVector::ZeroVector;
		OutDirection = FVector::ForwardVector;
		return;
	}

	int32 Segment = 0;
	double DistanceLeft = Distance;
	double SegmentLength = FVector::Dist2D(Points[0], Points[1]);
	while (Segment < Points.Num() - 2 && DistanceLeft > SegmentLength)
	{
		DistanceLeft -= SegmentLength;
		++Segment;
		SegmentLength = FVector::Dist2D(Points[Segment], Points[Segment + 1]);
	}
	OutDirection = (Points[Segment + 1] - Points[Segment]).GetSafeNormal2D();
	OutLocation = Points[Segment] + OutDirection * DistanceLeft;

	// 꺾이는 자리에서 몸이 갑자기 돌지 않도록 다음 길 쪽으로 미리 조금씩 돌린다.
	if (Segment < Points.Num() - 2)
	{
		const FVector NextDirection = (Points[Segment + 2] - Points[Segment + 1]).GetSafeNormal2D();
		constexpr double TurnDistance = 220.0;
		const double TurnAmount = FMath::Clamp(1.0 - (SegmentLength - DistanceLeft) / TurnDistance, 0.0, 1.0);
		OutDirection = FMath::Lerp(OutDirection, NextDirection, TurnAmount).GetSafeNormal2D();
	}
}
