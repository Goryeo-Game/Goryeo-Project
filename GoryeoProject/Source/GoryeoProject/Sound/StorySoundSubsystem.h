#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "StorySoundSubsystem.generated.h"

class UAudioComponent;
class USoundAttenuation;
class UStorySoundWave;

/** 한 장소에서 들리는 소리 */
struct FPlaceSounds
{
	/** 비어 있으면 음악 없이 시작한다. */
	FString MusicFile;
	/** 음악이 다 들릴 때까지 걸리는 시간 */
	float MusicFadeSeconds = 6.0f;
	FString WindFile;
	TArray<FVector> TorchLocations;
	TArray<FVector> HouseFireLocations;
};

/** 이야기 장소의 배경음악, 바람과 불 소리, 인물의 목소리를 튼다. */
UCLASS()
class UStorySoundSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:

	/** 음악과 바람을 서서히 틀고, 불이 있는 자리마다 타는 소리를 놓는다. */
	void StartPlace(const FPlaceSounds& PlaceSounds);

	/** 장소를 떠날 때 음악, 바람, 불 소리를 서서히 끈다. */
	void StopPlace(float FadeSeconds);

	/** 말 한 마디를 들려준다. 그 이름의 목소리 파일이 없으면 false. */
	bool PlayVoiceLine(const FString& VoiceName, const FVector& MouthLocation);

	/** 들보를 미는 소리처럼 한 번 나는 소리. 자리를 주지 않으면 플레이어의 소리로 들린다. */
	void PlayEffect(const FString& EffectName, float Volume = 1.0f, const FVector* Location = nullptr);

	/** 이 사람이 지금 말하고 있는지 */
	bool IsSpeaking(const FString& SpeakerId) const;

	/** 이 사람이 지금 내는 목소리의 크기 (0~1). 말하지 않으면 0 */
	float GetVoiceLoudness(const FString& SpeakerId) const;

	/** 지금 말 한 마디의 전체 길이. 말하지 않으면 0 */
	float GetVoiceSeconds() const;

	/** 하던 말을 멈추고 음악을 원래 크기로 되돌린다. */
	void StopVoice();

protected:

	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:

	USoundAttenuation* MakeAttenuation(float FullVolumeRadius, float FalloffDistance);
	void AddFires(const FString& SoundFile, const TArray<FVector>& Locations, float Volume, USoundAttenuation* Attenuation);
	void CutVoice();
	void SetMusicLowered(bool bNewLowered);

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> WindComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> VoiceComponent;

	UPROPERTY(Transient)
	TObjectPtr<UStorySoundWave> VoiceWave;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UAudioComponent>> FireComponents;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> VoiceAttenuation;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> EffectAttenuation;

	/** 지금 들리는 목소리 파일의 이름. 말하는 사람의 이름으로 시작한다. */
	FString CurrentVoiceName;
	double VoiceStartSeconds = 0.0;
	bool bMusicLowered = false;
};
