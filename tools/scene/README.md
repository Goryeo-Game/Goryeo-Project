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
- `snow_letters.py`, `snowcut_tex.py`: 떠나는 밤에 돌이 앞의 눈 위에 쓰는 글자와 눈을 파낸 자국의 질감. `layout.py`가 밤 장소를 만들 때 부른다.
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

## 피란 행렬과 궁궐

- `crowd.py`, `person_info.py`: 행렬에서 걷는 사람 열아홉 가지. 증언자들의 몸(`npc_*.pkl`)을 가볍게 줄이고 말, 가마, 짐, 횃불을 더한다. 결과 `People/Walk_*.scene`을 `SceneData/People`에 복사한다.
- `procession.py`: 행렬의 차례. `Story/ProcessionActor.cpp`에 같은 표가 있으므로 함께 고친다. `CROWD=1900 python3 preview.py proc`으로 행렬이 지나는 모습을 본다.
- `palace.py`: 멀리 보이는 궁궐, 송악산, 산자락의 집들. `layout.py`가 세 장소 모두에서 부른다. 먼 안개를 Unreal과 같게 보려면 `HZ=.0036`(불타는 골목), `HZ=.0052`(불이 꺼진 뒤)를 준다.

## 끌려가는 길 (에피소드 1-2)

- `prisoners.py`: 줄에 묶인 여섯 사람. `python3 prisoners.py makdong`처럼 부르면 선 모습과 앉은 모습을 함께 만든다. 이름은 makdong, gopdan, soli, handol, kkeut, bau이다. 그다음 `python3 person.py makdong makdongsit`으로 `People/Makdong.scene`, `MakdongSit.scene`을 만든다. 끌려가는 길에서 한돌과 끝쇠는 낮에 뒷모습만 보이므로 앉은 모습만 쓰고, 여리참에서는 선 모습도 쓴다.
- `crowd.py march`: 함께 걷는 포로와 거란 군사, 낮의 한돌과 끝쇠 (`People/March_*.scene`)
- `march_layout.py`: 눈 덮인 길과 야영지. `MARCH=day FIRE=1 AFTER=1 python3 export.py`는 `MarchDay.scene`, `MARCH=night python3 export.py`는 `MarchNight.scene`을 만든다. 길의 자리(`Road_*`)와 지나치는 물건의 자리(`Hint_*`)도 여기에 적혀 있다.
- `march_preview.py`: 줄지어 선 사람들까지 그려 본다. 차례는 `March/MarchColumnActor.cpp`의 표와 같아야 한다. `MARCH=day HZ=.0052 FIRE=1 AFTER=1 CROWD=2500 python3 preview.py w1`, `MARCH=night CROWD=1 python3 preview.py c1`

## 여리참의 하루 (에피소드 1-2)

- `yeori_layout.py`: 새벽과 낮의 들판, 저녁의 숲. `YEORI=dawn FIRE=1 AFTER=1 python3 export.py`처럼 부르고 dawn, noon, evening을 쓴다. 결과는 `YeoriDawn.scene`, `YeoriNoon.scene`, `YeoriEvening.scene`이다. FIRE와 AFTER를 빼면 하늘빛이 잘못 적힌다.
- `field_parts.py`: 소나무, 마른 풀, 쓰러진 나무. `march_layout.py`도 함께 쓴다. `pine_near`는 가까이에서 보는 소나무다.
- `yeori_preview.py`: 사람들까지 세워 그려 본다. `YEORI=evening FIRE=1 AFTER=1 CROWD=1 python3 preview.py e1,e3`. 자리는 `Yeori/Yeori*Actor.cpp`와 같아야 한다.
- `walk_yeori.py`: 자리마다 걸어서 갈 수 있는지, 밖으로 새어 나가는 틈이 없는지 살핀다.
- 할머니 덕금은 `python3 prisoners.py deok`, `python3 person.py deok deoksit`으로 만든다. 횃불을 든 거란 군사는 `crowd.py march`가 함께 만든다.

## 시작 화면

- `menu_shots.sh`: 장면마다 배경 그림을 그려 `menu/`에 모은다. 사람까지 세우므로 메모리를 많이 쓰고 오래 걸린다.
- `menu_shots.py`: 모은 그림을 1600x900으로 다듬고, 왼쪽과 아래를 덮는 `Shade.png`를 만든다. 결과 `Menu/`를 `SceneData/Menu`에 복사한다. `python3 menu_shots.py mock <StoryScenes.cpp 경로> Burning`은 글자까지 얹은 확인용 그림이다.

## 시작 장면

- `film.py`: 장면의 그림. `python3 film.py City`처럼 부른다. 장면은 City, Coup, River, Fort, Field, Leaving이다. 게임에서 따로 움직이도록 뒤(`_back`)와 앞(`_front`)을 나누어 그린다.
- `film_map.py`: 옛 지도와 붓 자국, 눈송이. 해안선은 Natural Earth 공개 자료(npm `world-atlas`의 `land-10m.json`을 `film_land.json`으로 저장)이고, 강과 산줄기는 어림해서 그렸다.
- 뒤 그림은 JPG로 바꾸어 `SceneData/Prologue/<이름>_back.jpg`에, 앞 그림은 `<이름>_front.png`로 복사한다.
- `film_cut.py`: 게임과 같은 움직임으로 이어 붙인 확인용 mp4. 글과 움직임은 `Story/PrologueShots.cpp`에서 읽는다.
