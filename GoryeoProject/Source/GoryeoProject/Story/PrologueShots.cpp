#include "Story/PrologueShots.h"

#define LOCTEXT_NAMESPACE "Prologue"

namespace PrologueShots
{
	// 연도와 숫자, 이름이 있는 사람의 일은 사료에 있는 것이다. 그림 속의 모습과 차림은 지어냈다.
	TArray<FPrologueShot> GetKhitanWar()
	{
		// 지도 위의 자리. tools/scene/film_map.py가 내놓는 값이다.
		const FVector2D HeunghwajinSpot(0.354, 0.327);
		const FVector2D TongjuSpot(0.389, 0.407);
		const FVector2D SeogyeongSpot(0.473, 0.597);
		const FVector2D GaegyeongSpot(0.559, 0.853);
		const TArray<FVector2D> RoadToHeunghwajin = { { 0.2456, 0.1761 }, { 0.2635, 0.2015 }, { 0.2819, 0.2275 }, { 0.2994, 0.2522 }, { 0.3145, 0.2735 }, { 0.3264, 0.2900 }, { 0.3403, 0.3089 }, { 0.3537, 0.3271 } };
		const TArray<FVector2D> RoadToGaegyeong = {
			{ 0.3537, 0.3271 }, { 0.3586, 0.3405 }, { 0.3654, 0.3587 }, { 0.3749, 0.3795 }, { 0.3887, 0.4075 },
			{ 0.4031, 0.4167 }, { 0.4173, 0.4266 }, { 0.4297, 0.4433 }, { 0.4402, 0.4677 }, { 0.4495, 0.4956 }, { 0.4574, 0.5237 }, { 0.4639, 0.5531 }, { 0.4703, 0.5828 },
			{ 0.4788, 0.6145 }, { 0.4861, 0.6470 }, { 0.4936, 0.6792 }, { 0.5040, 0.7094 }, { 0.5185, 0.7373 }, { 0.5331, 0.7639 }, { 0.5437, 0.7901 }, { 0.5517, 0.8156 }, { 0.5594, 0.8409 } };

		TArray<FPrologueShot> Shots;

		FPrologueShot& City = Shots.AddDefaulted_GetRef();
		City.PictureName = TEXT("City");
		City.Lines = { { LOCTEXT("Narrator_City_1", "고려의 도읍, 개경입니다."), TEXT("Narrator_City_1") },
			{ LOCTEXT("Narrator_City_2", "이 도성에 전쟁이 닿기까지, 열일곱 해가 걸렸습니다."), TEXT("Narrator_City_2") } };
		City.Back = { 1.06, 1.16, FVector2D(0.0, -18.0), FVector2D(0.0, 34.0) };
		City.Weather = EPrologueWeather::Snow;

		FPrologueShot& First = Shots.AddDefaulted_GetRef();
		First.PictureName = TEXT("Map");
		First.YearLabel = LOCTEXT("Year_First", "993년");
		First.Lines = { { LOCTEXT("Narrator_First_1", "993년, 거란이 처음 고려로 쳐들어왔습니다."), TEXT("Narrator_First_1") },
			{ LOCTEXT("Narrator_First_2", "서희가 적장과 마주 앉아, 말로 군사를 돌려보냈습니다."), TEXT("Narrator_First_2") },
			{ LOCTEXT("Narrator_First_3", "고려는 압록강 동쪽에 성을 쌓고 다음을 대비했습니다."), TEXT("Narrator_First_3") } };
		First.Back = { 1.32, 1.20, FVector2D(260.0, 160.0), FVector2D(170.0, 90.0) };
		First.Routes = { { RoadToHeunghwajin, 1.6f, 3.2f } };
		First.Sites = { { LOCTEXT("Site_Khitan", "거란"), FVector2D(0.225, 0.135), 0.6f, false, true }, { LOCTEXT("Site_Goryeo", "고려"), FVector2D(0.560, 0.520), 0.9f, false, true },
			{ LOCTEXT("Site_Yalu", "압록강"), FVector2D(0.505, 0.168), 1.2f, false },
			{ LOCTEXT("Site_Heunghwajin", "흥화진"), HeunghwajinSpot, 11.0f }, { LOCTEXT("Site_Tongju", "통주"), TongjuSpot, 11.6f } };

		FPrologueShot& Coup = Shots.AddDefaulted_GetRef();
		Coup.PictureName = TEXT("Coup");
		Coup.YearLabel = LOCTEXT("Year_Coup", "1009년");
		Coup.Lines = { { LOCTEXT("Narrator_Coup_1", "1009년, 장수 강조가 군사를 이끌고 궁궐로 들어왔습니다."), TEXT("Narrator_Coup_1") },
			{ LOCTEXT("Narrator_Coup_2", "임금은 쫓겨난 뒤 목숨을 잃었고, 열여덟 살의 새 임금이 섰습니다."), TEXT("Narrator_Coup_2") } };
		Coup.Back = { 1.05, 1.17, FVector2D(0.0, 0.0), FVector2D(0.0, 26.0) };
		Coup.Front = { 1.04, 1.36, FVector2D(0.0, 0.0), FVector2D(0.0, 60.0) };
		Coup.Weather = EPrologueWeather::Embers;

		FPrologueShot& River = Shots.AddDefaulted_GetRef();
		River.PictureName = TEXT("River");
		River.YearLabel = LOCTEXT("Year_River", "1010년 겨울");
		River.Lines = { { LOCTEXT("Narrator_River_1", "거란의 황제는 그 죄를 묻겠다며 직접 군사를 일으켰습니다."), TEXT("Narrator_River_1") },
			{ LOCTEXT("Narrator_River_2", "사료는 그 수를 40만이라 적었습니다. 그들이 압록강을 건넜습니다."), TEXT("Narrator_River_2") } };
		River.Back = { 1.04, 1.13, FVector2D(-16.0, 0.0), FVector2D(14.0, 12.0) };
		River.Front = { 1.05, 1.26, FVector2D(-34.0, 6.0), FVector2D(34.0, 40.0) };
		River.Weather = EPrologueWeather::Blizzard;

		FPrologueShot& Fort = Shots.AddDefaulted_GetRef();
		Fort.PictureName = TEXT("Fort");
		Fort.YearLabel = LOCTEXT("Year_Fort", "흥화진");
		Fort.Lines = { { LOCTEXT("Narrator_Fort_1", "흥화진은 이레 동안 에워싸이고도 문을 열지 않았습니다."), TEXT("Narrator_Fort_1") } };
		Fort.Back = { 1.10, 1.05, FVector2D(40.0, 0.0), FVector2D(-34.0, 0.0) };
		Fort.Front = { 1.12, 1.09, FVector2D(92.0, 20.0), FVector2D(-76.0, 20.0) };
		Fort.Weather = EPrologueWeather::Embers;

		FPrologueShot& Field = Shots.AddDefaulted_GetRef();
		Field.PictureName = TEXT("Field");
		Field.YearLabel = LOCTEXT("Year_Field", "통주");
		Field.Lines = { { LOCTEXT("Narrator_Field_1", "그러나 통주에서, 고려의 군사 3만 명이 돌아오지 못했습니다."), TEXT("Narrator_Field_1") } };
		Field.Back = { 1.14, 1.06, FVector2D(-46.0, 0.0), FVector2D(24.0, 0.0) };
		Field.Front = { 1.24, 1.12, FVector2D(-120.0, 20.0), FVector2D(60.0, 20.0) };
		Field.Weather = EPrologueWeather::Blizzard;

		FPrologueShot& Second = Shots.AddDefaulted_GetRef();
		Second.PictureName = TEXT("Map");
		Second.YearLabel = LOCTEXT("Year_Second", "1010년 섣달");
		Second.Lines = { { LOCTEXT("Narrator_Second_1", "무너지지 않은 성들을 뒤에 남겨 둔 채,"), TEXT("Narrator_Second_1") },
			{ LOCTEXT("Narrator_Second_2", "적은 곧장 개경으로 내려왔습니다."), TEXT("Narrator_Second_2") } };
		Second.Back = { 1.18, 1.36, FVector2D(150.0, 60.0), FVector2D(-60.0, -190.0) };
		Second.Routes = { { RoadToHeunghwajin, 0.1f, 0.2f }, { RoadToGaegyeong, 0.9f, 5.0f } };
		Second.Sites = { { LOCTEXT("Site_Heunghwajin2", "흥화진"), HeunghwajinSpot, 0.2f }, { LOCTEXT("Site_Tongju2", "통주"), TongjuSpot, 0.5f },
			{ LOCTEXT("Site_Seogyeong", "서경"), SeogyeongSpot, 3.0f }, { LOCTEXT("Site_Gaegyeong", "개경"), GaegyeongSpot, 5.0f, true, true } };

		FPrologueShot& Leaving = Shots.AddDefaulted_GetRef();
		Leaving.PictureName = TEXT("Leaving");
		Leaving.YearLabel = LOCTEXT("Year_Leaving", "1010년 음력 12월 28일");
		Leaving.Lines = { { LOCTEXT("Narrator_Leaving_1", "섣달 스무여드레 밤, 임금이 도성을 떠났습니다."), TEXT("Narrator_Leaving_1") },
			{ LOCTEXT("Narrator_Leaving_2", "그 밤, 골목에 남은 사람들의 일은 아무도 적지 않았습니다."), TEXT("Narrator_Leaving_2") } };
		Leaving.Back = { 1.06, 1.12, FVector2D(-26.0, 0.0), FVector2D(44.0, 8.0) };
		Leaving.Front = { 1.08, 1.17, FVector2D(-60.0, 20.0), FVector2D(100.0, 26.0) };
		Leaving.Weather = EPrologueWeather::Snow;

		return Shots;
	}
}

#undef LOCTEXT_NAMESPACE
