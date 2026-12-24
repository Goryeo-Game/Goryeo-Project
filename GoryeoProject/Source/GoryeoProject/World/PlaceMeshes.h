#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UObject;
class UStaticMesh;
struct FPlaceMesh;

/** 장면 파일에 적힌 모양을 Unreal의 메시로 만든다. */
namespace PlaceMeshes
{
	/** 모양이 잘못되어 있으면 nullptr을 돌려준다. */
	UStaticMesh* Build(UObject* Outer, const FPlaceMesh& Source, UMaterialInterface* Material);
}
