#pragma once

#include "CoreMinimal.h"
#include "Testimony/WitnessTypes.h"

/** 에피소드 1-1, 1010년에서 1011년으로 넘어가는 겨울 개경에서 만나는 증언자들 */
namespace GaegyeongWitnesses
{
	/** 임금이 도성을 떠나는 밤에 만나는 네 사람의 증언 */
	TArray<FWitnessTestimony> GetNightOfDeparture();

	/** 불이 꺼진 뒤에 다시 만나는 사람들. 불타는 골목에서 구하지 못한 이웃은 들어 있지 않다. */
	TArray<FWitnessTestimony> GetMorningAfter(const TSet<FName>& Knowledge);
}
