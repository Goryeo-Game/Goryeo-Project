#include "World/StoryRopes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "World/PlaceMaterials.h"
#include "World/StoryPlaceData.h"

namespace StoryRopeSettings
{
	constexpr int32 SegmentsPerSpan = 9;
	constexpr double Thickness = 2.1;
}

namespace StoryRopes
{
	const FVector WaistKnot(-17.0, 0.0, 99.0);
	const FVector Wrists(25.0, 0.0, 94.0);

	UInstancedStaticMeshComponent* MakeComponent(AActor& Owner)
	{
		FPlaceSurface RopeSurface;
		RopeSurface.Name = TEXT("rope");
		RopeSurface.TextureName = TEXT("hemp");
		RopeSurface.Tint = FLinearColor(1.05f, 0.86f, 0.58f);

		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(&Owner);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(Owner.GetRootComponent());
		Component->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		Component->SetMaterial(0, PlaceMaterials::Create(&Owner, RopeSurface));
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->RegisterComponent();
		Owner.AddInstanceComponent(Component);
		return Component;
	}

	void Update(UInstancedStaticMeshComponent& Component, const TArray<FRopeSpan>& Spans, double GroundHeight)
	{
		using namespace StoryRopeSettings;

		TArray<FTransform> Segments;
		Segments.Reserve(Spans.Num() * SegmentsPerSpan);
		for (const FRopeSpan& Span : Spans)
		{
			FVector Previous = Span.Start;
			for (int32 Step = 1; Step <= SegmentsPerSpan; ++Step)
			{
				const double Amount = static_cast<double>(Step) / SegmentsPerSpan;
				FVector Next = FMath::Lerp(Span.Start, Span.End, Amount);
				Next.Z = FMath::Max(Next.Z - 4.0 * Span.Sag * Amount * (1.0 - Amount), GroundHeight + Thickness);
				const FVector Along = Next - Previous;
				const double SegmentLength = FMath::Max(Along.Size(), 0.1);
				// 원기둥은 높이와 지름이 모두 100cm이다. 마디가 벌어져 보이지 않게 조금 길게 놓는다.
				Segments.Emplace(FRotationMatrix::MakeFromZ(Along).ToQuat(), (Previous + Next) * 0.5, FVector(Thickness * 0.01, Thickness * 0.01, (SegmentLength + Thickness * 0.5) * 0.01));
				Previous = Next;
			}
		}

		if (Component.GetInstanceCount() != Segments.Num())
		{
			Component.ClearInstances();
			Component.AddInstances(Segments, false, true);
			return;
		}
		if (!Segments.IsEmpty())
		{
			Component.BatchUpdateInstancesTransforms(0, Segments, true, true, true);
		}
	}
}
