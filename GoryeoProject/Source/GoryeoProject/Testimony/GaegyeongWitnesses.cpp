#include "Testimony/GaegyeongWitnesses.h"

#define LOCTEXT_NAMESPACE "GaegyeongWitnesses"

// 아래 대사와 기록은 모두 지어낸 것이다.
// 지채문이 임금의 피란길을 자청해 호종한 일은 한국민족문화대백과 「지채문」에 나온다.
TArray<FWitnessTestimony> GaegyeongWitnesses::GetNightOfDeparture()
{
	TArray<FWitnessTestimony> Witnesses;

	{
		FWitnessTestimony& Witness = Witnesses.AddDefaulted_GetRef();
		Witness.WitnessId = TEXT("JiChaemun");
		Witness.StandingHeight = 198.0f;
		Witness.DisplayName = LOCTEXT("JiChaemun_Name", "지채문");
		Witness.bHistoricalFigure = true;
		Witness.PlaceholderColor = FLinearColor(0.16f, 0.22f, 0.38f);
		Witness.Lines.Add(LOCTEXT("JiChaemun_1", "서리인가. 아직도 떠나지 않고 여기서 무얼 하나."));
		Witness.Lines.Add(LOCTEXT("JiChaemun_2", "성상께서는 오늘 밤 도성을 나서신다. 나는 그 길을 지키겠다고 했다."));
		Witness.Lines.Add(LOCTEXT("JiChaemun_3", "이 밤이 지나면 곁에 몇이나 남아 있을지, 나도 모르겠다."));
		Witness.Lines.Add(LOCTEXT("JiChaemun_4", "적으려거든, 성상께서 무사히 떠나셨다고만 적게."));
		Witness.PlainRecord = LOCTEXT("JiChaemun_Plain", "지채문이 임금을 모시고 밤길을 떠났다. 그는 임금이 무사히 떠났다고만 적으라 했다.");
	}

	{
		FWitnessTestimony& Witness = Witnesses.AddDefaulted_GetRef();
		Witness.WitnessId = TEXT("OpenGateGrandmother");
		Witness.StandingHeight = 135.0f;
		Witness.DisplayName = LOCTEXT("OpenGateGrandmother_Name", "대문을 잠그지 않는 할머니");
		Witness.bHistoricalFigure = false;
		Witness.PlaceholderColor = FLinearColor(0.42f, 0.14f, 0.14f);
		Witness.Lines.Add(LOCTEXT("OpenGateGrandmother_1", "대문은 그냥 두게. 잠그면 안 되네."));
		Witness.Lines.Add(LOCTEXT("OpenGateGrandmother_2", "아들이 통주로 싸우러 갔어. 돌아왔는데 문이 잠겨 있으면 어쩌나."));
		Witness.Lines.Add(LOCTEXT("OpenGateGrandmother_3", "다들 떠나라는데, 내가 없으면 그 아이를 누가 맞아 주겠나."));
		Witness.Lines.Add(LOCTEXT("OpenGateGrandmother_4", "불은 켜 둘 걸세. 멀리서도 보이게."));
		Witness.PlainRecord = LOCTEXT("OpenGateGrandmother_Plain", "한 어머니가 통주로 간 아들을 기다리며 대문을 잠그지 않았다. 밤새 불을 켜 두었다.");
	}

	{
		FWitnessTestimony& Witness = Witnesses.AddDefaulted_GetRef();
		Witness.WitnessId = TEXT("GranaryKeeper");
		Witness.StandingHeight = 161.0f;
		Witness.DisplayName = LOCTEXT("GranaryKeeper_Name", "창고를 연 창고지기");
		Witness.bHistoricalFigure = false;
		Witness.PlaceholderColor = FLinearColor(0.45f, 0.33f, 0.18f);
		Witness.Lines.Add(LOCTEXT("GranaryKeeper_1", "쉿, 문부터 닫게."));
		Witness.Lines.Add(LOCTEXT("GranaryKeeper_2", "나라의 곡식이라지만 지킬 사람이 다 떠났네. 거란군이 먹게 둘 수는 없지 않은가."));
		Witness.Lines.Add(LOCTEXT("GranaryKeeper_3", "골목 사람들을 불러 한 자루씩 들려 보냈네. 내 손으로 했어."));
		Witness.Lines.Add(LOCTEXT("GranaryKeeper_4", "사실대로 적으면 나는 죄인일세. 그래도 없던 일은 아니지 않나."));
		Witness.PlainRecord = LOCTEXT("GranaryKeeper_Plain", "창고지기가 명을 받지 않고 나라의 곡식을 풀었다. 골목 사람들이 한 자루씩 받아 갔다.");
		Witness.bDangerousTruth = true;
		Witness.MaskedRecord = LOCTEXT("GranaryKeeper_Masked", "누군가 나라의 창고를 열어 골목 사람들에게 곡식을 나누어 주었다. 누구였는지는 적지 않는다.");
	}

	{
		FWitnessTestimony& Witness = Witnesses.AddDefaulted_GetRef();
		Witness.WitnessId = TEXT("ChildLearningLetters");
		Witness.StandingHeight = 133.0f;
		Witness.DisplayName = LOCTEXT("ChildLearningLetters_Name", "글을 배우던 아이");
		Witness.bHistoricalFigure = false;
		Witness.PlaceholderColor = FLinearColor(0.20f, 0.32f, 0.16f);
		Witness.Lines.Add(LOCTEXT("ChildLearningLetters_1", "지금 쓰는 거, 글자죠? 저도 조금 배웠어요."));
		Witness.Lines.Add(LOCTEXT("ChildLearningLetters_2", "그런데 제 이름을 배우기 전에 스승님이 떠나셨어요."));
		Witness.Lines.Add(LOCTEXT("ChildLearningLetters_3", "돌이라고 불러요. 그것도 글로 쓸 수 있어요?"));
		Witness.Lines.Add(LOCTEXT("ChildLearningLetters_4", "한 번만 써 주세요. 적어 두면 잃어버려도 찾을 수 있잖아요."));
		Witness.PlainRecord = LOCTEXT("ChildLearningLetters_Plain", "아이의 이름은 돌이다. 글을 배우다 말았고, 제 이름을 써 달라고 했다.");
	}

	return Witnesses;
}

#undef LOCTEXT_NAMESPACE
