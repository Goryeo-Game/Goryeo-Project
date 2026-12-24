#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Testimony/WitnessTypes.h"
#include "WitnessActor.generated.h"

class UStaticMeshComponent;

/** 다가가서 이야기를 들을 수 있는 증언자. 지금은 단순한 도형으로 보인다. */
UCLASS()
class AWitnessActor : public AActor
{
	GENERATED_BODY()

public:

	AWitnessActor();

	const FWitnessTestimony& GetTestimony() const { return Testimony; }

	void SetTestimony(const FWitnessTestimony& NewTestimony);

protected:

	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Testimony")
	FWitnessTestimony Testimony;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

private:

	void ApplyPlaceholderColor();
};
