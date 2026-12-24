# 장면 만드는 도구

`GoryeoProject/SceneData`의 장면 파일과 질감을 만드는 파이썬 스크립트다. Unreal을 켜지 않고 배치를 바꿀 수 있다.

- `textures.py`: 질감 그림을 `tex/`에 만든다.
- `geo.py`, `build.py`, `people.py`: 건물, 소품, 인물의 모양
- `layout.py`: 개경 골목의 배치 (좌표는 Unreal과 같은 cm)
- `export.py`: `GaegyeongNight.scene`을 만든다.
- `preview.py`: Blender로 미리보기 그림을 만든다. 폴더 경로는 쓰는 곳에 맞게 고친다.

필요한 패키지: numpy, scipy, pillow, cairocffi, bpy (미리보기)

순서: `textures.py` → `export.py` → 결과를 `SceneData`에 복사

## 불타는 골목

같은 골목에 불을 놓은 장면이다. 환경 변수 `FIRE=1`을 주면 `build.py`와 `layout.py`가 아래 파일을 더 읽는다. 주지 않으면 떠나는 밤 장면이 그대로 만들어진다.

- `flame.c`: 불길과 연기의 움직임을 계산하는 작은 유체 계산기 (`gcc -O3 -march=native -ffast-math flame.c -o flame -lm`). `../fire/fire`, `../fire/smoke`에 80장씩 만든다.
- `fire_tex.py`: 움직이는 그림(`fire_book.png`, `smoke_book.png`)과 숯, 재가 앉은 땅의 질감
- `smoke_puff.c`, `smoke_puffs.py`: 돌풍에 밀려와 화면을 덮는 연기 덩어리 세 장(`tex/SmokePuff_1~3.png`). C 파일을 `gcc -O3 -march=native -ffast-math -fopenmp smoke_puff.c -lm -o smoke_puff`로 먼저 만든다. 결과를 `SceneData/Textures`에 복사한다.
- `burn.py`: 타는 집, 무너진 들보, 불길을 놓는 부품
- `fire_layout.py`: 불타는 골목에만 있는 배치
- `gate_ink.py`: 할머니 집 대문에 남기는 글과 손바닥 자국. `fire_layout.py`가 불러 쓴다. 이름은 `AlleyStoryComponent.cpp`에서 찾는 이름과 같아야 한다. `mapbox_earcut` 패키지가 더 필요하다.
- 장면 파일의 묶음 번호: 1~3은 들보 더미, 4는 창고 문을 막는 들보, 10과 11은 노인을 가둔 불, 21~24는 흩어진 글을 비추는 빛. 이름이 `prop_`으로 시작하는 모양은 게임에서 따로 움직인다.
- `papers.py`: 주운 글을 펼친 종이 그림. `python3 papers.py <GaegyeongRescue.cpp 경로>`로 코드에 적힌 문장을 그대로 쓴다. 결과 `Paper_1.png`~`Paper_4.png`를 `SceneData/Portraits`에 복사한다. 글씨는 나눔손글씨 붓(SIL Open Font License 1.1)과 Noto Serif CJK(SIL Open Font License 1.1)다. 글을 고치면 다시 만든다.
- `walk.py`: 막힌 자리를 피해 갈 수 있는 곳을 확인한다. `python3 walk.py fire.pkl`은 들보를 치우기 전, `open`을 붙이면 치운 뒤다. 계단과 창고 마루처럼 높이가 있는 곳은 `python3 walk3.py fire.pkl 55 open`으로 살핀다.
- 순서: `flame` → `fire_tex.py` → `FIRE=1 export.py` → `GaegyeongFire.scene`과 새 질감을 `SceneData`에 복사

## 불이 꺼진 뒤

`FIRE=1 AFTER=1`을 함께 주면 같은 골목이 불에 타고 남은 모습으로 만들어진다.

- `ruin.py`: 무너진 집, 타다 남은 벽과 기둥, 잿더미. `burn.py` 위에 덧씌운다.
- `after_layout.py`: 불이 꺼진 뒤에만 있는 배치. 돌이의 글자는 `gate_ink.py`의 `CHILD`에 획 단위로 적혀 있다.
- `seated.py`: 앉은 창고지기. 실행한 뒤 `python3 person.py keeperafter`로 `GranaryKeeperAfter.scene`을 만든다. 실행하면 `motion_keeper.pkl`이 바뀌므로 서 있는 창고지기를 다시 만들 때는 `dress.py keeper`부터 한다.
- 이름 끝이 `After`인 사람은 같은 이름의 파일이 없으면 `After`를 뺀 파일을 쓴다.
- 순서: `FIRE=1 AFTER=1 export.py` → `GaegyeongAfter.scene`을 `SceneData`에 복사

## 인물

- `human.py`, `cast.py`: 얼굴과 체형, 자세
- `skin.py`, `hair.py`: 살갗 질감과 머리카락, 수염
- `paint.py`: 얼굴 질감에 머리카락 뿌리, 눈썹, 수염 자국, 추위에 붉어진 볼을 그린다. `faces.py`를 실행하면 함께 그려진다.
- `garment.py`, `dress.py`: 옷본과 천 계산, 갑옷. `npc_*.pkl`과, 눈감김·입·고개의 움직임을 담은 `motion_*.pkl`을 만든다.
- `person.py`: 사람 하나를 `People/<이름>.scene`으로 담는다. 결과를 `SceneData/People`에 복사한다. 장소 파일에 적힌 자리의 이름과 같은 이름의 사람이 그 자리에 선다.
- `mtest.py`: 눈감김, 입, 고개 회전을 그려 확인한다.
- `portrait.py`: 기록책에 나올 인물 사진. 결과를 `SceneData/Portraits`에 복사한다.
- 순서: `textures.py` → `faces.py` → `dress.py` → `person.py`, `export.py`, `portrait.py`
- `preview.py`에 사람까지 세워 보려면 `PEOPLE=1 python3 export.py`를 먼저 실행한다. 이때는 장면 파일을 쓰지 않는다.

## 자료 출처

인체의 바탕 형태와 살갗 그림은 MakeHuman(https://github.com/makehumancommunity/makehuman)의 CC0 1.0 공개 자료를 고쳐 쓴 것이다. 살갗 그림은 npm 패키지 `makehuman-data`에 들어 있던 것으로, 그림 안에 PUBLIC DOMAIN 표시가 있다. 머리카락, 수염, 옷, 갑옷, 건물은 직접 만들었다.

## 기록책

- `book.py`, `bmat_tex.py`: 펼친 옛 책 그림. 결과 `RecordBook.png`를 `SceneData/Portraits`에 복사한다. 글자가 놓이는 자리는 `RecordBookWidget.cpp`의 `OldBook`과 같아야 한다.
- 글꼴은 송명체(Song Myung, SIL Open Font License 1.1)다. 사흘 장면의 붓글씨는 나눔손글씨 붓(SIL Open Font License 1.1)이다. `SceneData/Fonts`에 허가서와 함께 둔다.
