#pragma once

#include "CoreMinimal.h"

/** 불타는 골목에서 구할 수 있는 이웃 한 사람 */
struct FRescueNeighbor
{
	/** 사람 파일, 자리, 목소리 파일이 모두 이 이름을 쓴다. 한 번 정하면 바꾸지 않는다. */
	FName NeighborId;
	FText DisplayName;
	/** 만나기 전에는 누구인지 모르므로 이 이름으로 보인다. */
	FText UnseenName;
	/** 도움을 부르는 말. 같은 말을 되풀이하지 않게 차례로 돌아간다. */
	TArray<FText> Calls;
	FText FoundLine;
	FText SafeLine;
	/** 데리고 나왔을 때와 끝내 만나지 못했을 때 남는 글 */
	FText SavedNote;
	FText LostNote;
	/** 이미 떠나고 없을 때 남는 글 */
	FText LeftNote;
	float WalkSpeed = 280.0f;
	/** 이 시간이 지나면 부르는 소리가 멎는다. (초) */
	float EnduranceSeconds = 240.0f;
	/** 이것을 알려 두었다면 이미 떠나고 없다. */
	FName AbsentIfKnown;
	/** 이 묶음의 불을 모두 꺼야 다가갈 수 있다. */
	TArray<int32> BlockingFires;
	/** 이야기 장면을 마쳐야 따라나선다. 부르는 말도, 버티는 시간도 없다. */
	bool bStoryPerson = false;
};

/** 골목에 흩어진 글 한 장 */
struct FRescuePaper
{
	FText Title;
	FText Body;
};

/** 이야기 장면의 말 한 마디. 목소리 파일의 이름은 이 말을 찾는 이름과 같다. */
struct FStoryLine
{
	FText SpeakerName;
	FText Text;
};

/** 불타는 골목의 사람들과 글. 모두 지어낸 것이다. */
namespace GaegyeongRescue
{
	TArray<FRescueNeighbor> GetNeighbors();
	TArray<FRescuePaper> GetPapers();
	TMap<FName, FStoryLine> GetStoryLines();
}
