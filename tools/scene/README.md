# 장면 만드는 도구

`GoryeoProject/SceneData`의 장면 파일과 질감을 만드는 파이썬 스크립트다. Unreal을 켜지 않고 배치를 바꿀 수 있다.

- `textures.py`: 질감 그림을 `tex/`에 만든다.
- `geo.py`, `build.py`, `people.py`: 건물, 소품, 인물의 모양
- `layout.py`: 개경 골목의 배치 (좌표는 Unreal과 같은 cm)
- `export.py`: `GaegyeongNight.scene`을 만든다.
- `preview.py`: Blender로 미리보기 그림을 만든다. 폴더 경로는 쓰는 곳에 맞게 고친다.

필요한 패키지: numpy, scipy, pillow, cairocffi, bpy (미리보기)

순서: `textures.py` → `export.py` → 결과를 `SceneData`에 복사

## 인물

- `human.py`, `cast.py`: 얼굴과 체형, 자세
- `skin.py`, `hair.py`: 살갗 질감과 머리카락, 수염
- `garment.py`, `dress.py`: 옷본과 천 계산, 갑옷. `npc_*.pkl`을 만든다.
- `portrait.py`: 기록책에 나올 인물 사진. 결과를 `SceneData/Portraits`에 복사한다.
- 순서: `textures.py` → `dress.py` → `export.py`, `portrait.py`

## 자료 출처

인체의 바탕 형태와 살갗 그림은 MakeHuman(https://github.com/makehumancommunity/makehuman)의 CC0 1.0 공개 자료를 고쳐 쓴 것이다. 살갗 그림은 npm 패키지 `makehuman-data`에 들어 있던 것으로, 그림 안에 PUBLIC DOMAIN 표시가 있다. 머리카락, 수염, 옷, 갑옷, 건물은 직접 만들었다.

## 기록책

- `book.py`, `bmat_tex.py`: 펼친 옛 책 그림. 결과 `RecordBook.png`를 `SceneData/Portraits`에 복사한다. 글자가 놓이는 자리는 `RecordBookWidget.cpp`의 `OldBook`과 같아야 한다.
- 글꼴은 송명체(Song Myung, SIL Open Font License 1.1)다. `SceneData/Fonts`에 허가서와 함께 둔다.
