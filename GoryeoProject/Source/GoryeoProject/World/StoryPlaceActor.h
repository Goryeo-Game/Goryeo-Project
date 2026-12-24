#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StoryPlaceActor.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMesh;
struct FPlaceMesh;
struct FStoryPlaceData;

/** 장면 파일을 읽어 건물, 빛, 안개, 눈이 있는 장소를 세운다. */
UCLASS()
class AStoryPlaceActor : public AActor
{
	GENERATED_BODY()

public:

	AStoryPlaceActor();

	/** SceneData 폴더의 장면 파일로 장소를 세운다. */
	bool BuildPlace(const FString& SceneFileName);

	/** 장면 파일에 적힌 자리를 찾는다. */
	bool FindMark(const FString& MarkName, FTransform& OutTransform) const;

	virtual void Tick(float DeltaTime) override;

private:

	UStaticMesh* BuildMesh(const FPlaceMesh& Source, UMaterialInstanceDynamic* Material);
	void AddMeshes(const FStoryPlaceData& Data);
	void AddSolidBoxes(const FStoryPlaceData& Data);
	void AddLamps(const FStoryPlaceData& Data);
	void AddNightAir();
	void AddFallingSnow(UMaterialInstanceDynamic* SnowMaterial);
	void StartSounds(const FStoryPlaceData& Data);

	/** 템플릿 맵에 있던 해와 하늘을 없앤다. */
	void RemoveTemplateSky();

	void UpdateFlames(float Time);
	void UpdateFallingSnow(float Time);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SurfaceMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> FlickeringLights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> FlameComponents;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> SnowComponent;

	/** 흔들리는 불빛의 원래 밝기와 흔들리는 정도 */
	TArray<FVector2f> FlickerSettings;
	TArray<TArray<FTransform>> FlameBaseTransforms;

	/** xyz는 처음 자리, w는 떨어지는 빠르기 */
	TArray<FVector4f> SnowSeeds;
	TArray<FTransform> SnowTransforms;

	TMap<FString, FTransform> Marks;
	float SkyRemovalTimeLeft = 6.0f;
};
