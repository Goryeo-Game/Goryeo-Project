#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
class UObject;
class UTexture2D;
struct FPlaceSurface;

/**
 * 장소의 재질을 만든다.
 * 지금은 편집기에서 실행할 때 질감 파일로 재질을 바로 만든다. 배포하기 전에는 에셋으로 옮겨야 한다.
 */
namespace PlaceMaterials
{
	UMaterialInstanceDynamic* Create(UObject* Outer, const FPlaceSurface& Surface);

	/** SceneData 폴더의 그림을 화면에 쓸 수 있게 읽는다. 파일이 없으면 nullptr을 돌려준다. */
	UTexture2D* LoadPicture(const FString& RelativePath);
}
