# 시작 화면의 배경 그림: 장면마다 미리보기를 크게 그려 menu/ 폴더에 모은다. 그다음 menu_shots.py로 다듬는다
r(){ python3 preview.py "$1" 14 1280 $2 2>&1 | grep "^done"; }
r start 1.6; cp pv_start.jpg menu/Departure.jpg
export FIRE=1; PEOPLE=1 python3 export.py >/dev/null; r start 1.6; cp fv_start.jpg menu/Burning.jpg
export AFTER=1; PEOPLE=1 python3 export.py >/dev/null; r a2 1.6; cp av_a2.jpg menu/Morning.jpg
export MARCH=day HZ=.0052; CROWD=2500 r w1 .3; cp mv_w1.jpg menu/MarchFirstDay.jpg; r m4,m6,m1 .3; cp mv_m4.jpg menu/MarchSecondDay.jpg; cp mv_m6.jpg menu/MarchThirdDay.jpg; cp mv_m1.jpg menu/MarchLastMorning.jpg; unset HZ MARCH
export YEORI=dawn CROWD=1; r d1 1.2; cp yv_d1.jpg menu/YeoriDawn.jpg
export YEORI=noon; HZ=.0052 r yn1 .3; cp yv_yn1.jpg menu/YeoriNoon.jpg
export YEORI=evening; r e1 2.6; cp yv_e1.jpg menu/YeoriEvening.jpg
unset FIRE AFTER YEORI; export MARCH=night CROWD=1; r c1,ck,cb 1.6; cp mv_c1.jpg menu/MarchFirstNight.jpg; cp mv_ck.jpg menu/MarchSecondNight.jpg; cp mv_cb.jpg menu/MarchThirdNight.jpg; echo ALLDONE
