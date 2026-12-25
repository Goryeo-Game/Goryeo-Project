#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Story/LowStance.h"
#include "StorySceneActor.generated.h"

class AGoryeoProjectCharacter;
class APlayerController;
class AStoryPlaceActor;
class URecordBookComponent;
class URescueWidget;
class UStorySoundSubsystem;
class UTestimonyListenerComponent;
struct FRescueObjective;

/** 장면이 이어지는 동안 들리는 말 한 마디 */
struct FSceneLine
{
	/** 말하는 사람. 입을 움직이고 목소리가 나는 자리를 찾는 데 쓴다. */
	FString SpeakerId;
	/** 목소리 파일의 이름 */
	FString VoiceName;
	FText Text;
};

/**
 * 한 장소에서 이어지는 장면의 바탕. 안내 화면을 띄우고, 말을 차례대로 들려주고, 키를 누르고 있는 시간을 잰다.
 * 무슨 일이 일어나는지는 이 클래스를 이어받은 장면이 정한다.
 */
UCLASS(Abstract)
class AStorySceneActor : public AActor
{
	GENERATED_BODY()

public:

	AStorySceneActor();

	void Begin(AStoryPlaceActor* NewPlace, AGoryeoProjectCharacter* NewCharacter);

	/** 장면이 끝나 다음으로 넘어갈 때 */
	FSimpleDelegate OnSceneOver;

	virtual void Tick(float DeltaTime) override;

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 장소와 플레이어가 준비된 뒤 한 번 부른다. */
	virtual void SetUpScene() {}
	/** 화면이 밝아진 뒤 매 틱 부른다. */
	virtual void UpdateScene(float DeltaTime) {}
	virtual FText GetSceneTitle() const { return FText::GetEmpty(); }
	virtual FText GetSpeakerName(const FString& SpeakerId) const { return FText::GetEmpty(); }
	/** 말하는 사람의 입이 있는 자리. 보이지 않는 사람이면 소리가 들려올 자리를 정해 준다. */
	virtual FVector FindMouth(const FString& SpeakerId) const;

	/** 하던 말이 끝난 뒤 차례대로 들려준다. */
	void QueueLine(const FSceneLine& Line) { WaitingLines.Add(Line); }
	/** 하던 말을 끊고 바로 들려준다. 기다리던 말들은 그 뒤에 이어진다. */
	void SayNow(const FSceneLine& Line);
	/** 말하고 있거나 기다리는 말이 있는지 */
	bool IsTalking() const { return SpeechTimeLeft > 0.0f || !WaitingLines.IsEmpty(); }

	/** 키를 누르고 있는 동안 막대를 채운다. 다 채우면 true. 한 틱에 한 번만 부른다. */
	bool HoldKey(const FText& PromptText, float Seconds, float DeltaTime);
	/** 누르고 있던 시간을 처음으로 되돌리고 안내를 바꾼다. */
	void ShowPrompt(const FText& PromptText);
	bool IsHoldingKey() const { return HeldSeconds > 0.0f; }

	void SetObjectives(const TArray<FRescueObjective>& Objectives);

	bool Knows(const TCHAR* Knowledge) const;
	void Learn(const TCHAR* Knowledge);

	/** 몸을 낮춘 정도 (0~1) */
	float GetLowAmount() const { return LowStance.GetAmount(); }
	/** 이 시간 동안은 키와 관계없이 몸을 낮춘다. */
	void ForceLow(float Seconds) { ForcedLowSeconds = FMath::Max(ForcedLowSeconds, Seconds); }
	/** 걸음의 빠르기. 몸을 낮추면 여기서 더 느려진다. */
	void SetWalkSpeed(float NewWalkSpeed) { WalkSpeed = NewWalkSpeed; }

	/** 화면이 잠깐 어두워졌다가 돌아온다. */
	void DarkenView(float Amount, float Seconds) const;

	FVector FindMarkLocation(const FString& MarkName) const;
	/** 발이 있는 자리 */
	FVector GetPlayerFeet() const;
	bool IsLookingAt(const FVector& Target, double MaxDistance, double SmallestDot) const;
	void PlacePlayer(const FVector& Feet, const FRotator& Facing) const;

	void FinishScene();
	bool IsSceneOver() const { return bSceneOver; }

	APlayerController* GetPlayerController() const;
	UStorySoundSubsystem* GetSounds() const;
	void PlaySoundAt(const TCHAR* EffectName, const FVector& Location, float Volume = 1.0f) const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPlaceActor> ScenePlace;

	UPROPERTY(Transient)
	TObjectPtr<AGoryeoProjectCharacter> ScenePlayer;

	UPROPERTY(Transient)
	TObjectPtr<UTestimonyListenerComponent> SceneListener;

	UPROPERTY(Transient)
	TObjectPtr<URescueWidget> GuideWidget;

private:

	void UpdateSpeech(float DeltaTime);
	void Say(const FSceneLine& Line);

	UPROPERTY(Transient)
	TObjectPtr<URecordBookComponent> RecordBook;

	FLowStance LowStance;
	TArray<FSceneLine> WaitingLines;
	float SpeechTimeLeft = 0.0f;
	/** 말과 말 사이의 쉼 */
	float PauseTimeLeft = 0.0f;
	float HeldSeconds = 0.0f;
	/** 한 번 다 채운 뒤에는 키를 떼야 다시 셀 수 있다. */
	bool bWaitingForRelease = false;
	float ForcedLowSeconds = 0.0f;
	float WalkSpeed = 330.0f;
	int32 JumpCountBefore = 1;
	bool bStarted = false;
	bool bSceneOver = false;
};
