#pragma once

#include "CoreMinimal.h"

/** 해설 한 마디. 목소리 파일이 없으면 글자 수에 맞춰 화면에 머문다. */
struct FPrologueLine
{
	FText Text;
	FString VoiceName;
};

/** 그림 한 장이 장면 동안 움직이는 모습. 거리는 1920x1080 화면을 기준으로 한다. */
struct FPrologueMove
{
	double FromScale = 1.0;
	double ToScale = 1.0;
	FVector2D From = FVector2D::ZeroVector;
	FVector2D To = FVector2D::ZeroVector;
};

enum class EPrologueWeather : uint8
{
	Clear,
	Snow,
	/** 옆으로 몰아치는 눈과 낮게 깔린 눈안개 */
	Blizzard,
	/** 횃불에서 날리는 불티. 불빛에 따라 그림의 밝기도 흔들린다. */
	Embers
};

/** 지도 위에 나타나는 이름. 자리는 그림의 왼쪽 위가 (0, 0), 오른쪽 아래가 (1, 1)이다. */
struct FPrologueSite
{
	FText Name;
	FVector2D Location;
	float AppearSeconds = 0.0f;
	/** 성은 점을 찍고 오른쪽에 이름을 적는다. 나라와 강은 그 자리에 이름만 적는다. */
	bool bTown = true;
	bool bLargeName = false;
};

/** 지도 위에 붓으로 그어지는 진군로 */
struct FPrologueRoute
{
	TArray<FVector2D> Points;
	float StartSeconds = 0.0f;
	float DrawSeconds = 3.0f;
};

struct FPrologueShot
{
	/** SceneData/Prologue 폴더의 그림 이름. 뒤에 _back.jpg와 _front.png가 붙는다. */
	FString PictureName;
	FText YearLabel;
	TArray<FPrologueLine> Lines;
	FPrologueMove Back;
	FPrologueMove Front;
	EPrologueWeather Weather = EPrologueWeather::Clear;
	TArray<FPrologueSite> Sites;
	TArray<FPrologueRoute> Routes;
};

/** 게임을 시작할 때 전쟁이 어떻게 일어났는지 보여 주는 장면들 */
namespace PrologueShots
{
	TArray<FPrologueShot> GetKhitanWar();
}
