#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Story/PrologueShots.h"
#include "PrologueActor.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class UPrologueWidget;
class UStorySoundSubsystem;
class UTestimonyListenerComponent;

/** 게임을 시작할 때 전쟁의 배경을 보여 주는 장면을 튼다. 제목이 떠 있는 동안 뒤에서 첫 장소를 세운다. */
UCLASS()
class APrologueActor : public AActor
{
	GENERATED_BODY()

public:

	APrologueActor();

	void Begin(AGoryeoProjectCharacter* NewCharacter, const TArray<FPrologueShot>& NewShots);

	/** 제목이 화면을 덮어, 장소를 세우느라 잠시 멈춰도 괜찮을 때 */
	FSimpleDelegate OnReadyForPlace;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	enum class EStage : uint8
	{
		Playing,
		/** 끝까지 봤거나 넘겨서, 그림이 어두워지고 제목이 떠오른다 */
		TitleRising,
		/** 장소가 선 뒤 제목을 읽을 시간 */
		TitleResting,
		Opening
	};

	void UpdatePlaying(float DeltaTime);
	void UpdateLines(const FPrologueShot& Shot);
	void UpdateSkip(float DeltaTime);
	void StartTitle(float MusicFadeSeconds);
	/** 장면마다 목소리의 길이에 맞춰 시간을 잡는다. */
	void MeasureShots();
	void LockPlayer(bool bLock);
	APlayerController* GetPlayerController() const;
	UStorySoundSubsystem* GetSounds() const;

	/** 장면의 길이와, 말 한 마디가 시작되고 끝나는 때 */
	struct FShotTiming
	{
		float Seconds = 0.0f;
		TArray<FVector2f> Lines;
	};

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> StoryPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> StoryListener;

	UPROPERTY(Transient)
	TObjectPtr<UPrologueWidget> PrologueWidget;

	TArray<FPrologueShot> Shots;
	TArray<FShotTiming> Timings;

	EStage Stage = EStage::Playing;
	float StageSeconds = 0.0f;
	int32 ShotIndex = 0;
	float ShotSeconds = 0.0f;
	/** 이 장면에서 다음에 시작할 말 */
	int32 NextLine = 0;
	float HeldSeconds = 0.0f;
	/** 앞 장면에서 누르고 있던 키를 뗀 뒤에야 넘길 수 있다. */
	bool bMaySkip = false;
	bool bPlayerLocked = false;
};
