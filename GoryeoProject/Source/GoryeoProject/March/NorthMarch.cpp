#include "March/NorthMarch.h"
#include "Story/PassingDaysActor.h"

#define LOCTEXT_NAMESPACE "NorthMarch"

// 포로를 줄에 묶어 끌고 가던 모습은 기록을 찾지 못해 지어낸 것이다.
// 목소리 파일의 이름은 대사의 키와 같다. (예: Makdong1_Open_1.wav)
namespace NorthMarchText
{
	const FName KnowsSonName(TEXT("OpenGateGrandmother.Son"));

	FWitnessAsk& AddReply(FWitnessTestimony& Witness, const TCHAR* AskId, const FText& Prompt, const TArray<FText>& Answer)
	{
		FWitnessAsk& Ask = Witness.Asks.AddDefaulted_GetRef();
		Ask.AskId = AskId;
		Ask.Prompt = Prompt;
		Ask.Answer = Answer;
		return Ask;
	}

	FWitnessTestimony MakeWitness(const TCHAR* WitnessId, const FText& DisplayName, float SittingHeight)
	{
		FWitnessTestimony Witness;
		Witness.WitnessId = WitnessId;
		Witness.DisplayName = DisplayName;
		Witness.StandingHeight = SittingHeight;
		Witness.AskLimit = 1;
		Witness.bForRecord = false;
		return Witness;
	}

	FWitnessTestimony MakeFirstMakdong()
	{
		FWitnessTestimony Witness = MakeWitness(TEXT("Makdong1"), LOCTEXT("Makdong_Unknown", "옆에 묶인 노인"), 122.0f);
		Witness.Lines = {
			LOCTEXT("Makdong1_Open_1", "자네, 이름이 뭔가."),
			LOCTEXT("Makdong1_Open_2", "아니, 대답은 됐네. 내가 먼저 하지. 막동일세. 옹기 굽는 막동이."),
			LOCTEXT("Makdong1_Open_3", "여기선 다들 이렇게 해. 옆 사람 이름을 외워 두는 거야. 누구 하나라도 돌아가면, 가서 말해 주라고."),
			LOCTEXT("Makdong1_Open_4", "내가 구운 독은 바닥에 엄지 자국이 있네. 어디서 보거든 난 줄 알게.") };
		AddReply(Witness, TEXT("Makdong1.Again"), LOCTEXT("Makdong1_AskAgain", "이름을 한 번 더 말해 주십시오"), {
			LOCTEXT("Makdong1_Again_1", "막동. 막내라고 막동이야. 이 나이에도 막내지.") });
		AddReply(Witness, TEXT("Makdong1.Whom"), LOCTEXT("Makdong1_AskWhom", "돌아가면 누구에게 전합니까"), {
			LOCTEXT("Makdong1_Whom_1", "딸이 하나 있네. 산 너머로 시집갔지."),
			LOCTEXT("Makdong1_Whom_2", "아비가 어디쯤 걸었는지만 알려 주게. 다른 말은 말고.") });
		Witness.Farewell = { LOCTEXT("Makdong1_Bye_1", "눈 좀 붙이게. 내일도 앞사람 발뒤꿈치만 보고 걷는 거야.") };
		return Witness;
	}

	FWitnessTestimony MakeFirstGopdan()
	{
		FWitnessTestimony Witness = MakeWitness(TEXT("Gopdan1"), LOCTEXT("Gopdan_Unknown", "뒤에 묶인 아낙"), 116.0f);
		Witness.Lines = {
			LOCTEXT("Gopdan1_Open_1", "저 소리 들려요? 저번에도 들었어요. 곽주에서요."),
			LOCTEXT("Gopdan1_Open_2", "그 소리가 나고 나서 문이 열렸어요. 그래서 한 번은 살았지요."),
			LOCTEXT("Gopdan1_Open_3", "곱단이에요. 두 번째라, 이번엔 신발이라도 신고 잡혔네요.") };
		AddReply(Witness, TEXT("Gopdan1.Again"), LOCTEXT("Gopdan1_AskAgain", "이름을 한 번 더 말해 주십시오"), {
			LOCTEXT("Gopdan1_Again_1", "곱단. 고운 데는 하나도 없는데 곱단이에요.") });
		AddReply(Witness, TEXT("Gopdan1.Why"), LOCTEXT("Gopdan1_AskWhy", "왜 다시 잡히셨습니까"), {
			LOCTEXT("Gopdan1_Why_1", "집에 가다가요. 아궁이에 불을 안 끄고 나온 것 같아서."),
			LOCTEXT("Gopdan1_Why_2", "우습지요. 집이 있는지 없는지도 모르면서.") });
		Witness.Farewell = { LOCTEXT("Gopdan1_Bye_1", "이 아이 이름도 물어봐 줘요. 말을 시키면 덜 울어요.") };
		return Witness;
	}

	FWitnessTestimony MakeFirstSoli()
	{
		FWitnessTestimony Witness = MakeWitness(TEXT("Soli1"), LOCTEXT("Soli_Unknown", "아낙 곁의 아이"), 98.0f);
		Witness.Lines = {
			LOCTEXT("Soli1_Open_1", "저는 솔이예요. 솔나무 할 때 솔."),
			LOCTEXT("Soli1_Open_2", "언니를 놓쳤어요. 언니는 노래를 잘해요. 저는 못하고요."),
			LOCTEXT("Soli1_Open_3", "그러니까 어디서 노래가 들리면, 그게 우리 언니예요.") };
		AddReply(Witness, TEXT("Soli1.Again"), LOCTEXT("Soli1_AskAgain", "이름을 한 번 더 말해 주겠니"), {
			LOCTEXT("Soli1_Again_1", "솔이요. 세 번 말하면 안 잊어버린대요. 솔이, 솔이, 솔이.") });
		AddReply(Witness, TEXT("Soli1.Sister"), LOCTEXT("Soli1_AskSister", "언니 이름은 무엇이니"), {
			LOCTEXT("Soli1_Sister_1", "달래요. 산에 나는 달래. 언니 이름도 외워 줄 거예요?") });
		Witness.Farewell = { LOCTEXT("Soli1_Bye_1", "내일도 여기 옆에 있을 거죠?") };
		return Witness;
	}

	FWitnessTestimony MakeSecondHandol()
	{
		FWitnessTestimony Witness = MakeWitness(TEXT("Handol2"), LOCTEXT("Handol_Unknown", "앞에 묶인 군사"), 126.0f);
		Witness.Lines = {
			LOCTEXT("Handol2_Open_1", "한돌이야. 통주에서 잡혔어. 어깨는 그때 다친 거고."),
			LOCTEXT("Handol2_Open_2", "이모가 솜옷을 보내 준댔는데. 이 꼴로는 받지도 못하겠네."),
			LOCTEXT("Handol2_Open_3", "저자 보이지. 밥 들고 오는 놈. 우리 마을로 오는 길을 저자가 가르쳐 줬어.") };
		AddReply(Witness, TEXT("Handol2.Again"), LOCTEXT("Handol2_AskAgain", "이름을 한 번 더 말해 주십시오"), {
			LOCTEXT("Handol2_Again_1", "한돌. 큰 돌이라는 뜻이야. 이름값을 못 했지.") });
		AddReply(Witness, TEXT("Handol2.Arm"), LOCTEXT("Handol2_AskArm", "어깨는 괜찮습니까"), {
			LOCTEXT("Handol2_Arm_1", "걸을 만해. 못 걷는다고 하면 두고 가니까.") });
		Witness.Farewell = { LOCTEXT("Handol2_Bye_1", "저자가 주는 밥은 안 먹어. 자네도 알아서 해.") };
		return Witness;
	}

	FWitnessTestimony MakeSecondKkeutsoe()
	{
		FWitnessTestimony Witness = MakeWitness(TEXT("Kkeutsoe2"), LOCTEXT("Kkeutsoe_Name", "밥을 받아 온 사내"), 118.0f);
		Witness.Lines = {
			LOCTEXT("Kkeutsoe2_Open_1", "먹게. 식기 전에."),
			LOCTEXT("Kkeutsoe2_Open_2", "저 사람은 안 먹겠다지. 그럼 저 아이라도 먹이게.") };
		AddReply(Witness, TEXT("Kkeutsoe2.Name"), LOCTEXT("Kkeutsoe2_AskName", "이름이 어떻게 되십니까"), {
			LOCTEXT("Kkeutsoe2_Name_1", "내 이름은 듣지 말게. 외울 이름도 많을 텐데.") });
		AddReply(Witness, TEXT("Kkeutsoe2.Road"), LOCTEXT("Kkeutsoe2_AskRoad", "왜 길을 알려 주었습니까"), {
			LOCTEXT("Kkeutsoe2_Road_1", "칼이 목에 닿으니까, 길이 술술 나오더군."),
			LOCTEXT("Kkeutsoe2_Road_2", "그 길 끝에 마을이 있는 줄 알면서.") });
		Witness.Farewell = { LOCTEXT("Kkeutsoe2_Bye_1", "밥은 여기 두고 가네.") };
		return Witness;
	}

	FWitnessTestimony MakeThirdBau(bool bKnowsName)
	{
		FWitnessTestimony Witness = MakeWitness(TEXT("Bau3"), LOCTEXT("Bau_Unknown", "아이의 짐을 진 사내"), 126.0f);
		Witness.Lines = {
			LOCTEXT("Bau3_Open_1", "무겁지 않습니다. 집에서도 늘 지게를 졌어요."),
			LOCTEXT("Bau3_Open_2", "우리 집 문은 안 잠가요. 어머니가 못 잠그게 하셔서."),
			LOCTEXT("Bau3_Open_3", "지금쯤 바람이 들 텐데. 그거 하나가 걸립니다.") };
		// 1-1에서 할머니에게 아들의 이름을 물었다면 먼저 알아본다.
		if (bKnowsName)
		{
			AddReply(Witness, TEXT("Bau3.Known"), LOCTEXT("Bau3_AskKnown", "혹시, 바우 아닙니까"), {
				LOCTEXT("Bau3_Known_1", "그걸 어떻게 압니까."),
				LOCTEXT("Bau3_Known_2", "어머니를 보셨습니까? 언제요. 어디서요.") });
		}
		else
		{
			AddReply(Witness, TEXT("Bau3.Unknown"), LOCTEXT("Bau3_AskUnknown", "통주로 간 아들을 기다리는 집을 압니다"), {
				LOCTEXT("Bau3_Unknown_1", "그 집 문에 등불이 걸려 있었습니까?"),
				LOCTEXT("Bau3_Unknown_2", "바우예요. 제가 그 집 아들입니다. 바우요.") });
		}
		FWitnessAsk& Letter = AddReply(Witness, TEXT("Bau3.Letter"), LOCTEXT("Bau3_AskLetter", "대문에 어머니의 글이 남아 있다고 알린다"), {
			LOCTEXT("Bau3_Letter_1", "글이라고요. 저는 글을 모릅니다."),
			LOCTEXT("Bau3_Letter_2", "아니, 말하지 마십시오. 직접 보고 싶습니다. 거기까지만 데려다주십시오.") });
		Letter.RequiredKnowledge = bKnowsName ? TEXT("Bau3.Known") : TEXT("Bau3.Unknown");
		Letter.bFree = true;
		Witness.Farewell = { LOCTEXT("Bau3_Bye_1", "내일은 제가 눈을 밟아 놓겠습니다. 그럼 뒤가 덜 미끄러워요.") };
		return Witness;
	}

	FWitnessTestimony MakeThirdMakdong()
	{
		FWitnessTestimony Witness = MakeWitness(TEXT("Makdong3"), LOCTEXT("Makdong_Name", "막동"), 122.0f);
		Witness.Lines = {
			LOCTEXT("Makdong3_Open_1", "왜 안 자고 있나."),
			LOCTEXT("Makdong3_Open_2", "어제 길가에서 깨진 독을 봤네. 바닥에 내 엄지가 찍혀 있더군."),
			LOCTEXT("Makdong3_Open_3", "누가 오래 쓰다 갔나 봐. 그거면 됐지, 뭐.") };
		AddReply(Witness, TEXT("Makdong3.Daughter"), LOCTEXT("Makdong3_AskDaughter", "따님의 이름을 묻는다"), {
			LOCTEXT("Makdong3_Daughter_1", "분이. 웃으면 제 어미를 꼭 닮았어.") });
		AddReply(Witness, TEXT("Makdong3.Call"), LOCTEXT("Makdong3_AskCall", "이름을 불러 본다"), {
			LOCTEXT("Makdong3_Call_1", "그래, 막동이. 누가 불러 주는 게 얼마 만인지.") });
		Witness.Farewell = { LOCTEXT("Makdong3_Bye_1", "먼저 자네. 자네도 얼른 자.") };
		return Witness;
	}

	FWitnessTestimony MakeLastGopdan()
	{
		FWitnessTestimony Witness = MakeWitness(TEXT("Gopdan4"), LOCTEXT("Gopdan_Name", "곱단"), 154.0f);
		Witness.Lines = {
			LOCTEXT("Gopdan4_Open_1", "저 자리가 비었어요."),
			LOCTEXT("Gopdan4_Open_2", "간밤에 기침이 그치길래, 겨우 잠드신 줄만 알았어요."),
			LOCTEXT("Gopdan4_Open_3", "그 어르신 이름, 외웠지요? 뭐라고 하셨지요?") };
		AddReply(Witness, TEXT("Gopdan4.Wrong"), LOCTEXT("Gopdan4_AskWrong", "막쇠라고 하셨습니다"), {
			LOCTEXT("Gopdan4_Wrong_1", "막쇠. 막쇠였나요. 아닌 것 같은데, 나도 이제 모르겠어요.") });
		AddReply(Witness, TEXT("Gopdan4.Right"), LOCTEXT("Gopdan4_AskRight", "막동이라고 하셨습니다"), {
			LOCTEXT("Gopdan4_Right_1", "막동. 맞아요. 옹기 굽는 막동이."),
			LOCTEXT("Gopdan4_Right_2", "됐어요. 그럼 됐어요.") });
		AddReply(Witness, TEXT("Gopdan4.Other"), LOCTEXT("Gopdan4_AskOther", "만덕이라고 하셨습니다"), {
			LOCTEXT("Gopdan4_Other_1", "만덕이요? 그런 이름은 아니었던 것 같은데. 어쩌면 좋아.") });
		Witness.Farewell = { LOCTEXT("Gopdan4_Bye_1", "가야 해요. 저 사람들이 말에 올랐어요.") };
		return Witness;
	}

	FMarchLine MakeLine(const TCHAR* SpeakerId, const TCHAR* VoiceName, const FText& Text, float WalkedDistance = -1.0f)
	{
		FMarchLine Line;
		Line.SpeakerId = SpeakerId;
		Line.VoiceName = VoiceName;
		Line.Text = Text;
		Line.WalkedDistance = WalkedDistance;
		return Line;
	}

	FStoryDay MakeDay(const FText& DayName, const TArray<FText>& Rows)
	{
		FStoryDay Day;
		Day.DayName = DayName;
		Day.Rows = Rows;
		return Day;
	}
}

namespace NorthMarch
{
	bool IsNight(EMarchStage Stage)
	{
		return Stage == EMarchStage::FirstNight || Stage == EMarchStage::SecondNight || Stage == EMarchStage::ThirdNight;
	}

	FText GetTitle(EMarchStage Stage)
	{
		switch (Stage)
		{
		case EMarchStage::FirstNight:
			return LOCTEXT("Title_FirstNight", "첫째 밤");
		case EMarchStage::SecondNight:
			return LOCTEXT("Title_SecondNight", "둘째 밤");
		case EMarchStage::ThirdNight:
			return LOCTEXT("Title_ThirdNight", "셋째 밤");
		default:
			return LOCTEXT("Title_Road", "끌려가는 길");
		}
	}

	TArray<FWitnessTestimony> GetWitnesses(EMarchStage Stage, const TSet<FName>& Knowledge)
	{
		using namespace NorthMarchText;

		switch (Stage)
		{
		case EMarchStage::FirstNight:
			return { MakeFirstMakdong(), MakeFirstGopdan(), MakeFirstSoli() };
		case EMarchStage::SecondNight:
			return { MakeSecondHandol(), MakeSecondKkeutsoe() };
		case EMarchStage::ThirdNight:
			return { MakeThirdBau(Knowledge.Contains(KnowsSonName)), MakeThirdMakdong() };
		case EMarchStage::LastMorning:
			return { MakeLastGopdan() };
		default:
			return {};
		}
	}

	TArray<FMarchLine> GetLines(EMarchStage Stage)
	{
		using namespace NorthMarchText;

		switch (Stage)
		{
		case EMarchStage::FirstDay:
			return {
				MakeLine(TEXT("Makdong"), TEXT("Makdong_DayOne_1"), LOCTEXT("Makdong_DayOne_1", "처음이지? 앞사람 발뒤꿈치만 보게. 멀리 보면 못 걸어."), 500.0f),
				MakeLine(TEXT("Makdong"), TEXT("Makdong_DayOne_2"), LOCTEXT("Makdong_DayOne_2", "품에 든 게 뭔지는 모르겠네만, 꺼내지 말게. 뺏기네."), 1500.0f),
				MakeLine(TEXT("Gopdan"), TEXT("Gopdan_DayOne_1"), LOCTEXT("Gopdan_DayOne_1", "저 집도 굴뚝이 식었네요. 밥때인데."), 2700.0f),
				MakeLine(TEXT("Makdong"), TEXT("Makdong_DayOne_3"), LOCTEXT("Makdong_DayOne_3", "해가 넘어가는군. 오늘은 여기까지인가 보네."), 5500.0f) };
		case EMarchStage::SecondDay:
			return {
				MakeLine(TEXT("Soli"), TEXT("Soli_DayTwo_1"), LOCTEXT("Soli_DayTwo_1", "신발에 눈이 들어갔어요."), 350.0f),
				MakeLine(TEXT("Gopdan"), TEXT("Gopdan_DayTwo_1"), LOCTEXT("Gopdan_DayTwo_1", "얼음이 얇은 데가 있어요. 앞사람 디딘 데만 디뎌요."), 1450.0f),
				MakeLine(TEXT("Soli"), TEXT("Soli_DayTwo_2"), LOCTEXT("Soli_DayTwo_2", "방금 누가 노래했어요?"), 5150.0f),
				MakeLine(TEXT("Gopdan"), TEXT("Gopdan_DayTwo_2"), LOCTEXT("Gopdan_DayTwo_2", "바람 소리야. 그래도 잘 들어 두자."), 5450.0f) };
		case EMarchStage::ThirdDay:
			return {
				MakeLine(TEXT("Handol"), TEXT("Handol_DayThree_1"), LOCTEXT("Handol_DayThree_1", "어깨가 얼었나. 이제는 아프지도 않네."), 450.0f),
				MakeLine(TEXT("Handol"), TEXT("Handol_DayThree_2"), LOCTEXT("Handol_DayThree_2", "저거, 솜옷 같은데. 아니, 그럴 리가 없지."), 1750.0f),
				MakeLine(TEXT("Makdong"), TEXT("Makdong_DayThree_1"), LOCTEXT("Makdong_DayThree_1", "좀 천천히 가면 안 되나. 농담일세, 농담."), 2700.0f),
				MakeLine(TEXT("Kkeutsoe"), TEXT("Kkeutsoe_DayThree_1"), LOCTEXT("Kkeutsoe_DayThree_1", "왼쪽은 눈이 깊소. 이쪽으로 가시오."), 3850.0f),
				MakeLine(TEXT("Handol"), TEXT("Handol_DayThree_3"), LOCTEXT("Handol_DayThree_3", "또 길을 파는군."), 4250.0f) };
		case EMarchStage::LastMorning:
			return {
				MakeLine(TEXT("Bau"), TEXT("Bau_DayFour_1"), LOCTEXT("Bau_DayFour_1", "제가 앞에서 밟겠습니다. 그 자리로 디디십시오."), 250.0f) };
		default:
			return {};
		}
	}

	FMarchLine GetEventLine(FName EventName)
	{
		using namespace NorthMarchText;

		if (EventName == TEXT("RopeTight"))
		{
			return MakeLine(TEXT("Makdong"), TEXT("Makdong_Event_1"), LOCTEXT("Makdong_Event_1", "발을 맞추게. 자네가 멈추면 뒤가 다 넘어져."));
		}
		if (EventName == TEXT("RiderComes"))
		{
			return MakeLine(TEXT("Makdong"), TEXT("Makdong_Event_2"), LOCTEXT("Makdong_Event_2", "말 온다. 땅만 보게."));
		}
		if (EventName == TEXT("RiderStops"))
		{
			return MakeLine(TEXT("Makdong"), TEXT("Makdong_Event_3"), LOCTEXT("Makdong_Event_3", "어이쿠, 다리야. 늙은이가 발이 걸려서 그만."));
		}
		if (EventName == TEXT("RiderGone"))
		{
			return MakeLine(TEXT("Makdong"), TEXT("Makdong_Event_4"), LOCTEXT("Makdong_Event_4", "갔네. 잘 참았어."));
		}
		if (EventName == TEXT("SoliTired"))
		{
			return MakeLine(TEXT("Soli"), TEXT("Soli_Event_1"), LOCTEXT("Soli_Event_1", "발이 자꾸 안 따라와요."));
		}
		if (EventName == TEXT("SoliHelped"))
		{
			return MakeLine(TEXT("Bau"), TEXT("Bau_Event_1"), LOCTEXT("Bau_Event_1", "보따리는 내가 들게. 이제 따라올 수 있지?"));
		}
		return MakeLine(TEXT("Bau"), TEXT("Bau_Event_2"), LOCTEXT("Bau_Event_2", "천천히 갑시다. 아이가 넘어졌어요."));
	}

	TArray<FMarchHint> GetHints(EMarchStage Stage)
	{
		switch (Stage)
		{
		case EMarchStage::FirstDay:
			return { { TEXT("Hint_Village"), LOCTEXT("Hint_Village_Title", "불탄 마을"), LOCTEXT("Hint_Village_Body", "지붕은 다 타고 벽만 남았다. 아궁이에 솥이 걸린 채다.") } };
		case EMarchStage::SecondDay:
			return {
				{ TEXT("Hint_Shoe"), LOCTEXT("Hint_Shoe_Title", "짚신 한 짝"), LOCTEXT("Hint_Shoe_Body", "눈 위에 한 짝만 남아 있다. 신발도 다 못 신고 끌려간 사람이 있었다.") },
				{ TEXT("Hint_Jar"), LOCTEXT("Hint_Jar_Title", "깨진 독"), LOCTEXT("Hint_Jar_Body", "밑동만 남은 독이 있다. 바닥에 엄지 자국이 하나 찍혀 있다.") } };
		case EMarchStage::ThirdDay:
			return {
				{ TEXT("Hint_Cloth"), LOCTEXT("Hint_Cloth_Title", "솜옷 조각"), LOCTEXT("Hint_Cloth_Body", "뜯긴 솜옷 자락이 가지에 걸려 있다. 바느질이 촘촘하다.") },
				{ TEXT("Hint_Fork"), LOCTEXT("Hint_Fork_Title", "갈림길의 돌무더기"), LOCTEXT("Hint_Fork_Body", "길이 둘로 갈라진다. 어느 쪽인지 묻는 군사들 앞에 그 사내가 서 있다.") } };
		default:
			return {};
		}
	}

	FText GetSpeakerName(const FString& SpeakerId, const TSet<FName>& Knowledge)
	{
		if (SpeakerId == TEXT("Makdong"))
		{
			return Knowledge.Contains(TEXT("Makdong1")) ? LOCTEXT("Makdong_Name2", "막동") : LOCTEXT("Makdong_Unknown2", "옆에 묶인 노인");
		}
		if (SpeakerId == TEXT("Gopdan"))
		{
			return Knowledge.Contains(TEXT("Gopdan1")) ? LOCTEXT("Gopdan_Name2", "곱단") : LOCTEXT("Gopdan_Unknown2", "뒤에 묶인 아낙");
		}
		if (SpeakerId == TEXT("Soli"))
		{
			return Knowledge.Contains(TEXT("Soli1")) ? LOCTEXT("Soli_Name2", "솔이") : LOCTEXT("Soli_Unknown2", "아낙 곁의 아이");
		}
		if (SpeakerId == TEXT("Handol"))
		{
			return Knowledge.Contains(TEXT("Handol2")) ? LOCTEXT("Handol_Name2", "한돌") : LOCTEXT("Handol_Unknown2", "앞에 묶인 군사");
		}
		if (SpeakerId == TEXT("Bau"))
		{
			return Knowledge.Contains(TEXT("Bau3.Known")) || Knowledge.Contains(TEXT("Bau3.Unknown")) ? LOCTEXT("Bau_Name2", "바우") : LOCTEXT("Bau_Unknown2", "아이의 짐을 진 사내");
		}
		return LOCTEXT("Kkeutsoe_Unknown2", "길을 안내하는 사내");
	}

	FPassingDaysScene GetPassage(EMarchStage Stage)
	{
		using namespace NorthMarchText;

		FPassingDaysScene Scene;
		Scene.CoverSeconds = 2.4f;
		switch (Stage)
		{
		case EMarchStage::FirstDay:
			// 앞 이야기의 마지막 화면이 이미 어둡다.
			Scene.CoverSeconds = 0.05f;
			Scene.Days = {
				MakeDay(LOCTEXT("Passage_Episode", "에피소드 1-2"), { LOCTEXT("Passage_Episode_1", "대문에 남은 글을 전하려고 북쪽으로 갔다."), LOCTEXT("Passage_Episode_2", "통주에 닿기 전에, 길에서 붙잡혔다.") }) };
			break;
		case EMarchStage::FirstNight:
			Scene.Days = { MakeDay(LOCTEXT("Passage_FirstNight", "첫째 밤"), { LOCTEXT("Passage_FirstNight_1", "불은 군사들 쪽에만 있었다.") }) };
			break;
		case EMarchStage::SecondDay:
			Scene.Days = { MakeDay(LOCTEXT("Passage_SecondDay", "이튿날"), { LOCTEXT("Passage_SecondDay_1", "종이를 꺼낼 수 없어, 들은 이름을 입속으로 외웠다.") }) };
			break;
		case EMarchStage::SecondNight:
			Scene.Days = { MakeDay(LOCTEXT("Passage_SecondNight", "둘째 밤"), { LOCTEXT("Passage_SecondNight_1", "밥 한 그릇을 두고 두 사람이 다투었다.") }) };
			break;
		case EMarchStage::ThirdDay:
			Scene.Days = { MakeDay(LOCTEXT("Passage_ThirdDay", "사흘째"), { LOCTEXT("Passage_ThirdDay_1", "걸음이 느려진 사람부터 말수가 줄었다.") }) };
			break;
		case EMarchStage::ThirdNight:
			Scene.Days = { MakeDay(LOCTEXT("Passage_ThirdNight", "셋째 밤"), { LOCTEXT("Passage_ThirdNight_1", "기침 소리가 밤새 들렸다.") }) };
			break;
		default:
			Scene.Days = { MakeDay(LOCTEXT("Passage_LastMorning", "새벽"), { LOCTEXT("Passage_LastMorning_1", "기침 소리가 그쳐 있었다.") }) };
			break;
		}
		return Scene;
	}

	FPassingDaysScene GetClosing(const TSet<FName>& Knowledge)
	{
		using namespace NorthMarchText;

		FPassingDaysScene Scene;
		Scene.CoverDelay = 1.0f;
		Scene.CoverSeconds = 3.5f;
		Scene.SecondsPerLetter = 0.09f;
		Scene.bEnding = true;
		Scene.Days = {
			MakeDay(LOCTEXT("Closing_Road", "나흘째"), { LOCTEXT("Closing_Road_1", "줄 하나가 빈 채로 걸었다."),
				Knowledge.Contains(TEXT("Gopdan4.Right"))
					? LOCTEXT("Closing_Road_Right", "막동. 옹기 굽는 막동이. 그 이름을 외우며 걸었다.")
					: LOCTEXT("Closing_Road_Lost", "그의 이름이 끝내 떠오르지 않았다.") }),
			MakeDay(LOCTEXT("Closing_Imagined", "지어낸 이야기"), {
				LOCTEXT("Closing_Imagined_1", "줄에 묶인 사람들은 모두 지어낸 사람이다."),
				LOCTEXT("Closing_Imagined_2", "그들이 어떻게 끌려갔는지는, 적힌 것을 찾지 못했다.") }),
			MakeDay(LOCTEXT("Closing_Next", "다음 장면"), { LOCTEXT("Closing_Next_1", "여리참의 하루.") }) };
		return Scene;
	}
}

#undef LOCTEXT_NAMESPACE
