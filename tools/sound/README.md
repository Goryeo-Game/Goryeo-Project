# 소리 만들기

- `music.py`: 배경음악, 밤바람(먼 종소리 포함), 횃불. 모두 계산해서 만든 소리이며 남의 녹음을 쓰지 않았다. `python3 music.py days`는 사흘 장면의 음악(`PassingDays_Music`)만 만든다. 결과를 `SceneData/Sounds/Places`에 복사한다. `python3 music.py prologue`는 시작 장면의 음악(`Prologue_Music`)이다. 장면이 바뀌는 때를 `prologue_cues.json`에서 읽어 맞추므로, 해설의 길이가 달라지면 `python3 prologue_cues.py <PrologueShots.cpp 경로>`로 이 파일을 다시 쓴 뒤 음악을 만든다.
- `fire_scene.py`: 불타는 골목의 집 타는 소리와 바람. `music.py`의 도구를 빌려 쓴다.
- `effects.py`: 기침, 들보, 물, 종이처럼 한 번 나는 소리. 결과를 `SceneData/Sounds/Effects`에 복사한다.
- `voices.py`: 대사 목소리. `python3 voices.py <GaegyeongWitnesses.cpp 경로>`로 코드에 적힌 문장을 그대로 읽는다. 결과를 `SceneData/Sounds/Voices`에 복사한다. 시작 장면의 해설은 `python3 voices.py <PrologueShots.cpp 경로> Narrator`로 만든다. 대사를 고치면 다시 만들어야 한다. 두 번째 값으로 이름의 일부를 주면 그 대사만 만든다. (예: `"GranaryKeeper_Call"`)
- `tts.py`: 음성 모델을 부르는 부분. 모델 파일은 저장소에 넣지 않았다.
- 에피소드 1-2의 대사는 `python3 voices.py <NorthMarch.cpp 경로>`로 만든다. 이름 뒤의 번호(`Makdong1`)는 며칠째인지를 나타내며 목소리는 같다. 줄지어 걷는 발소리 `March_Steps`는 8초이고, 앞뒤 1초가 잦아들어 7초마다 이어 튼다.

## 음성 모델

- Supertonic 3 (Supertone Inc.), sherpa-onnx로 실행. 모델은 BigScience Open RAIL-M 조건을 따른다. 기계로 만든 목소리임을 밝히고, 실제 사람을 허락 없이 흉내 내지 않는다.
- 조건 원문: https://huggingface.co/Supertone/supertonic-3/blob/main/LICENSE
- 확인용 받아쓰기에는 Whisper small을 썼다.

## 여리참의 하루

- `yeori_sounds.py`: 화살, 뿔나팔, 함성, 말발굽, 줄 써는 소리와 안개 낀 들판, 먼 싸움터, 눈보라 소리. 모두 계산해서 만들었다. 함성은 사람 목소리의 울림만 흉내 낸 것이다.
- 목소리는 `python3 voices.py <YeoriStory.cpp 경로>`로 만든다. 외치는 말은 `voices.py`의 `SHOUT`에 적는다.
