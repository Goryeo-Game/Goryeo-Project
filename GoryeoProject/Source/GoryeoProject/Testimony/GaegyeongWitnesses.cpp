#include "Testimony/GaegyeongWitnesses.h"

#define LOCTEXT_NAMESPACE "GaegyeongWitnesses"

// 아래 대사와 기록은 모두 지어낸 것이다. 이야기의 전체 흐름은 docs/02_에피소드_1-1_이야기.md에 있다.
// 지채문이 임금의 피란길을 자청해 호종한 일은 한국민족문화대백과 「지채문」에 나온다.
// 목소리 파일의 이름은 대사의 키와 같다. (예: JiChaemun_Open_1.wav)
namespace
{
	const FName HeardJiChaemun(TEXT("JiChaemun"));
	const FName HeardKeeper(TEXT("GranaryKeeper"));
	const FName ToldGrandmother(TEXT("OpenGateGrandmother.Tell"));
	const FName ToldKeeper(TEXT("GranaryKeeper.Tell"));
	/** 불타는 골목에서 할머니가 대문에 손바닥을 찍은 뒤 */
	const FName GateWritten(TEXT("Fire.GateWritten"));

	FWitnessAsk& AddAsk(FWitnessTestimony& Witness, const TCHAR* AskId, const FText& Prompt, const TArray<FText>& Answer)
	{
		FWitnessAsk& Ask = Witness.Asks.AddDefaulted_GetRef();
		Ask.AskId = AskId;
		Ask.Prompt = Prompt;
		Ask.Answer = Answer;
		return Ask;
	}

	FRecordAddition& AddRecord(FWitnessTestimony& Witness, const TArray<FName>& AnyOf, const FText& Text)
	{
		FRecordAddition& Addition = Witness.RecordAdditions.AddDefaulted_GetRef();
		Addition.AnyOf = AnyOf;
		Addition.Text = Text;
		return Addition;
	}

	FWitnessTestimony MakeJiChaemun()
	{
		FWitnessTestimony Witness;
		Witness.WitnessId = TEXT("JiChaemun");
		Witness.StandingHeight = 198.0f;
		Witness.DisplayName = LOCTEXT("JiChaemun_Name", "지채문");
		Witness.bHistoricalFigure = true;
		Witness.PlaceholderColor = FLinearColor(0.16f, 0.22f, 0.38f);
		Witness.AskLimit = 1;
		Witness.Lines = {
			LOCTEXT("JiChaemun_Open_1", "서리인가. 아직도 떠나지 않고 여기서 무얼 하나."),
			LOCTEXT("JiChaemun_Open_2", "성상께서는 오늘 밤 도성을 나서신다. 나는 그 길을 지키겠다고 했다."),
			LOCTEXT("JiChaemun_Open_3", "골목 사람들에게는 말하지 말게. 길이 막히면 성상을 모실 수 없네.") };

		AddAsk(Witness, TEXT("JiChaemun.People"), LOCTEXT("JiChaemun_AskPeople", "저 사람들은 어떻게 합니까"), {
			LOCTEXT("JiChaemun_People_1", "나도 모르겠네. 다 데려갈 수 있다면 자네에게 이런 말을 하겠나.") });
		AddAsk(Witness, TEXT("JiChaemun.Tongju"), LOCTEXT("JiChaemun_AskTongju", "통주에서 돌아온 사람이 있습니까"), {
			LOCTEXT("JiChaemun_Tongju_1", "많지 않네. 누굴 찾는지는 묻지 않겠네. 내가 답할 수 없을 테니.") });

		Witness.Farewell = { LOCTEXT("JiChaemun_Bye_1", "적으려거든, 성상께서 무사히 떠나셨다고만 적게.") };

		Witness.PlainRecord = LOCTEXT("JiChaemun_Plain", "지채문이 임금을 모시고 밤길을 떠났다. 그는 골목 사람들에게 알리지 말라고 했다.");
		AddRecord(Witness, { ToldGrandmother, ToldKeeper }, LOCTEXT("JiChaemun_RecordTold", "나는 그 말을 지키지 않았다."));
		AddRecord(Witness, { ToldGrandmother, ToldKeeper }, LOCTEXT("JiChaemun_RecordKept", "나는 아무에게도 말하지 않았다.")).bWhenMissing = true;
		return Witness;
	}

	FWitnessTestimony MakeGrandmother()
	{
		FWitnessTestimony Witness;
		Witness.WitnessId = TEXT("OpenGateGrandmother");
		Witness.StandingHeight = 135.0f;
		Witness.DisplayName = LOCTEXT("OpenGateGrandmother_Name", "대문을 잠그지 않는 할머니");
		Witness.PlaceholderColor = FLinearColor(0.42f, 0.14f, 0.14f);
		Witness.AskLimit = 2;
		Witness.Lines = {
			LOCTEXT("OpenGateGrandmother_Open_1", "대문은 그냥 두게. 잠그면 안 되네."),
			LOCTEXT("OpenGateGrandmother_Open_2", "아들이 통주로 싸우러 갔어. 돌아왔는데 문이 잠겨 있으면 어쩌나.") };

		AddAsk(Witness, TEXT("OpenGateGrandmother.Son"), LOCTEXT("OpenGateGrandmother_AskSon", "아드님 이름이 무엇입니까"), {
			LOCTEXT("OpenGateGrandmother_Son_1", "바우일세. 그런데 이름은 왜. 적어 두려고?"),
			LOCTEXT("OpenGateGrandmother_Son_2", "그럼 적어 주게. 내가 잊을까 봐가 아니라, 남들이 잊을까 봐 그러네.") });
		AddAsk(Witness, TEXT("OpenGateGrandmother.Stay"), LOCTEXT("OpenGateGrandmother_AskStay", "왜 떠나지 않으십니까"), {
			LOCTEXT("OpenGateGrandmother_Stay_1", "그 아이가 어릴 적에 길을 잃은 적이 있어. 밤이 깊도록 안 오기에 등불을 내걸었지."),
			LOCTEXT("OpenGateGrandmother_Stay_2", "그 불을 보고 찾아왔더군. 이번에도 그럴 걸세.") });
		AddAsk(Witness, TEXT("OpenGateGrandmother.Shoes"), LOCTEXT("OpenGateGrandmother_AskShoes", "아드님은 어떤 사람입니까"), {
			LOCTEXT("OpenGateGrandmother_Shoes_1", "제 신은 해진 걸 신고, 내 신부터 삼아 놓고 갔네."),
			LOCTEXT("OpenGateGrandmother_Shoes_2", "아까워서 여태 못 신었어. 돌아오면 그때 신으려고.") });

		FWitnessAsk& Sack = AddAsk(Witness, TEXT("OpenGateGrandmother.Sack"), LOCTEXT("OpenGateGrandmother_AskSack", "마당의 곡식 자루를 가리킨다"), {
			LOCTEXT("OpenGateGrandmother_Sack_1", "그건 못 본 걸로 하게. 준 사람이 다치네."),
			LOCTEXT("OpenGateGrandmother_Sack_2", "바우 몫으로 밥을 지었는데, 돌이가 와서 한 그릇 먹고 갔어. 잘 먹더구먼.") });
		Sack.RequiredKnowledge = HeardKeeper;
		Sack.bFree = true;

		FWitnessAsk& Tell = AddAsk(Witness, TEXT("OpenGateGrandmother.Tell"), LOCTEXT("OpenGateGrandmother_AskTell", "임금이 오늘 밤 떠난다고 알린다"), {
			LOCTEXT("OpenGateGrandmother_Tell_1", "임금이 떠나시면, 내 아들은 누가 맞아 주나.") });
		Tell.RequiredKnowledge = HeardJiChaemun;
		Tell.bFree = true;

		Witness.Farewell = { LOCTEXT("OpenGateGrandmother_Bye_1", "이제 가 보게. 자네도 갈 길이 있지 않나.") };

		Witness.PlainRecord = LOCTEXT("OpenGateGrandmother_Plain", "한 어머니가 통주로 간 아들을 기다리며 대문을 잠그지 않았다.");
		AddRecord(Witness, { TEXT("OpenGateGrandmother.Son") }, LOCTEXT("OpenGateGrandmother_RecordSon", "아들의 이름은 바우다."));
		AddRecord(Witness, { TEXT("OpenGateGrandmother.Stay") }, LOCTEXT("OpenGateGrandmother_RecordStay", "보고 찾아오라고 밤새 등불을 켜 두었다."));
		AddRecord(Witness, { TEXT("OpenGateGrandmother.Shoes") }, LOCTEXT("OpenGateGrandmother_RecordShoes", "아들이 삼아 준 신은 아까워 신지 못했다."));
		AddRecord(Witness, { GateWritten }, LOCTEXT("OpenGateGrandmother_RecordGate", "집을 떠나던 날, 그 문에 손을 찍어 두었다."));
		return Witness;
	}

	FWitnessTestimony MakeGranaryKeeper()
	{
		FWitnessTestimony Witness;
		Witness.WitnessId = TEXT("GranaryKeeper");
		Witness.StandingHeight = 161.0f;
		Witness.DisplayName = LOCTEXT("GranaryKeeper_Name", "창고를 연 창고지기");
		Witness.PlaceholderColor = FLinearColor(0.45f, 0.33f, 0.18f);
		Witness.AskLimit = 2;
		Witness.Lines = {
			LOCTEXT("GranaryKeeper_Open_1", "쉿, 문부터 닫게."),
			LOCTEXT("GranaryKeeper_Open_2", "나라의 곡식이라지만 지킬 사람이 다 떠났네. 거란군이 먹게 둘 수는 없지 않은가."),
			LOCTEXT("GranaryKeeper_Open_3", "그래서 골목 사람들에게 나눠 주었네. 내 손으로 했어.") };

		AddAsk(Witness, TEXT("GranaryKeeper.Why"), LOCTEXT("GranaryKeeper_AskWhy", "왜 문을 여셨습니까"), {
			LOCTEXT("GranaryKeeper_Why_1", "어릴 적 흉년에 이 문 앞에서 동생을 잃었네."),
			LOCTEXT("GranaryKeeper_Why_2", "안에 곡식이 있었는데도, 문은 끝내 열리지 않았어.") });
		AddAsk(Witness, TEXT("GranaryKeeper.Ledger"), LOCTEXT("GranaryKeeper_AskLedger", "누가 받아 갔습니까"), {
			LOCTEXT("GranaryKeeper_Ledger_1", "여기 장부에 다 적어 두었네. 열일곱 집에 한 자루씩."),
			LOCTEXT("GranaryKeeper_Ledger_2", "대문 안 잠그는 그 집도 있지. 훔쳐 간 사람은 하나도 없네.") });
		AddAsk(Witness, TEXT("GranaryKeeper.Fear"), LOCTEXT("GranaryKeeper_AskFear", "벌이 두렵지 않으십니까"), {
			LOCTEXT("GranaryKeeper_Fear_1", "두렵지. 그래도 혼자만 알고 있으면 없던 일이 될까 봐, 그게 더 두렵네.") });

		FWitnessAsk& Tell = AddAsk(Witness, TEXT("GranaryKeeper.Tell"), LOCTEXT("GranaryKeeper_AskTell", "임금이 오늘 밤 떠난다고 알린다"), {
			LOCTEXT("GranaryKeeper_Tell_1", "그럼 더 서둘러야겠군. 옆집들에도 일러 줘야겠네.") });
		Tell.RequiredKnowledge = HeardJiChaemun;
		Tell.bFree = true;

		Witness.Farewell = { LOCTEXT("GranaryKeeper_Bye_1", "적으려거든 내 이름도 적게. 누가 열었는지 모르면, 받아 간 사람들이 도둑이 되네.") };

		Witness.bDangerousTruth = true;
		Witness.PlainRecord = LOCTEXT("GranaryKeeper_Plain", "창고지기가 명을 받지 않고 나라의 창고를 열었다. 골목 사람들은 훔치지 않았다. 그가 나눠 주었다.");
		// 이름을 가리면 골목 사람들의 결백이 흐려진다. 일부러 '가져갔다'로 쓴다.
		Witness.MaskedRecord = LOCTEXT("GranaryKeeper_Masked", "누군가 나라의 창고를 열어 골목 사람들이 곡식을 가져갔다. 누가 열었는지는 적지 않는다.");
		AddRecord(Witness, { TEXT("GranaryKeeper.Ledger") }, LOCTEXT("GranaryKeeper_RecordLedger", "열일곱 집에 한 자루씩이었다."));
		// 문을 연 까닭을 적으면 누구인지 드러난다.
		AddRecord(Witness, { TEXT("GranaryKeeper.Why") }, LOCTEXT("GranaryKeeper_RecordWhy", "어릴 적 그 문 앞에서 동생을 잃은 사람이다.")).bPlainOnly = true;
		return Witness;
	}

	FWitnessTestimony MakeChild()
	{
		const FName TaughtName(TEXT("ChildLearningLetters.Stone"));

		FWitnessTestimony Witness;
		Witness.WitnessId = TEXT("ChildLearningLetters");
		Witness.StandingHeight = 133.0f;
		Witness.DisplayName = LOCTEXT("ChildLearningLetters_Name", "글을 배우던 아이");
		Witness.PlaceholderColor = FLinearColor(0.20f, 0.32f, 0.16f);
		Witness.AskLimit = 1;
		Witness.Lines = {
			LOCTEXT("ChildLearningLetters_Open_1", "지금 쓰는 거, 글자죠? 저도 조금 배웠어요."),
			LOCTEXT("ChildLearningLetters_Open_2", "그런데 제 이름을 배우기 전에 스승님이 떠나셨어요."),
			LOCTEXT("ChildLearningLetters_Open_3", "돌이라고 불러요. 그것도 글로 쓸 수 있어요?") };

		// 이름 글자를 먼저 써 준 뒤에 한 글자를 더 가르친다.
		AddAsk(Witness, TEXT("ChildLearningLetters.Stone"), LOCTEXT("ChildLearningLetters_AskStone", "눈 위에 石(돌)을 써 준다"), {
			LOCTEXT("ChildLearningLetters_Stone_1", "이게 저예요? 생각보다 작네."),
			LOCTEXT("ChildLearningLetters_Stone_2", "그럼 이제 잃어버려도 찾을 수 있겠다. 하나만 더 알려 주세요.") }).bFree = true;
		AddAsk(Witness, TEXT("ChildLearningLetters.Home"), LOCTEXT("ChildLearningLetters_AskHome", "家(집)를 가르친다"), {
			LOCTEXT("ChildLearningLetters_Home_1", "집이요? 저는 집이 없는데."),
			LOCTEXT("ChildLearningLetters_Home_2", "그럼 할머니네 집 할래요. 아까 밥도 주셨어요.") }).RequiredKnowledge = TaughtName;
		AddAsk(Witness, TEXT("ChildLearningLetters.Live"), LOCTEXT("ChildLearningLetters_AskLive", "生(살다)을 가르친다"), {
			LOCTEXT("ChildLearningLetters_Live_1", "이건 쉬워요. 풀이 나는 것 같아요."),
			LOCTEXT("ChildLearningLetters_Live_2", "겨울인데도 나요?") }).RequiredKnowledge = TaughtName;
		AddAsk(Witness, TEXT("ChildLearningLetters.Go"), LOCTEXT("ChildLearningLetters_AskGo", "去(가다)를 가르친다"), {
			LOCTEXT("ChildLearningLetters_Go_1", "스승님도 이 글자처럼 가신 거예요?"),
			LOCTEXT("ChildLearningLetters_Go_2", "그럼 오는 글자도 있겠네요. 그건 다음에 알려 주세요.") }).RequiredKnowledge = TaughtName;

		Witness.Farewell = { LOCTEXT("ChildLearningLetters_Bye_1", "또 여기 오실 거죠? 안 잊어버리게 계속 써 볼게요.") };

		Witness.PlainRecord = LOCTEXT("ChildLearningLetters_Plain", "아이의 이름은 돌이다. 글을 배우다 말았다.");
		AddRecord(Witness, { TaughtName }, LOCTEXT("ChildLearningLetters_RecordStone", "눈 위에 제 이름을 처음 썼다."));
		AddRecord(Witness, { TEXT("ChildLearningLetters.Home") }, LOCTEXT("ChildLearningLetters_RecordHome", "그 옆에는 집이라고 썼다."));
		AddRecord(Witness, { TEXT("ChildLearningLetters.Live") }, LOCTEXT("ChildLearningLetters_RecordLive", "그 옆에는 살다라고 썼다."));
		AddRecord(Witness, { TEXT("ChildLearningLetters.Go") }, LOCTEXT("ChildLearningLetters_RecordGo", "그 옆에는 가다라고 썼다."));
		return Witness;
	}
}

TArray<FWitnessTestimony> GaegyeongWitnesses::GetNightOfDeparture()
{
	return { MakeJiChaemun(), MakeGrandmother(), MakeGranaryKeeper(), MakeChild() };
}

#undef LOCTEXT_NAMESPACE
