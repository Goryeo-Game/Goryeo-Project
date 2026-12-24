#pragma once

#include "CoreMinimal.h"

/** 표면 하나의 질감과 성질 */
struct FPlaceSurface
{
	FString Name;
	FString TextureName;
	FLinearColor Tint = FLinearColor::White;
	float RoughnessScale = 1.0f;
	/** 위를 보는 면에 쌓이는 눈의 양 (0이면 없음) */
	float Snow = 0.0f;
	/** 스스로 내는 빛 */
	float Emissive = 0.0f;
	float Bump = 1.0f;
	/** 0이면 흙이나 천, 1이면 쇠 */
	float Metallic = 0.0f;
	/** 빛이 살짝 스며드는 살갗인지 여부 */
	bool bSkin = false;
};

/** 같은 모양을 여러 곳에 놓는 묶음 */
struct FPlaceMesh
{
	FString Name;
	int32 SurfaceIndex = 0;
	bool bFlicker = false;
	bool bCastShadow = true;
	TArray<FVector3f> Positions;
	TArray<FVector3f> Normals;
	/** xyz는 접선, w는 종법선의 방향 */
	TArray<FVector4f> Tangents;
	TArray<FVector2f> UVs;
	TArray<uint32> Indices;
	TArray<FTransform> Instances;
};

struct FPlaceLight
{
	FVector Location = FVector::ZeroVector;
	FLinearColor Color = FLinearColor::White;
	float Candela = 1.0f;
	float Radius = 500.0f;
	float Flicker = 0.0f;
	float SourceRadius = 4.0f;
	bool bCastShadow = false;
};

/** 플레이어와 증언자가 설 자리 */
struct FPlaceMark
{
	FString Name;
	FVector Location = FVector::ZeroVector;
	float Yaw = 0.0f;
};

/** 장면 파일 하나에 담긴 장소 */
struct FStoryPlaceData
{
	TArray<FPlaceSurface> Surfaces;
	TArray<FPlaceMesh> Meshes;
	/** 크기는 배율이 아니라 cm */
	TArray<FTransform> SolidBoxes;
	TArray<FPlaceLight> Lights;
	TArray<FPlaceMark> Marks;

	bool LoadFromFile(const FString& FilePath);
};
