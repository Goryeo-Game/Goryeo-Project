#pragma once

#include "CoreMinimal.h"

class AGoryeoProjectCharacter;

/** C를 누르고 있는 동안 몸을 낮춘다. 눈높이가 내려가고 걸음이 느려진다. */
struct FLowStance
{
	void Begin(AGoryeoProjectCharacter* NewCharacter);
	/** bHoldLow이면 키를 누르지 않아도 몸을 낮춘다. */
	void Update(float DeltaTime, bool bHoldLow = false);

	/** 눈높이와 걸음을 처음으로 되돌린다. */
	void End();

	/** 몸을 낮춘 정도 (0~1) */
	float GetAmount() const { return Amount; }

private:

	TWeakObjectPtr<AGoryeoProjectCharacter> Character;
	float Amount = 0.0f;
	double StandingMeshHeight = 0.0;
	float StandingSpeed = 330.0f;
};
