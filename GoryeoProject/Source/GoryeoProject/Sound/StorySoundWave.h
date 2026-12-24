#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundWaveProcedural.h"
#include "StorySoundWave.generated.h"

/** SceneData/Sounds 폴더의 WAV 파일(16비트)을 그대로 들려주는 소리 */
UCLASS()
class UStorySoundWave : public USoundWaveProcedural
{
	GENERATED_BODY()

public:

	/** 파일이 없거나 읽을 수 없으면 nullptr을 돌려준다. */
	static UStorySoundWave* Load(UObject* Outer, const FString& RelativePath, bool bRepeat);

	/** 처음부터 Seconds만큼 지난 때의 소리 크기 (0~1). 말하는 입을 움직이는 데 쓴다. */
	float GetLoudnessAt(double Seconds) const;

	/** 파일에 담긴 소리의 길이 */
	float GetFileSeconds() const;

	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

private:

	/** 같은 파일을 여러 곳에서 틀 때 나누어 쓴다. 한 번 읽은 뒤에는 바뀌지 않는다. */
	TSharedPtr<const TArray<uint8>, ESPMode::ThreadSafe> Pcm;

	/** 소리를 만드는 쪽에서만 읽고 쓴다. */
	int32 ReadPosition = 0;
	bool bRepeatForever = false;
	int32 FileSampleRate = 0;
};
