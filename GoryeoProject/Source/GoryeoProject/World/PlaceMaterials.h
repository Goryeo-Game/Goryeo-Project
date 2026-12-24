#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
class UObject;
class UTexture2D;
struct FPlaceSprite;
struct FPlaceSurface;

/**
 * 장소의 재질을 만든다.
 * 지금은 편집기에서 실행할 때 질감 파일로 재질을 바로 만든다. 배포하기 전에는 에셋으로 옮겨야 한다.
 */
namespace PlaceMaterials
{
	UMaterialInstanceDynamic* Create(UObject* Outer, const FPlaceSurface& Surface);

	/** 사람의 재질. 눈을 깜빡이고, 말하고, 고개를 돌릴 수 있다. PivotHeight는 땅에서 목까지의 높이(cm)다. */
	UMaterialInstanceDynamic* CreateForPerson(UObject* Outer, const FPlaceSurface& Surface, const FTransform& PersonTransform, float PivotHeight);

	/** 한 사람의 지금 표정과 자세 */
	struct FPersonMotion
	{
		/** 0이면 뜬 눈, 1이면 감은 눈 */
		float Blink = 0.0f;
		float Mouth = 0.0f;
		/** -1에서 1. 숨을 내쉬고 들이쉰 정도 */
		float Breath = 0.0f;
		/** 몸이 옆으로 기운 거리 (cm) */
		float Sway = 0.0f;
		/** 라디안. 위쪽과 그 사람의 오른쪽이 양수다. */
		float HeadYaw = 0.0f;
		float HeadPitch = 0.0f;
		float EyeYaw = 0.0f;
		float EyePitch = 0.0f;
		/** 두 걸음이 2파이다. */
		float WalkPhase = 0.0f;
		/** 0이면 서 있고, 1이면 걷는다. */
		float WalkAmount = 0.0f;
	};
	void SetPersonMotion(UMaterialInstanceDynamic& Material, const FPersonMotion& Motion);

	/** 그 사람이 바라보는 쪽을 알려 준다. 몸을 돌릴 때마다 불러야 한다. */
	void SetPersonFacing(UMaterialInstanceDynamic& Material, const FTransform& PersonTransform);

	/** 불길이나 연기의 움직이는 그림을 입힌 재질. 만들 수 없으면 nullptr을 돌려준다. */
	UMaterialInstanceDynamic* CreateSprite(UObject* Outer, const FPlaceSprite& Sprite);

	/** SceneData 폴더의 그림을 화면에 쓸 수 있게 읽는다. 파일이 없으면 nullptr을 돌려준다. */
	UTexture2D* LoadPicture(const FString& RelativePath);
}
