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

/** 증언자에게 물어보거나 해 줄 수 있는 말 하나 */
USTRUCT(BlueprintType)
struct FWitnessAsk
{
	GENERATED_BODY()

	/** '인물.묶음' 꼴의 고유 이름. 물어본 뒤에는 아는 것으로 남는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ask")
	FName AskId;

	/** 고르는 화면에 보이는 말 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ask")
	FText Prompt;

	/** 차례대로 들려주는 대답 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ask", meta=(MultiLine="true"))
	TArray<FText> Answer;

	/** 이것을 알아야 고를 수 있다. 비어 있으면 언제나 고를 수 있다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ask")
	FName RequiredKnowledge;

	/** 물을 수 있는 횟수를 쓰지 않는지 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Ask")
	bool bFree = false;
};

/** 들은 말에 따라 책의 글 끝에 더해지는 문장 */
USTRUCT(BlueprintType)
struct FRecordAddition
{
	GENERATED_BODY()

	/** 이 가운데 하나라도 알면 더해진다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record")
	TArray<FName> AnyOf;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record", meta=(MultiLine="true"))
	FText Text;

	/** 반대로, 하나도 모를 때 더해지는지 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record")
	bool bWhenMissing = false;

	/** 이름을 그대로 적을 때만 더해지는지 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record")
	bool bPlainOnly = false;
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

	/** 처음 말을 걸었을 때 차례대로 들려주는 말 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony", meta=(MultiLine="true"))
	TArray<FText> Lines;

	/** 이야기를 들은 뒤 물어보거나 해 줄 수 있는 말 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony")
	TArray<FWitnessAsk> Asks;

	/** 물을 수 있는 횟수 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony", meta=(ClampMin="0"))
	int32 AskLimit = 0;

	/** 헤어질 때 하는 말 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony", meta=(MultiLine="true"))
	TArray<FText> Farewell;

	/** 책에 남길 사람으로 고를 수 있는지. 다시 만난 사람의 뒷이야기는 고르지 않는다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record")
	bool bForRecord = true;

	/** 그대로 적으면 증언자가 위험해지는 이야기인지 여부 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record")
	bool bDangerousTruth = false;

	/** 그대로 적었을 때 책에 남는 글 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record", meta=(MultiLine="true"))
	FText PlainRecord;

	/** 이름을 가리고 적었을 때 책에 남는 글 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record", meta=(MultiLine="true", EditCondition="bDangerousTruth"))
	FText MaskedRecord;

	/** 들은 말에 따라 위의 글에 더해지는 문장들 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Record")
	TArray<FRecordAddition> RecordAdditions;

	/** 투구나 갓까지 더한 키 (cm). 머리 위 표시의 높이를 정한다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Appearance", meta=(ClampMin="50"))
	float StandingHeight = 160.0f;

	/** 시험용 도형의 색 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Prototype")
	FLinearColor PlaceholderColor = FLinearColor(0.4f, 0.4f, 0.4f);

	/** 아는 것에 맞춰 책에 남을 글을 만든다. */
	FText MakeRecordText(ERecordChoice Method, const TSet<FName>& Knowledge) const;
};
