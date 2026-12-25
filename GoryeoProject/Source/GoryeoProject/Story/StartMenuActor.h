#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Story/StoryScenes.h"
#include "StartMenuActor.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class UStartMenuWidget;
class UTestimonyListenerComponent;
enum class EStartMenuAction : uint8;

/** 시작 화면을 띄우고, 고른 것을 알린 다음 화면을 걷는다. */
UCLASS()
class AStartMenuActor : public AActor
{
	GENERATED_BODY()

public:

	AStartMenuActor();

	void Begin(AGoryeoProjectCharacter* NewCharacter);

	/** 처음부터 하기로 골라 화면이 다 어두워졌을 때 */
	FSimpleDelegate OnNewGame;
	/** 장면을 골라 화면이 다 어두워졌을 때. 이 안에서 장소를 세우느라 멈춰도 괜찮다. */
	TDelegate<void(EStoryScene /*Scene*/, bool /*bAskedMuch*/)> OnSceneChosen;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class EStage : uint8
	{
		Choosing,
		/** 고른 뒤 화면이 어두워진다 */
		Covering,
		/** 장소가 서고 어둠이 걷힌다 */
		Opening
	};

	void UpdateKeys();
	void PickAction(EStartMenuAction Action);
	void PickScene(EStoryScene Scene, bool bAskedMuch);
	void EnterStage(EStage NewStage);
	void LeaveCovering();
	void LockPlayer(bool bLock);
	void ShowCursor(bool bShow);
	APlayerController* GetPlayerController() const;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> MenuPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> MenuListener;

	UPROPERTY(Transient)
	TObjectPtr<UStartMenuWidget> MenuWidget;

	EStage Stage = EStage::Choosing;
	float StageSeconds = 0.0f;
	bool bNewGamePicked = false;
	EStoryScene PickedScene = EStoryScene::Departure;
	bool bPickedAskedMuch = true;
	bool bPlayerLocked = false;
	bool bCursorShown = false;
};
