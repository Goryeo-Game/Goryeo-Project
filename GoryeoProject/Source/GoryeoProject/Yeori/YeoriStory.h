#pragma once

#include "CoreMinimal.h"
#include "Story/StorySceneActor.h"

struct FPassingDaysScene;

/** 에피소드 1-2의 두 번째 장면 「여리참의 하루」의 차례 */
enum class EYeoriStage : uint8
{
	/** 안개 속에서 화살이 날아온다. 떨어진 칼로 줄을 끊는다. */
	Dawn,
	/** 안개가 걷힌 들판에서 남은 사람들의 줄을 끊는다. */
	Noon,
	/** 눈보라 속에서 발자국을 따라 숲을 지난다. */
	Evening
};

/** 「여리참의 하루」의 대사와 글. 싸움이 있었다는 것만 사료에 있고, 사람과 대사는 모두 지어낸 것이다. */
namespace YeoriStory
{
	FText GetTitle(EYeoriStage Stage);

	/** 이름은 '말하는 사람_묶음_번호'이며, 목소리 파일의 이름과 같다. */
	FSceneLine GetLine(const TCHAR* LineName);

	/** 이름을 들은 뒤에는 이름으로 부른다. */
	FText GetSpeakerName(const FString& SpeakerId, const TSet<FName>& Knowledge);

	/** 이때로 넘어가기 전에 검은 화면에 적히는 글 */
	FPassingDaysScene GetPassage(EYeoriStage Stage);
	/** 하루가 끝난 뒤의 글. 사료에 남은 일과 지어낸 이야기를 나누어 알린다. */
	FPassingDaysScene GetClosing(const TSet<FName>& Knowledge);
}
