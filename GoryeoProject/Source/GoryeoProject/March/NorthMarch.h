#pragma once

#include "CoreMinimal.h"
#include "Testimony/WitnessTypes.h"

struct FPassingDaysScene;

/** 에피소드 1-2의 첫 장면 「끌려가는 길」의 차례. 낮에는 걷고, 밤에는 이름을 외운다. */
enum class EMarchStage : uint8
{
	FirstDay,
	FirstNight,
	SecondDay,
	SecondNight,
	ThirdDay,
	ThirdNight,
	/** 옆자리가 빈 채로 맞는 아침 */
	LastMorning,
	Count
};

/** 걷는 동안 들리는 말 */
struct FMarchLine
{
	/** 말하는 사람 */
	FString SpeakerId;
	/** 목소리 파일의 이름 */
	FString VoiceName;
	FText Text;
	/** 이만큼 걸었을 때 말한다. 0보다 작으면 정해진 일이 일어났을 때만 말한다. (cm) */
	float WalkedDistance = -1.0f;
};

/** 길가에서 스치는 물건. 밤에 외운 이름을 떠올리게 한다. */
struct FMarchHint
{
	FString MarkName;
	FText Title;
	FText Body;
};

/** 「끌려가는 길」의 대사와 글. 모두 지어낸 것이며, 전체 흐름은 docs/04_에피소드_1-2_이야기.md에 있다. */
namespace NorthMarch
{
	bool IsNight(EMarchStage Stage);
	FText GetTitle(EMarchStage Stage);

	/** 이때 이야기를 나눌 수 있는 사람들. WitnessId는 사람 이름 뒤에 며칠째인지를 붙인 것이다. */
	TArray<FWitnessTestimony> GetWitnesses(EMarchStage Stage, const TSet<FName>& Knowledge);

	/** 걸은 거리에 맞춰 들리는 말. 거리가 짧은 것부터 적혀 있다. */
	TArray<FMarchLine> GetLines(EMarchStage Stage);

	/** 말이 지나간 뒤, 줄이 팽팽해졌을 때처럼 정해진 일에 맞춰 하는 말 */
	FMarchLine GetEventLine(FName EventName);

	TArray<FMarchHint> GetHints(EMarchStage Stage);

	/** 이름을 들은 뒤에는 이름으로, 그 전에는 묶인 자리로 부른다. */
	FText GetSpeakerName(const FString& SpeakerId, const TSet<FName>& Knowledge);

	/** 이때로 넘어가기 전에 검은 화면에 적히는 글 */
	FPassingDaysScene GetPassage(EMarchStage Stage);

	/** 장면이 끝난 뒤의 글 */
	FPassingDaysScene GetClosing(const TSet<FName>& Knowledge);
}
