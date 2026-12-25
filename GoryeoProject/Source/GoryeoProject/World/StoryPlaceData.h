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

	/**
	 * 정점마다 10개씩. 사람에게만 있다.
	 * 눈을 감을 때의 이동 3, 입을 벌릴 때의 이동 3, 고개를 따라 도는 정도 1, 목에서 잰 자리 3
	 */
	static constexpr int32 MotionFloatCount = 10;
	TArray<float> Motion;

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

/** 언제나 카메라를 바라보는 움직이는 그림. 불길이나 연기 하나다. */
struct FPlaceSprite
{
	bool bSmoke = false;
	/** 불빛 대신 아침 빛을 받는 옅은 연기 */
	bool bDaylight = false;
	/** 그림의 아래쪽 가운데 */
	FVector Location = FVector::ZeroVector;
	float Width = 100.0f;
	float Height = 100.0f;
	/** 그림을 어디서부터 돌리는지 (0~1). 불길이 모두 똑같이 움직이지 않게 한다. */
	float Phase = 0.0f;
};

/** 하늘과 공기, 날리는 것의 분위기 */
enum class EPlaceAmbience : int32
{
	SnowyNight = 0,
	Burning = 1,
	/** 불이 꺼진 뒤의 흐린 아침 */
	AshenMorning = 2,
	/** 몇 걸음 앞이 겨우 보이는 안개 낀 새벽 */
	FoggyDawn = 3,
	/** 해가 지고 눈보라가 치는 저녁 */
	SnowstormDusk = 4
};

/** 플레이어와 증언자가 설 자리 */
struct FPlaceMark
{
	FString Name;
	FVector Location = FVector::ZeroVector;
	float Yaw = 0.0f;
};

/** 연기가 짙게 고인 자리 */
struct FPlaceSmokeZone
{
	FVector Location = FVector::ZeroVector;
	float Radius = 0.0f;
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
	TArray<FPlaceSprite> Sprites;
	TArray<FPlaceSmokeZone> SmokeZones;

	/**
	 * 함께 사라지는 빛, 그림, 막힌 자리의 묶음 번호. 0은 늘 있는 것이다.
	 * 각각 Lights, Sprites, SolidBoxes와 같은 순서이며, 묶음이 없는 장소에서는 비어 있다.
	 */
	TArray<int32> LightGroups;
	TArray<int32> SpriteGroups;
	TArray<int32> SolidGroups;
	EPlaceAmbience Ambience = EPlaceAmbience::SnowyNight;

	bool LoadFromFile(const FString& FilePath);
};
