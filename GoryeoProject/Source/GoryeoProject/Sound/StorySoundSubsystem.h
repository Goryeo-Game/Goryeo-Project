#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "StorySoundSubsystem.generated.h"

class UAudioComponent;
class USoundAttenuation;

/** 이야기 장소의 배경음악, 바람과 횃불 소리, 인물의 목소리를 튼다. */
UCLASS()
class UStorySoundSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:

	/** 음악과 바람을 서서히 틀고, 불이 있는 자리마다 타는 소리를 놓는다. */
	void StartPlace(const FString& MusicFile, const TArray<FVector>& FireLocations);

	/** 한 사람의 말 한 마디를 들려준다. 목소리 파일이 없으면 false. */
	bool PlayVoiceLine(FName WitnessId, int32 LineIndex, const FVector& MouthLocation);

	/** 하던 말을 멈추고 음악을 원래 크기로 되돌린다. */
	void StopVoice();

protected:

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:

	USoundAttenuation* MakeAttenuation(float FullVolumeRadius, float FalloffDistance);
	void CutVoice();
	void SetMusicLowered(bool bNewLowered);

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> WindComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> VoiceComponent;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAudioComponent>> FireComponents;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> VoiceAttenuation;

	bool bMusicLowered = false;
};
