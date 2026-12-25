#pragma once

#include "CoreMinimal.h"

/** 시작 화면에서 고를 수 있는 장면. 이야기의 차례대로 적는다. */
enum class EStoryScene : uint8
{
	Departure,
	Burning,
	Morning,
	MarchFirstDay,
	MarchFirstNight,
	MarchSecondDay,
	MarchSecondNight,
	MarchThirdDay,
	MarchThirdNight,
	MarchLastMorning,
	YeoriDawn,
	YeoriNoon,
	YeoriEvening
};

struct FStorySceneInfo
{
	EStoryScene Scene = EStoryScene::Departure;
	/** 여러 장면을 묶는 이야기의 이름 */
	FText EpisodeName;
	FText SceneName;
	FText Summary;
	/** SceneData/Menu 폴더의 배경 그림 */
	FString PictureFile;
};

/** 고른 장면보다 앞에서 있었던 일 */
struct FEarlierStory
{
	/** 끝까지 이야기를 들은 사람들 */
	TArray<FName> HeardWitnessIds;
	/** 물어본 말과 겪은 일 */
	TArray<FName> Knowledge;
};

namespace StoryScenes
{
	TArray<FStorySceneInfo> GetAll();

	/**
	 * 앞의 장면들을 거쳐 온 것처럼 채울 일들.
	 * bAskedMuch가 참이면 많이 물어보고 이웃을 모두 구한 것으로, 거짓이면 이야기에 꼭 필요한 일만 겪은 것으로 한다.
	 */
	FEarlierStory GetEarlierStory(EStoryScene Scene, bool bAskedMuch);
}
