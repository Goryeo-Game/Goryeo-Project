#pragma once

#include "CoreMinimal.h"
#include "WitnessTypes.generated.h"

/** 증언을 기록책에 남기는 방법 */
UENUM(BlueprintType)
enum class ERecordChoice : uint8
{
	/** 적지 않는다 */
	None,
	/** 들은 그대로 적는다 */
	Plain,
	/** 이름을 가리고 적는다. 위험한 진실에서만 고를 수 있다. */
	Masked
};

/** 증언자 한 명의 정보와 들려주는 이야기 */
USTRUCT(BlueprintType)
struct FWitnessTestimony
{
	GENERATED_BODY()

	/** 기록과 저장에 쓰는 고유 이름. 한 번 정하면 바꾸지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony")
	FName WitnessId;

	/** 화면에 보이는 이름 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony")
	FText DisplayName;

	/** 사료에 나오는 실존 인물인지 여부. 대사는 모두 지어낸 것이다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony")
	bool bHistoricalFigure = false;

	/** 차례대로 들려주는 말 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony", meta=(MultiLine="true"))
	TArray<FText> Lines;

	/** 그대로 적으면 증언자가 위험해지는 이야기인지 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record")
	bool bDangerousTruth = false;

	/** 그대로 적었을 때 책에 남는 글 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record", meta=(MultiLine="true"))
	FText PlainRecord;

	/** 이름을 가리고 적었을 때 책에 남는 글 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record", meta=(MultiLine="true", EditCondition="bDangerousTruth"))
	FText MaskedRecord;

	/** 투구나 갓까지 더한 키 (cm). 머리 위 표시의 높이를 정한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="50"))
	float StandingHeight = 160.0f;

	/** 시험용 도형의 색 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Prototype")
	FLinearColor PlaceholderColor = FLinearColor(0.4f, 0.4f, 0.4f);
};
