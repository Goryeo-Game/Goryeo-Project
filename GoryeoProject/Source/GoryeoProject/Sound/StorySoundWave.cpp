#include "Sound/StorySoundWave.h"
#include "Audio.h"
#include "GoryeoProject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace StorySoundFile
{
	struct FLoadedSound
	{
		TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe> Pcm;
		int32 SampleRate = 0;
		int32 ChannelCount = 0;
	};

	/** 한 번 읽은 소리는 편집기를 닫을 때까지 다시 쓴다. */
	const FLoadedSound* FindOrLoad(const FString& RelativePath)
	{
		static TMap<FString, FLoadedSound> LoadedSounds;
		if (const FLoadedSound* FoundSound = LoadedSounds.Find(RelativePath))
		{
			return FoundSound;
		}

		const FString FilePath = FPaths::ProjectDir() / TEXT("SceneData/Sounds") / RelativePath;
		TArray<uint8> FileBytes;
		if (!FPaths::FileExists(FilePath) || !FFileHelper::LoadFileToArray(FileBytes, *FilePath))
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("소리 파일을 찾을 수 없습니다: %s"), *FilePath);
			return nullptr;
		}

		FWaveModInfo WaveInfo;
		if (!WaveInfo.ReadWaveInfo(FileBytes.GetData(), FileBytes.Num()) || *WaveInfo.pBitsPerSample != 16
			|| *WaveInfo.pChannels == 0 || WaveInfo.SampleDataSize == 0)
		{
			UE_LOG(LogGoryeoProject, Warning, TEXT("16비트 WAV 파일이 아닙니다: %s"), *FilePath);
			return nullptr;
		}

		FLoadedSound& NewSound = LoadedSounds.Add(RelativePath);
		NewSound.Pcm = MakeShared<TArray<uint8>, ESPMode::ThreadSafe>(WaveInfo.SampleDataStart, static_cast<int32>(WaveInfo.SampleDataSize));
		NewSound.SampleRate = static_cast<int32>(*WaveInfo.pSamplesPerSec);
		NewSound.ChannelCount = *WaveInfo.pChannels;
		return &NewSound;
	}
}

UStorySoundWave* UStorySoundWave::Load(UObject* Outer, const FString& RelativePath, bool bRepeat)
{
	const StorySoundFile::FLoadedSound* LoadedSound = StorySoundFile::FindOrLoad(RelativePath);
	if (!LoadedSound)
	{
		return nullptr;
	}

	UStorySoundWave* Sound = NewObject<UStorySoundWave>(Outer);
	Sound->Pcm = LoadedSound->Pcm;
	Sound->bRepeatForever = bRepeat;
	Sound->FileSampleRate = LoadedSound->SampleRate;
	Sound->NumChannels = LoadedSound->ChannelCount;
	Sound->SetSampleRate(static_cast<uint32>(LoadedSound->SampleRate));
	// 파일이 끝난 뒤에는 고요를 내보내므로, 멈추는 일은 트는 쪽에서 한다.
	Sound->Duration = INDEFINITELY_LOOPING_DURATION;
	Sound->bLooping = true;
	Sound->bCanProcessAsync = true;
	Sound->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	return Sound;
}

float UStorySoundWave::GetFileSeconds() const
{
	if (!Pcm.IsValid() || NumChannels <= 0 || FileSampleRate <= 0)
	{
		return 0.0f;
	}
	const int32 BytesPerSecond = static_cast<int32>(sizeof(int16)) * NumChannels * FileSampleRate;
	return static_cast<float>(Pcm->Num()) / static_cast<float>(BytesPerSecond);
}

float UStorySoundWave::GetLoudnessAt(double Seconds) const
{
	if (!Pcm.IsValid() || Seconds < 0.0 || NumChannels <= 0)
	{
		return 0.0f;
	}

	constexpr double WindowSeconds = 0.05;
	const int64 SampleCount = Pcm->Num() / static_cast<int64>(sizeof(int16));
	const int64 FirstSample = static_cast<int64>(Seconds * FileSampleRate) * NumChannels;
	const int64 LastSample = FMath::Min(FirstSample + static_cast<int64>(WindowSeconds * FileSampleRate) * NumChannels, SampleCount);
	if (FirstSample >= LastSample)
	{
		return 0.0f;
	}

	double SquareSum = 0.0;
	for (int64 Index = FirstSample; Index < LastSample; ++Index)
	{
		int16 Sample = 0;
		FMemory::Memcpy(&Sample, Pcm->GetData() + Index * sizeof(int16), sizeof(int16));
		const double Value = Sample / 32768.0;
		SquareSum += Value * Value;
	}
	return static_cast<float>(FMath::Sqrt(SquareSum / static_cast<double>(LastSample - FirstSample)));
}

int32 UStorySoundWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	const int32 WantedBytes = NumSamples * static_cast<int32>(sizeof(int16));
	OutAudio.Reset();
	OutAudio.AddZeroed(WantedBytes);
	if (!Pcm.IsValid())
	{
		return NumSamples;
	}

	int32 WrittenBytes = 0;
	while (WrittenBytes < WantedBytes)
	{
		if (ReadPosition >= Pcm->Num())
		{
			if (!bRepeatForever)
			{
				break;
			}
			ReadPosition = 0;
		}
		const int32 CopyBytes = FMath::Min(WantedBytes - WrittenBytes, Pcm->Num() - ReadPosition);
		FMemory::Memcpy(OutAudio.GetData() + WrittenBytes, Pcm->GetData() + ReadPosition, CopyBytes);
		WrittenBytes += CopyBytes;
		ReadPosition += CopyBytes;
	}
	return NumSamples;
}
