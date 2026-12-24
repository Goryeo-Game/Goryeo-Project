#include "Sound/StorySoundSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/StorySoundWave.h"

namespace StorySoundSettings
{
	constexpr float MusicVolume = 0.55f;
	/** 사람이 말하는 동안의 음악 크기 */
	constexpr float MusicVolumeUnderVoice = 0.20f;
	constexpr float WindVolume = 0.85f;
	constexpr float FireVolume = 0.60f;
	constexpr float VoiceVolume = 1.35f;
	constexpr float OpeningFadeSeconds = 6.0f;
}

bool UStorySoundSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStorySoundSubsystem::StartPlace(const FString& MusicFile, const TArray<FVector>& FireLocations)
{
	using namespace StorySoundSettings;

	if (UStorySoundWave* Wind = UStorySoundWave::Load(this, TEXT("Places/Night_Wind.wav"), true))
	{
		WindComponent = UGameplayStatics::CreateSound2D(GetWorld(), Wind);
		if (WindComponent)
		{
			WindComponent->FadeIn(OpeningFadeSeconds * 0.5f, WindVolume);
		}
	}

	if (UStorySoundWave* Music = UStorySoundWave::Load(this, MusicFile, true))
	{
		MusicComponent = UGameplayStatics::CreateSound2D(GetWorld(), Music);
		if (MusicComponent)
		{
			MusicComponent->FadeIn(OpeningFadeSeconds, bMusicLowered ? MusicVolumeUnderVoice : MusicVolume);
		}
	}

	USoundAttenuation* FireAttenuation = MakeAttenuation(90.0f, 850.0f);
	for (const FVector& FireLocation : FireLocations)
	{
		UStorySoundWave* Fire = UStorySoundWave::Load(this, TEXT("Places/Torch_Fire.wav"), true);
		if (!Fire)
		{
			break;
		}
		// 자리마다 높낮이를 조금씩 달리해 같은 소리가 겹쳐 들리지 않게 한다.
		const float Pitch = 0.88f + 0.05f * (FireComponents.Num() % 6);
		if (UAudioComponent* FireComponent = UGameplayStatics::SpawnSoundAtLocation(GetWorld(), Fire, FireLocation, FRotator::ZeroRotator, FireVolume, Pitch, 0.0f, FireAttenuation))
		{
			FireComponents.Add(FireComponent);
		}
	}
}

bool UStorySoundSubsystem::PlayVoiceLine(FName WitnessId, int32 LineIndex, const FVector& MouthLocation)
{
	CutVoice();

	const FString VoiceFile = FString::Printf(TEXT("Voices/%s_%d.wav"), *WitnessId.ToString(), LineIndex + 1);
	UStorySoundWave* Voice = UStorySoundWave::Load(this, VoiceFile, false);
	if (!Voice)
	{
		return false;
	}

	if (!VoiceAttenuation)
	{
		VoiceAttenuation = MakeAttenuation(320.0f, 1200.0f);
	}
	VoiceComponent = UGameplayStatics::SpawnSoundAtLocation(GetWorld(), Voice, MouthLocation, FRotator::ZeroRotator, StorySoundSettings::VoiceVolume, 1.0f, 0.0f, VoiceAttenuation);
	SetMusicLowered(true);
	return true;
}

void UStorySoundSubsystem::StopVoice()
{
	CutVoice();
	SetMusicLowered(false);
}

void UStorySoundSubsystem::CutVoice()
{
	if (VoiceComponent)
	{
		VoiceComponent->FadeOut(0.12f, 0.0f);
		VoiceComponent = nullptr;
	}
}

void UStorySoundSubsystem::SetMusicLowered(bool bNewLowered)
{
	if (bMusicLowered == bNewLowered)
	{
		return;
	}
	bMusicLowered = bNewLowered;
	if (MusicComponent)
	{
		using namespace StorySoundSettings;
		MusicComponent->AdjustVolume(bMusicLowered ? 0.6f : 2.5f, bMusicLowered ? MusicVolumeUnderVoice : MusicVolume);
	}
}

USoundAttenuation* UStorySoundSubsystem::MakeAttenuation(float FullVolumeRadius, float FalloffDistance)
{
	USoundAttenuation* NewAttenuation = NewObject<USoundAttenuation>(this);
	NewAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	NewAttenuation->Attenuation.AttenuationShapeExtents = FVector(FullVolumeRadius, 0.0, 0.0);
	NewAttenuation->Attenuation.FalloffDistance = FalloffDistance;
	NewAttenuation->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	return NewAttenuation;
}
