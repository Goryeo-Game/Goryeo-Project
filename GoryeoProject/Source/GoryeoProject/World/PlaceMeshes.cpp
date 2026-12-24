#include "World/PlaceMeshes.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "World/StoryPlaceData.h"

UStaticMesh* PlaceMeshes::Build(UObject* Outer, const FPlaceMesh& Source, UMaterialInterface* Material)
{
	const int32 VertexCount = Source.Positions.Num();
	const int32 TriangleCount = Source.Indices.Num() / 3;
	if (VertexCount == 0 || TriangleCount == 0 || Source.Normals.Num() != VertexCount
		|| Source.Tangents.Num() != VertexCount || Source.UVs.Num() != VertexCount)
	{
		return nullptr;
	}

	FMeshDescription Description;
	FStaticMeshAttributes Attributes(Description);
	Attributes.Register();
	Description.ReserveNewVertices(VertexCount);
	Description.ReserveNewVertexInstances(VertexCount);
	Description.ReserveNewTriangles(TriangleCount);

	const FName SlotName(TEXT("Surface"));
	const FPolygonGroupID GroupId = Description.CreatePolygonGroup();
	Attributes.GetPolygonGroupMaterialSlotNames().Set(GroupId, SlotName);

	TVertexAttributesRef<FVector3f> Positions = Attributes.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Normals = Attributes.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector3f> Tangents = Attributes.GetVertexInstanceTangents();
	TVertexInstanceAttributesRef<float> BinormalSigns = Attributes.GetVertexInstanceBinormalSigns();
	TVertexInstanceAttributesRef<FVector2f> UVs = Attributes.GetVertexInstanceUVs();

	// 사람은 얼굴과 고개의 움직임을 나머지 UV 자리에 담는다.
	constexpr int32 MotionChannelCount = FPlaceMesh::MotionFloatCount / 2;
	const bool bHasMotion = Source.Motion.Num() == VertexCount * FPlaceMesh::MotionFloatCount;
	if (bHasMotion)
	{
		UVs.SetNumChannels(1 + MotionChannelCount);
	}

	TArray<FVertexInstanceID> InstanceIds;
	InstanceIds.Reserve(VertexCount);
	for (int32 Index = 0; Index < VertexCount; ++Index)
	{
		const FVertexID VertexId = Description.CreateVertex();
		Positions.Set(VertexId, Source.Positions[Index]);

		const FVertexInstanceID InstanceId = Description.CreateVertexInstance(VertexId);
		const FVector4f& Tangent = Source.Tangents[Index];
		Normals.Set(InstanceId, Source.Normals[Index]);
		Tangents.Set(InstanceId, FVector3f(Tangent.X, Tangent.Y, Tangent.Z));
		BinormalSigns.Set(InstanceId, Tangent.W);
		UVs.Set(InstanceId, 0, Source.UVs[Index]);
		if (bHasMotion)
		{
			const float* Motion = Source.Motion.GetData() + Index * FPlaceMesh::MotionFloatCount;
			for (int32 Channel = 0; Channel < MotionChannelCount; ++Channel)
			{
				UVs.Set(InstanceId, 1 + Channel, FVector2f(Motion[Channel * 2], Motion[Channel * 2 + 1]));
			}
		}
		InstanceIds.Add(InstanceId);
	}

	for (int32 Triangle = 0; Triangle < TriangleCount; ++Triangle)
	{
		TArray<FVertexInstanceID, TInlineAllocator<3>> Corners;
		for (int32 Corner = 0; Corner < 3; ++Corner)
		{
			const int32 VertexIndex = static_cast<int32>(Source.Indices[Triangle * 3 + Corner]);
			if (!InstanceIds.IsValidIndex(VertexIndex))
			{
				return nullptr;
			}
			Corners.Add(InstanceIds[VertexIndex]);
		}
		Description.CreateTriangle(GroupId, Corners);
	}

	UStaticMesh* Mesh = NewObject<UStaticMesh>(Outer, NAME_None, RF_Transient);
	FStaticMaterial Slot;
	Slot.MaterialInterface = Material;
	Slot.MaterialSlotName = SlotName;
	Mesh->GetStaticMaterials().Add(Slot);
	// 사람은 머리카락이 수십만 조각이라 레이 트레이싱 메모리를 많이 쓴다. 빛 반사 계산에서만 빼고, 그림자는 그대로 진다.
	Mesh->bSupportRayTracing = !bHasMotion;

	UStaticMesh::FBuildMeshDescriptionsParams Params;
	Params.bFastBuild = true;
	Params.bCommitMeshDescription = false;
	Params.bMarkPackageDirty = false;
	const TArray<const FMeshDescription*> Descriptions = { &Description };
	return Mesh->BuildFromMeshDescriptions(Descriptions, Params) ? Mesh : nullptr;
}
