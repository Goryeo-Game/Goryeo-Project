#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StoryPlaceActor.generated.h"

class AStoryPersonActor;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
struct FStoryPlaceData;

/** 장면 파일을 읽어 건물, 빛, 안개, 눈이나 불길이 있는 장소를 세운다. */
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

	/** 묶음 번호가 같은 불길, 빛, 막힌 자리를 함께 켜고 끈다. */
	void SetGroupActive(int32 Group, bool bNewActive);

	/** 따로 움직일 수 있는 물건을 찾는다. 이름은 장면 파일의 prop_ 뒤에 적힌 것과 같다. */
	UStaticMeshComponent* FindProp(const FString& PropName) const;

	/** 이 장소에 서 있는 사람을 찾는다. */
	AStoryPersonActor* FindPerson(const FString& PersonId) const;

	/** 이 자리의 연기가 얼마나 짙은지 (0~1) */
	float GetSmokeDensity(const FVector& WorldLocation) const;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	void AddMeshes(const FStoryPlaceData& Data);
	void AddPeople(const FStoryPlaceData& Data);
	void AddSolidBoxes(const FStoryPlaceData& Data);
	void AddLamps(const FStoryPlaceData& Data);
	void AddSprites(const FStoryPlaceData& Data);
	void AddAir(const FStoryPlaceData& Data);

	/** 눈이나 불티처럼 플레이어를 따라다니며 날리는 작은 조각들 */
	struct FDrift
	{
		/** 날리는 범위 (cm) */
		FVector Area = FVector(1700.0, 1700.0, 800.0);
		/** 바람에 밀리는 빠르기 (cm/s). 위아래 빠르기는 조각마다 다르다. */
		FVector2D Wind = FVector2D(34.0, -21.0);
		double SwayDistance = 22.0;
		/** xyz는 처음 자리, w는 떨어지는 빠르기. 위로 오르면 음수 */
		TArray<FVector4f> Seeds;
		TArray<FTransform> Transforms;
	};
	/** 빠르기와 크기는 (가장 작은 값, 가장 큰 값) */
	void AddDrift(FDrift&& Drift, int32 PieceCount, const FVector2f& FallSpeed, const FVector2f& PieceScale, UMaterialInstanceDynamic* Material);
	UMaterialInstanceDynamic* FindSurfaceMaterial(const FStoryPlaceData& Data, const TCHAR* SurfaceName) const;
	void StartSounds(const FStoryPlaceData& Data);
	void AddToGroup(const TArray<int32>& GroupNumbers, int32 Index, USceneComponent* Component);

	/** 템플릿 맵에 있던 해와 하늘을 없앤다. */
	void RemoveTemplateSky();

	void UpdateFlames(float Time);
	void UpdateDrifts(float Time);
	void UpdateSprites();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SurfaceMaterials;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> FlickeringLights;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AStoryPersonActor>> People;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> FlameComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> DriftComponents;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> SpriteComponents;

	/** 흔들리는 불빛의 원래 밝기와 흔들리는 정도 */
	TArray<FVector2f> FlickerSettings;
	TArray<TArray<FTransform>> FlameBaseTransforms;

	/** DriftComponents와 같은 순서 */
	TArray<FDrift> Drifts;

	TMap<FString, FTransform> Marks;

	/** 부품은 이 액터가 붙들고 있다. */
	TMap<int32, TArray<TWeakObjectPtr<USceneComponent>>> Groups;
	TMap<FString, TWeakObjectPtr<UStaticMeshComponent>> Props;

	/** xyz는 자리, w는 반지름 */
	TArray<FVector4> SmokeZones;
	float SkyRemovalTimeLeft = 6.0f;
};
