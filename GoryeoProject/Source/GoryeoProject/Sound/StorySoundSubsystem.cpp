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
	constexpr float TorchVolume = 0.60f;
	constexpr float HouseFireVolume = 0.75f;
	constexpr float VoiceVolume = 1.35f;
	constexpr float WindFadeSeconds = 3.0f;
}

bool UStorySoundSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UStorySoundSubsystem::StartPlace(const FPlaceSounds& PlaceSounds)
{
	using namespace StorySoundSettings;
	// 앞의 음악은 새 장소의 소리 속으로 천천히 잦아든다.
	StopPlace(3.5f);

	UStorySoundWave* Wind = PlaceSounds.WindFile.IsEmpty() ? nullptr : UStorySoundWave::Load(this, PlaceSounds.WindFile, true);
	if (Wind)
	{
		WindComponent = UGameplayStatics::CreateSound2D(GetWorld(), Wind);
		if (WindComponent)
		{
			WindComponent->FadeIn(WindFadeSeconds, WindVolume);
		}
	}

	UStorySoundWave* Music = PlaceSounds.MusicFile.IsEmpty() ? nullptr : UStorySoundWave::Load(this, PlaceSounds.MusicFile, true);
	if (Music)
	{
		MusicComponent = UGameplayStatics::CreateSound2D(GetWorld(), Music);
		if (MusicComponent)
		{
			MusicComponent->FadeIn(PlaceSounds.MusicFadeSeconds, bMusicLowered ? MusicVolumeUnderVoice : MusicVolume);
		}
	}

	AddFires(TEXT("Places/Torch_Fire.wav"), PlaceSounds.TorchLocations, TorchVolume, MakeAttenuation(90.0f, 850.0f));
	AddFires(TEXT("Places/House_Fire.wav"), PlaceSounds.HouseFireLocations, HouseFireVolume, MakeAttenuation(260.0f, 1900.0f));
}

void UStorySoundSubsystem::StopPlace(float FadeSeconds)
{
	auto FadeAway = [FadeSeconds](UAudioComponent* Component)
	{
		if (Component)
		{
			Component->FadeOut(FadeSeconds, 0.0f);
		}
	};
	FadeAway(MusicComponent);
	FadeAway(WindComponent);
	for (UAudioComponent* FireComponent : FireComponents)
	{
		FadeAway(FireComponent);
	}
	MusicComponent = nullptr;
	WindComponent = nullptr;
	FireComponents.Reset();
	CutVoice();
	bMusicLowered = false;
}

void UStorySoundSubsystem::AddFires(const FString& SoundFile, const TArray<FVector>& Locations, float Volume, USoundAttenuation* Attenuation)
{
	for (const FVector& FireLocation : Locations)
	{
		UStorySoundWave* Fire = UStorySoundWave::Load(this, SoundFile, true);
		if (!Fire)
		{
			break;
		}
		// 자리마다 높낮이를 조금씩 달리해 같은 소리가 겹쳐 들리지 않게 한다.
		const float Pitch = 0.88f + 0.05f * (FireComponents.Num() % 6);
		if (UAudioComponent* FireComponent = UGameplayStatics::SpawnSoundAtLocation(GetWorld(), Fire, FireLocation, FRotator::ZeroRotator, Volume, Pitch, 0.0f, Attenuation))
		{
			FireComponents.Add(FireComponent);
		}
	}
}

bool UStorySoundSubsystem::PlayVoiceLine(const FString& VoiceName, const FVector& MouthLocation)
{
	CutVoice();

	UStorySoundWave* Voice = UStorySoundWave::Load(this, FString::Printf(TEXT("Voices/%s.wav"), *VoiceName), false);
	if (!Voice)
	{
		return false;
	}

	if (!VoiceAttenuation)
	{
		VoiceAttenuation = MakeAttenuation(320.0f, 1200.0f);
	}
	VoiceComponent = UGameplayStatics::SpawnSoundAtLocation(GetWorld(), Voice, MouthLocation, FRotator::ZeroRotator, StorySoundSettings::VoiceVolume, 1.0f, 0.0f, VoiceAttenuation);
	VoiceWave = Voice;
	CurrentVoiceName = VoiceName;
	VoiceStartSeconds = GetWorld()->GetTimeSeconds();
	SetMusicLowered(true);
	return true;
}

void UStorySoundSubsystem::PlayEffect(const FString& EffectName, float Volume, const FVector* Location)
{
	UStorySoundWave* Effect = UStorySoundWave::Load(this, FString::Printf(TEXT("Effects/%s.wav"), *EffectName), false);
	if (!Effect)
	{
		return;
	}

	UAudioComponent* Component = nullptr;
	if (Location)
	{
		if (!EffectAttenuation)
		{
			EffectAttenuation = MakeAttenuation(250.0f, 1400.0f);
		}
		Component = UGameplayStatics::SpawnSoundAtLocation(GetWorld(), Effect, *Location, FRotator::ZeroRotator, Volume, 1.0f, 0.0f, EffectAttenuation);
	}
	else
	{
		Component = UGameplayStatics::SpawnSound2D(GetWorld(), Effect, Volume);
	}
	if (Component)
	{
		// 이 소리들은 파일이 끝나도 고요를 계속 내보내므로 길이에 맞춰 멈춘다.
		Component->StopDelayed(Effect->GetFileSeconds() + 0.1f);
	}
}

bool UStorySoundSubsystem::IsSpeaking(const FString& SpeakerId) const
{
	FString Speaker;
	if (!VoiceWave || !CurrentVoiceName.Split(TEXT("_"), &Speaker, nullptr))
	{
		return false;
	}
	// 여러 날 만나는 사람은 이름 뒤에 며칠째인지를 나타내는 번호가 붙는다. (예: Makdong1_Open_1)
	while (!Speaker.IsEmpty() && FChar::IsDigit(Speaker[Speaker.Len() - 1]))
	{
		Speaker.LeftChopInline(1);
	}
	return Speaker == SpeakerId;
}

float UStorySoundSubsystem::GetVoiceLoudness(const FString& SpeakerId) const
{
	return IsSpeaking(SpeakerId) ? VoiceWave->GetLoudnessAt(GetWorld()->GetTimeSeconds() - VoiceStartSeconds) : 0.0f;
}

float UStorySoundSubsystem::GetVoiceSeconds() const
{
	return VoiceWave ? VoiceWave->GetFileSeconds() : 0.0f;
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
	VoiceWave = nullptr;
	CurrentVoiceName.Reset();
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
