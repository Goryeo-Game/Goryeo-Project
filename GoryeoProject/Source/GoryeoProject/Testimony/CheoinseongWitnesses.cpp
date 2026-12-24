#include "Testimony/CheoinseongWitnesses.h"

#define LOCTEXT_NAMESPACE "CheoinseongWitnesses"

// 아래 대사는 모두 지어낸 것이다. 김윤후도 인물만 사료에 나오고, 여기서 하는 말은 창작이다.
TArray<FWitnessTestimony> CheoinseongWitnesses::GetBeforeBattle()
{
	TArray<FWitnessTestimony> Witnesses;

	{
		FWitnessTestimony& Witness = Witnesses.AddDefaulted_GetRef();
		Witness.WitnessId = TEXT("KimYunhu");
		Witness.DisplayName = LOCTEXT("KimYunhu_Name", "김윤후");
		Witness.bHistoricalFigure = true;
		Witness.PlaceholderColor = FLinearColor(0.45f, 0.33f, 0.18f);
		Witness.Lines.Add(LOCTEXT("KimYunhu_1", "백현원에서 지내던 사람이오. 난을 피해 여기까지 왔소."));
		Witness.Lines.Add(LOCTEXT("KimYunhu_2", "둘러보시오. 농사짓던 사람들과 우리 같은 승려들이 모여 있소."));
		Witness.Lines.Add(LOCTEXT("KimYunhu_3", "활을 쥔 손이 떨리는 사람에게, 내가 무슨 말을 해 줄 수 있겠소."));
		Witness.Lines.Add(LOCTEXT("KimYunhu_4", "내 이름은 나중에 적어도 되오. 저 사람들 이름부터 물어보시오."));
	}

	{
		FWitnessTestimony& Witness = Witnesses.AddDefaulted_GetRef();
		Witness.WitnessId = TEXT("BugokFarmer");
		Witness.DisplayName = LOCTEXT("BugokFarmer_Name", "부곡의 농부");
		Witness.bHistoricalFigure = false;
		Witness.PlaceholderColor = FLinearColor(0.20f, 0.32f, 0.16f);
		Witness.Lines.Add(LOCTEXT("BugokFarmer_1", "스님은 글을 아시오? 나는 내 이름도 쓸 줄 모르오."));
		Witness.Lines.Add(LOCTEXT("BugokFarmer_2", "여긴 부곡이오. 나라에 바칠 것은 많고, 사람대접은 덜 받는 땅이지."));
		Witness.Lines.Add(LOCTEXT("BugokFarmer_3", "그래도 아버지가 묻힌 땅이오. 여기를 두고 어디로 가겠소."));
		Witness.Lines.Add(LOCTEXT("BugokFarmer_4", "우리가 싸운 건 아무도 안 적을 거요."));
	}

	{
		FWitnessTestimony& Witness = Witnesses.AddDefaulted_GetRef();
		Witness.WitnessId = TEXT("LostChildMother");
		Witness.DisplayName = LOCTEXT("LostChildMother_Name", "아이를 잃어버린 어머니");
		Witness.bHistoricalFigure = false;
		Witness.PlaceholderColor = FLinearColor(0.42f, 0.14f, 0.14f);
		Witness.Lines.Add(LOCTEXT("LostChildMother_1", "혹시 오시는 길에 아이를 못 보셨습니까. 일곱 살입니다."));
		Witness.Lines.Add(LOCTEXT("LostChildMother_2", "강을 건널 때까지는 손을 잡고 있었습니다. 분명히 잡고 있었습니다."));
		Witness.Lines.Add(LOCTEXT("LostChildMother_3", "왼쪽 눈썹 위에 작은 흉터가 있습니다. 보면 알아볼 수 있을 겁니다."));
		Witness.Lines.Add(LOCTEXT("LostChildMother_4", "적어 주십시오. 글로 남으면 누군가는 읽지 않겠습니까."));
	}

	{
		FWitnessTestimony& Witness = Witnesses.AddDefaulted_GetRef();
		Witness.WitnessId = TEXT("FleeingYouth");
		Witness.DisplayName = LOCTEXT("FleeingYouth_Name", "달아나려는 청년");
		Witness.bHistoricalFigure = false;
		Witness.PlaceholderColor = FLinearColor(0.16f, 0.22f, 0.38f);
		Witness.Lines.Add(LOCTEXT("FleeingYouth_1", "스님, 목소리를 낮춰 주십시오."));
		Witness.Lines.Add(LOCTEXT("FleeingYouth_2", "해가 지면 담을 넘어 달아날 생각이었습니다."));
		Witness.Lines.Add(LOCTEXT("FleeingYouth_3", "활은 배웠습니다. 그런데 사람을 쏘아 본 적은 없습니다."));
		Witness.Lines.Add(LOCTEXT("FleeingYouth_4", "이 말을 그대로 적으시면 저는 벌을 받습니다. 그래도 적으시겠습니까."));
	}

	return Witnesses;
}

#undef LOCTEXT_NAMESPACE
